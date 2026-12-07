#include "DFRobot_PAV3000.h"
#include <lis2dh12.h>
#include "DFRobot_I2C_Multiplexer.h"

#include "FS.h"
#include "SD.h"
#include "SPI.h"

//Loadcell
 #include <Adafruit_HX711.h>
//CO2 Temp and Relative humidity
#include <SensirionI2cScd4x.h>

// Define the pins for the HX711 communication
const uint8_t DATA_PIN = 34;  // Can use any pins!
const uint8_t CLOCK_PIN = 35; // Can use any pins!

Adafruit_HX711 hx711(DATA_PIN, CLOCK_PIN);

/*Create an I2C Multiplexer object, the address of I2C Multiplexer is 0X70*/
DFRobot_I2C_Multiplexer I2CMulti(&Wire, 0x70);
DFRobot_PAV3000 AirSpeed;

lis2dh12 accelerometer;
const uint8_t I2C_ADDRESS = 0x18;

SensirionI2cScd4x SCD41;

static char errorMessage[64];
static int16_t error;
#ifdef NO_ERROR
#undef NO_ERROR
#endif
#define NO_ERROR 0

void PrintUint64(uint64_t& value) {
    Serial.print("0x");
    Serial.print((uint32_t)(value >> 32), HEX);
    Serial.print((uint32_t)(value & 0xFFFFFFFF), HEX);
}
bool dataReady = false;
uint16_t co2Concentration = 0;
float temperature = 0.0;
float relativeHumidity = 0.0;

void setup(void){
  Serial.begin(115200);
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
  accelerometer.resolution_set(LIS2DH12_RESOLUTION_10BITS);
  accelerometer.sampling_set(LIS2DH12_SAMPLING_1344HZ);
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
  float accel_x, accel_y, accel_z;
  for(uint8_t i=0;i<3;i++){
  I2CMulti.selectPort(i);
  Serial.printf("air speed %d: %f m/s \n",i+1,AirSpeed.readMeterPerSec());
  }
  for(uint8_t i=4;i<6;i++){
  I2CMulti.selectPort(i);

  if (accelerometer.acceleration_read(accel_x, accel_y, accel_z) == 0) 
    Serial.printf("X%i : %f g, Y%i: %f g, Z%i: %f g \n",i-3,accel_x,i-3,accel_y,i-3,accel_z);
  
  }
  I2CMulti.selectPort(8);

  if (accelerometer.acceleration_read(accel_x, accel_y, accel_z) == 0)
    Serial.printf("X3 : %f g, Y3: %f g, Z3: %f g \n",accel_x,accel_y,accel_z);
  
  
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
  delay(300);
}

