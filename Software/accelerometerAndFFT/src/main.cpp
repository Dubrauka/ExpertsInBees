#ifndef ARDUINO
#include <Arduino.h>
#endif
#include <Wire.h>
#include <lis2dh12.h>
#include "ESP32_fft.h"

#define FFT_N 8192 // 2^13
#define FFT_SAMPLEFREQ 1344

float FFT_in[FFT_N];
float FFT_out[FFT_N];
uint16_t sample_index = 0;

// Create device object
lis2dh12 sensor;
ESP_fft FFT(FFT_N, FFT_SAMPLEFREQ/2, FFT_SAMPLEFREQ, FFT_REAL, FFT_FORWARD, FFT_in, FFT_out);

// I2C address (0x18 when SA0 is LOW, 0x19 when SA0 is HIGH)
const uint8_t I2C_ADDRESS = 0x18;

float accelZ;

void executeFFT();
void printArray(float array[], uint16_t array_size);

void setup() {
  Serial.begin(115200);
  
  // Initialize I2C
  Wire.begin(8,9);
  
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
  sensor.axis_enabled_set(LIS2DH12_AXIS_Z, true);  // Enable X, Y, Z axes
  
  Serial.println("LIS2DH12 initialized");
}

void loop() {
  // Read acceleration values
  if (sensor.data_ready(LIS2DH12_AXIS_Z)) 
  {
    sensor.acceleration_read(LIS2DH12_AXIS_Z, accelZ);
    FFT_in[sample_index] = accelZ;
    if (sample_index == FFT_N - 1) 
    {
      executeFFT();
      printArray(FFT_out, FFT_N);
      sample_index = 0;
    }
    sample_index++;
  }

} 

void executeFFT() {
  FFT.removeDC();
  FFT.hammingWindow();

  FFT.execute();
  FFT.complexToMagnitude();
}

void printArray(float array[], uint16_t array_size) {
  for (int i = 0; i < array_size; i++) {
    Serial.print(i);
    Serial.print(",");
    Serial.println(array[i]);
  }
}