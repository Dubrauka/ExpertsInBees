#include <Wire.h>
#include <lis2dh12.h>

// Create device object
lis2dh12 sensor;

// I2C address (0x18 when SA0 is LOW, 0x19 when SA0 is HIGH)
const uint8_t I2C_ADDRESS = 0x18;

int16_t accel_z; // variable for accelerometer measurement
uint8_t measurements[4096]; // measurement array for FFT
uint16_t array_index = 0; // to which index in the measurement array should be data written next
bool writing_direction; // 1 for up, 0 for down

uint8_t truncate_measurement(int16_t measurement); // function for reducing measurement size from 10 bits to 8 bits

void setup() {
  Serial.begin(9600);
  
  // Initialize I2C
  Wire.begin(8,9);
  Wire.setClock(400000);
  
  // Setup the LIS2DH12 (I2C library, I2C address)
  if (sensor.setup(Wire, I2C_ADDRESS) != 0) {
    Serial.println("Failed to setup LIS2DH12");
    return;
  }
  
  // Detect the device
  if (!sensor.detect()) {
    Serial.println("LIS2DH12 not detected");
    return;
  }
  
  // Configure sensor settings
  sensor.range_set(LIS2DH12_RANGE_2G);
  sensor.resolution_set(LIS2DH12_RESOLUTION_10BITS);
  sensor.sampling_set(LIS2DH12_SAMPLING_1344HZ);
  sensor.axis_enabled_set(LIS2DH12_AXIS_Z, true);  // Enable Z axes
  
  Serial.println("LIS2DH12 initialized");
}

void loop() {
  if (sensor.data_ready(LIS2DH12_AXIS_Z)) {
    sensor.acceleration_read(LIS2DH12_AXIS_Z, accel_z);
  }

  /* if (measurement % 1000 == 0) {
    int hertz = measurement * 1000 / millis();
    Serial.print("Measurements: ");
    Serial.println(measurement);
    Serial.print("Sampling frequency: ");
    Serial.println(hertz);
  }
  
   else if (index == 1344) 
  {
    for (uint16_t i; i < 1344; i++) {
      Serial.print(measurements[i]);
      Serial.println(", ");
    }
  } */
}

uint8_t truncate_measurement(int16_t measurement) {
  return (uint8_t)(measurement>>2);
}
