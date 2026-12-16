#include "DFRobot_PAV3000.h"
#include <lis2dh12.h>
#include "DFRobot_I2C_Multiplexer.h"

#include "FS.h"
#include "SD.h"
#include "SPI.h"
#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
//#include <NTPClient.h>
#include <ESP32Time.h>
#include <stdio.h>
//#include <stdlib.h>
#include <string.h>
#include <time.h>


//Loadcell
 #include <Adafruit_HX711.h>
//CO2 Temp and Relative humidity
#include <SensirionI2cScd4x.h>

const char *WIFI_SSID = "admin";
const char *WIFI_PASSWORD = "admin123";

const char *POST_URL = "https://varroatrap.onrender.com/api/packets";//dont leave them empty
const char *BEARER_TOKEN = "tCrM78e_vd4HYXxukWnQfJTiGZLxxdN7287LnJwEJGc";//I tried hiding them but didnt work stuff like getenv does not work
// Define the pins for the HX711 communication
const uint8_t DATA_PIN = 34;  
const uint8_t CLOCK_PIN = 25;

Adafruit_HX711 hx711(DATA_PIN, CLOCK_PIN);

/*Create an I2C Multiplexer object, the address of I2C Multiplexer is 0X70*/
DFRobot_I2C_Multiplexer I2CMulti(&Wire, 0x70);
DFRobot_PAV3000 AirSpeed;

// Accelerometer disabled.
 lis2dh12 accelerometer;
 const uint8_t I2C_ADDRESS = 0x18;

SensirionI2cScd4x SCD41;

static char errorMessage[64];
static int16_t error;
#ifdef NO_ERROR
#undef NO_ERROR
#endif
#define NO_ERROR 0

//ESP32Time rtc;
ESP32Time rtc(3600);  // offset in seconds GMT+1
bool syncTimeWithNTP(void);
String readJSONFromMeshtastic(void);
uint8_t old_day;

void PrintUint64(uint64_t& value) {
    Serial.print("0x");
    Serial.print((uint32_t)(value >> 32), HEX);
    Serial.print((uint32_t)(value & 0xFFFFFFFF), HEX);
}
bool dataReady = false;
uint16_t co2Concentration = 0;
float temperature = 0.0;
float relativeHumidity = 0.0;

void connectWiFi() {
  if (WiFi.status() == WL_CONNECTED) {
    return;
  }

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.printf("Connecting to Wi-Fi: %s\n", WIFI_SSID);

  const unsigned long startTime = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startTime < 15000) {
    delay(250);
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Wi-Fi connected, IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("Wi-Fi connection timed out; will retry.");
  }
}

void postReadings(float airSpeeds[3],float acceleration[3], int32_t weight,
                  uint16_t co2, float tempC, float humidity) {
  if (POST_URL[0] == '\0') {
    return;
  }
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Skipping HTTP POST: Wi-Fi is not connected.");
    return;
  }
  if (strncmp(POST_URL, "https://", 8) != 0) {
    Serial.println("POST_URL must use https://.");
    return;
  }
  uint32_t timestamp = rtc.getEpoch();
  char payload[660];
  const int payloadLength = snprintf(payload, sizeof(payload),
        "{"
            "\"packet_id\": %lu,"
            "\"hive_node_id\": \"Hive-01\","
            "\"hub_id\": \"Gate-01\","
            "\"measured_at\": %lu,"
            "\"readings\": ["
                "{\"sensor_id\":\"temp\",\"value\":%.2f,\"status\":\"ok\"},"
                "{\"sensor_id\":\"rh\",\"value\":%.2f,\"status\":\"ok\"},"
                "{\"sensor_id\":\"co2\",\"value\":%d,\"status\":\"ok\"},"
                "{\"sensor_id\":\"weight\",\"value\":%.2f,\"status\":\"ok\"},"
                "{\"sensor_id\":\"airflow\",\"value\":%.2f,\"status\":\"ok\"},"
                "{\"sensor_id\":\"accel_x\",\"value\":%.3f,\"status\":\"ok\"},"
                "{\"sensor_id\":\"accel_y\",\"value\":%.3f,\"status\":\"ok\"},"
                "{\"sensor_id\":\"accel_z\",\"value\":%.3f,\"status\":\"ok\"},"
                "{\"sensor_id\":\"battery\",\"value\":%.2f,\"status\":\"ok\"},"
                "{\"sensor_id\":\"battery_pct\",\"value\":%.2f,\"status\":\"ok\"},"
                "{\"sensor_id\":\"battery_drain\",\"value\":%.2f,\"status\":\"ok\"}"
            "]"
        "}",
        timestamp,
        timestamp,
        tempC,
        humidity,
        co2,
        (double)weight,
        airSpeeds[0],
        acceleration[0],
        acceleration[1],
        acceleration[2],
        3.14,
        67.0,
        33.0
    );
  if (payloadLength < 0 ||
      static_cast<size_t>(payloadLength) >= sizeof(payload)) {
    Serial.println("Skipping HTTP POST: JSON payload formatting failed.");
    return;
  }

  WiFiClientSecure client;
  client.setInsecure(); // Test only: skips server certificate verification.

HTTPClient http;
http.setTimeout(5000);

if (!http.begin(client, POST_URL)) {
    Serial.println("Failed to initialize HTTP POST.");
    return;
}

http.addHeader("Content-Type", "application/json");
http.addHeader("Authorization", String("Bearer ") + BEARER_TOKEN);

const int status = http.POST(
    reinterpret_cast<uint8_t *>(payload),
    static_cast<size_t>(payloadLength)
);

Serial.printf("HTTP POST response: %d\n", status);

http.end();
}

void postReadingsFromJSON(const String& jsonString) {
  if (POST_URL[0] == '\0') {
    return;
  }
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Skipping HTTP POST: Wi-Fi is not connected.");
    return;
  }
  if (strncmp(POST_URL, "https://", 8) != 0) {
    Serial.println("POST_URL must use https://.");
    return;
  }

  WiFiClientSecure client;
  client.setInsecure(); // Test only: skips server certificate verification.

  HTTPClient http;
  http.setTimeout(5000);

  if (!http.begin(client, POST_URL)) {
      Serial.println("Failed to initialize HTTP POST.");
      return;
  }

  http.addHeader("Content-Type", "application/json");
  http.addHeader("Authorization", String("Bearer ") + BEARER_TOKEN);

  const int status = http.POST(
      reinterpret_cast<uint8_t *>(const_cast<char *>(jsonString.c_str())),
      static_cast<size_t>(jsonString.length())
  );

  Serial.printf("HTTP POST response: %d\n", status);

  http.end();
}

void setup(void){
  Serial.begin(115200);
  //rtc.setTime(10, 15, 20, 9, 12, 2026);
  connectWiFi();
  syncTimeWithNTP();
  old_day = rtc.getDay();
  if (POST_URL[0] == '\0') {
    Serial.println("POST_URL is empty; telemetry upload is disabled.");
  }

  Wire.setPins(21,22);
  Wire.begin();
  I2CMulti.begin();


  for(uint8_t i=0;i<3;i++){
   I2CMulti.selectPort(i);
  
   Serial.println(i);
   while(!AirSpeed.setRange(AIRFLOW_RANGE_15_MPS)){
        Serial.println("Device init error");
        delay(100);
   }
  }

  for(uint8_t i=4;i<6;i++){
  I2CMulti.selectPort(i);
      // Setup the LIS2DH12 (I2C library, I2C address)
    if (accelerometer.setup(Wire, I2C_ADDRESS) != 0) {
        Serial.println("Failed to setup LIS2DH12");
        return;
    }
  
    // Detect the device
    if (!accelerometer.detect()) {
        Serial.println("LIS2DH12 not detected");
        return;
    }
  
    // Configure sensor settings
    accelerometer.range_set(LIS2DH12_RANGE_2G);
    accelerometer.resolution_set(LIS2DH12_RESOLUTION_8BITS);
    accelerometer.sampling_set(LIS2DH12_SAMPLING_100HZ);
    accelerometer.axis_enabled_set(true, true, true);  // Enable X, Y, Z axes
  
    Serial.println("LIS2DH12 initialized");
    delay(250);
  }

  I2CMulti.selectPort(6);
  SCD41.begin(Wire, SCD41_I2C_ADDR_62);

    uint64_t serialNumber = 0;
    delay(30);
    // Ensure sensor is in clean state
    error = SCD41.wakeUp();
    if (error != NO_ERROR) {
        Serial.print("Error trying to execute wakeUp(): ");
        errorToString(error, errorMessage, sizeof errorMessage);
        Serial.println(errorMessage);
    }
    error = SCD41.stopPeriodicMeasurement();
    if (error != NO_ERROR) {
        Serial.print("Error trying to execute stopPeriodicMeasurement(): ");
        errorToString(error, errorMessage, sizeof errorMessage);
        Serial.println(errorMessage);
    }
    error = SCD41.reinit();
    if (error != NO_ERROR) {
        Serial.print("Error trying to execute reinit(): ");
        errorToString(error, errorMessage, sizeof errorMessage);
        Serial.println(errorMessage);
    }
    // Read out information about the sensor
    error = SCD41.getSerialNumber(serialNumber);
    if (error != NO_ERROR) {
        Serial.print("Error trying to execute getSerialNumber(): ");
        errorToString(error, errorMessage, sizeof errorMessage);
        Serial.println(errorMessage);
        return;
    }
    Serial.print("serial number: ");
    PrintUint64(serialNumber);
    Serial.println();
    //
    // If temperature ofAirSpeedet and/or sensor altitude compensation
    // is required, you should call the respective functions here.
    // Check out the header file for the function definitions.
    // Start periodic measurements (5sec interval)
    error = SCD41.startPeriodicMeasurement();
    if (error != NO_ERROR) {
        Serial.print("Error trying to execute startPeriodicMeasurement(): ");
        errorToString(error, errorMessage, sizeof errorMessage);
        Serial.println(errorMessage);
        return;
    }
  
    hx711.begin();
    for (uint8_t t=0; t<3; t++) {
    hx711.tareA(hx711.readChannelRaw(CHAN_A_GAIN_128));
    hx711.tareA(hx711.readChannelRaw(CHAN_A_GAIN_128));
    hx711.tareB(hx711.readChannelRaw(CHAN_B_GAIN_32));
    hx711.tareB(hx711.readChannelRaw(CHAN_B_GAIN_32));
    }

    I2CMulti.selectPort(8);
      // Setup the LIS2DH12 (I2C library, I2C address)
    if (accelerometer.setup(Wire, I2C_ADDRESS) != 0) {
        Serial.println("Failed to setup LIS2DH12");
        return;
    }
  
    // Detect the device
  if (!accelerometer.detect()) {
      Serial.println("LIS2DH12 not detected");
      return;
  }
  
  // Configure sensor settings
  accelerometer.range_set(LIS2DH12_RANGE_2G);
  accelerometer.resolution_set(LIS2DH12_RESOLUTION_8BITS);
  accelerometer.sampling_set(LIS2DH12_SAMPLING_100HZ);
  accelerometer.axis_enabled_set(true, true, true);  // Enable X, Y, Z axes
  
  Serial.println("LIS2DH12 initialized");
   delay(250);
}


void loop(void){
  if (WiFi.status() != WL_CONNECTED) {
    connectWiFi();
  }
  if(rtc.getDay()!=old_day){//sync time with NTP server once a day
    syncTimeWithNTP();
    old_day = rtc.getDay();
  }
  float airSpeeds[3] = {0.0f, 0.0f, 0.0f};
  
  for(uint8_t i=0;i<3;i++){
  I2CMulti.selectPort(i);
  airSpeeds[i] = AirSpeed.readMeterPerSec();
  Serial.printf("air speed %d: %f m/s \n",i+1,airSpeeds[i]);
  }

  float accel_x, accel_y, accel_z;
  for(uint8_t i=4;i<6;i++){
  I2CMulti.selectPort(i);
  if (accelerometer.acceleration_read(accel_x, accel_y, accel_z) == 0) 
    Serial.printf("X%i : %f g, Y%i: %f g, Z%i: %f g \n",i-3,accel_x,i-3,accel_y,i-3,accel_z);
  
  }
  /*
  float acceleration[2][3];
  for(uint8_t i = 4; i < 6; i++) {
    I2CMulti.selectPort(i);

    if (accelerometer.acceleration_read(accel_x, accel_y, accel_z) == 0) {
        acceleration[i-4][0] = accel_x;
        acceleration[i-4][1] = accel_y;
        acceleration[i-4][2] = accel_z;

        Serial.printf("Sensor %i: X: %f g, Y: %f g, Z: %f g\n",
                      i-3, accel_x, accel_y, accel_z);
    }
}
    
*/
  float acceleration[3] = {accel_x, accel_y, accel_z};
  //float acceleration[2][3]; Needs to be changed to this later on 

  /*
  I2CMulti.selectPort(8);

  if (accelerometer.acceleration_read(accel_x, accel_y, accel_z) == 0)
    Serial.printf("X%i : %f g, Y%i: %f g, Z%i: %f g \n",3,accel_x,3,accel_y,3,accel_z);
        acceleration[2][0] = accel_x;
        acceleration[2][1] = accel_y;
        acceleration[2][2] = accel_z;
  
  */
  //Serial.println("X1 : 0.000000 g, Y1: 0.000000 g, Z1: 0.000000 g");
  //Serial.println("X2 : 0.000000 g, Y2: 0.000000 g, Z2: 0.000000 g");
  //Serial.println("X3 : 0.000000 g, Y3: 0.000000 g, Z3: 0.000000 g");
  
  
I2CMulti.selectPort(6);
error = SCD41.getDataReadyStatus(dataReady);
    if (error != NO_ERROR) {
        Serial.print("Error trying to execute getDataReadyStatus(): ");
        errorToString(error, errorMessage, sizeof errorMessage);
        Serial.println(errorMessage);
        return;
    }
    while (!dataReady) {
        delay(100);
        error = SCD41.getDataReadyStatus(dataReady);
        if (error != NO_ERROR) {
            Serial.print("Error trying to execute getDataReadyStatus(): ");
            errorToString(error, errorMessage, sizeof errorMessage);
            Serial.println(errorMessage);
            return;
        }
    }
    //
    // If ambient pressure compenstation during measurement
    // is required, you should call the respective functions here.
    // Check out the header file for the function definition.
    error =
        SCD41.readMeasurement(co2Concentration, temperature, relativeHumidity);
    if (error != NO_ERROR) {
        Serial.print("Error trying to execute readMeasurement(): ");
        errorToString(error, errorMessage, sizeof errorMessage);
        Serial.println(errorMessage);
        return;
    }
    int32_t weightA128 = hx711.readChannelBlocking(CHAN_A_GAIN_128);
    Serial.printf("Channel A (Gain 128) weight reading: %i\n",weightA128);
    Serial.print("CO2 concentration [ppm]: ");
    Serial.println(co2Concentration);
    Serial.print("Temperature [°C]: ");
    Serial.println(temperature);
    Serial.print("Relative Humidity [RH]: ");
    Serial.println(relativeHumidity);
    if(rtc.getMinute() %15==0 && rtc.getSecond() < 15){//post readings every 15 minutes
    postReadings(airSpeeds,acceleration, weightA128, co2Concentration,
                 temperature, relativeHumidity);
    String json = readJSONFromMeshtastic();
    if (json.length() > 0) {
      postReadingsFromJSON(json);
    }
    }
    
    delay(300); //
}

bool syncTimeWithNTP() {
  if (WiFi.status() != WL_CONNECTED) {
    connectWiFi();
  }

  configTime(0, 0, "pool.ntp.org", "time.cloudflare.com");
  //Serial.println("Synchronizing time with NTP server...");
  delay(2000); // Wait for time to be set

  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) {
    return false;// Return false if time synchronization failed
  }

  rtc.setTime(timeinfo.tm_sec, timeinfo.tm_min, timeinfo.tm_hour,
              timeinfo.tm_mday, timeinfo.tm_mon+1, timeinfo.tm_year+1900);
  
  Serial.printf("TIME: %d,%d,%d,%d,%d,%d\n", timeinfo.tm_sec, timeinfo.tm_min, timeinfo.tm_hour,
              timeinfo.tm_mday, timeinfo.tm_mon+1, timeinfo.tm_year+1900);//syncs the time for the other nodes
  //Serial.println("Time synchronized with NTP server.");
  return true;
}


String readJSONFromSerial() {
  while (Serial.available()) {
     static String json = "";
     static bool reading = false;
     char c = Serial.read();

      // Start reading when '{' is received
      if (c == '{') {
          json = "{";
          reading = true;
      }
        // Stop reading when '}' is received
      else if (c == '}' && reading) {
          json += '}';
          return json;
      }
        // Store characters while reading
      else if (reading) {
          json += c;
      }
    }

    return "";
}
String readJSONFromMeshtastic() {
  while (Serial.available()) {
     static String json = "";
     static bool reading = false;
     char c = Serial.read();

      // Start reading when '{' is received
      if (c == '{') {
          json = "{";
          reading = true;
      }
        // Stop reading when '}' is received
      else if (c == '}' && reading) {
          json += '}';
          return json;
      }
        // Store characters while reading
      else if (reading) {
          json += c;
      }
    }

    return "";
}