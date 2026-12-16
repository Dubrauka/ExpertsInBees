#include "DFRobot_PAV3000.h"
#include <lis2dh12.h>
#include "DFRobot_I2C_Multiplexer.h"

#include "FS.h"  //For future use of SD card to store data as backup in case of network failure
#include "SD.h"
#include "SPI.h"


#include <ESP32Time.h>
#include <stdio.h>
//#include <stdlib.h>
#include <string.h>
#include <time.h>


//Loadcell
#include <Adafruit_HX711.h>
//CO2 Temp and Relative humidity
#include <SensirionI2cScd4x.h>

#define SDA_PIN 8
#define SCL_PIN 9

#define SPI_CS_PIN 5
#define SPI_CLK_PIN 18
#define SPI_MISO_PIN 19
#define SPI_MOSI_PIN 23

const uint8_t hive_node_id=1; //unique id for each hive node


// Define the pins for the HX711 communication
const uint8_t DATA_PIN = 1;  
const uint8_t CLOCK_PIN = 2;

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
bool receiveTimeOverSerial(void);

void postReadingsToMeshtastic(float airSpeeds[3],float acceleration[3], int32_t weight,
                  uint16_t co2, float tempC, float humidity) {
  
  uint32_t timestamp = rtc.getEpoch();
  char payload[768];
  const int payloadLength = snprintf(payload, sizeof(payload),
        "{"
            "\"packet_id\": %lu,"
            "\"hive_node_id\": \"Hive-0%d\","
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
        hive_node_id,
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
    if (payloadLength < 0 || payloadLength >= sizeof(payload)) {
        Serial.printf("Error from Hive-%d: Payload length exceeds buffer size.", hive_node_id);
        return;
    }
    Serial.printf("%s\n", payload);
}

void setup(void){
  Serial.begin(115200);
 
  receiveTimeOverSerial();
  old_day = rtc.getDay();
 
  Wire.setPins(SDA_PIN, SCL_PIN);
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

  receiveTimeOverSerial();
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
  float acceleration[3][3]; //use this if you want to store all 3 accelerometer readings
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
  float acceleration[3] = {accel_x, accel_y, accel_z}; //reading only one accelerometer
  //float acceleration[2][3]; Needs to be changed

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
    postReadingsToMeshtastic(airSpeeds,acceleration, weightA128, co2Concentration,
                 temperature, relativeHumidity);
    
    delay(500); // 15 minutes unitl we collect new data and send it to the server

}

bool receiveTimeOverSerial(){

    if (!Serial.available()) {
        return false;
    }

    String data = Serial.readStringUntil('\n');

    int year, month, day;
    int hour, minute, second;

    if (sscanf(data.c_str(),
        "TIME: %d,%d,%d,%d,%d,%d",
        &year, &month, &day,
        &hour, &minute, &second) != 6) {

        return false;
    }

    // Set RTC
    rtc.setTime(
        second,
        minute,
        hour,
        day,
        month,
        year
    );

    //Serial.println("RTC synchronized!");

    return true;
}

