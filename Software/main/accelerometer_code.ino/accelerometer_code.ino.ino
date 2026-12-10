#include <Wire.h>
#include <lis2dh12.h>
#include "FS.h"
#include "SD.h"
#include "ESP32_fft.h"

#define FFT_N 8192
#define SAMPLEFREQ  1344

// SPI variables
int sck = 18;
int miso = 19;
int mosi = 23;
int cs = 5;

// accelerometer variables
lis2dh12 sensor;
const uint8_t I2C_ADDRESS = 0x18;
int16_t accel_z; // variable for accelerometer measurement
uint16_t sample_index = 0;

// fft variables
float FFT_in[FFT_N];
float FFT_out[FFT_N];
ESP_fft FFT(FFT_N, SAMPLEFREQ, FFT_REAL, FFT_FORWARD, FFT_in, FFT_out);

uint8_t truncate_measurement(int16_t measurement); // function for reducing measurement size from 10 bits to 8 bits
bool sd_card_init();
void process_fft();
void appendFile(fs::FS &fs, const char *path, const char *message)


void setup() {
  Serial.begin(9600);
  
  // Initialize I2C
  Wire.begin(21,22);
  Wire.setClock(400000);

  sd_card_init();
  SD.begin(cs);
  if (!SD.exists("/measurements.txt")) SD.mkdir("/measurements.txt");
  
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
  // sample data if ready and window is not filled
  if (sensor.data_ready(LIS2DH12_AXIS_Z) && sample_index < FFT_N) {
    sensor.acceleration_read(LIS2DH12_AXIS_Z, accel_z); // read the acceleration at z-axis
    FFT_in[sample_index] = (float)accel_z; // store the acceleration value
    sample_index++;
  }

  // proceed with FFT when samples are gathered
  if (sample_index == FFT_N) {
    sample_index = 0; // reset sample count to 0
    process_fft(); // execute FFT computation;
    for (int i = 0; i < FFT_N; i++) {
      String part1[] = String(i);
      String part2[] = String(FFT_out[i]); 
      appendFile(SD,"/measurements.txt",&part1);
      appendFile(SD,"/measurements.txt",";");
      appendFile(SD,"/measurements.txt",&part2);
      appendFile(SD,"/measurements.txt","\n");
    }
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

bool sd_card_init() 
{
  SPI.begin(sck, miso, mosi, cs); // initialize SPI
}

void process_fft() {
  FFT.removeDC();
  FFT.hammingWindow();
  FFT.execute();
  FFT.complexToMagnitude();
}

void appendFile(fs::FS &fs, const char *path, const char *message) {
  Serial.printf("Appending to file: %s\n", path);

  File file = fs.open(path, FILE_APPEND);
  if (!file) {
    Serial.println("Failed to open file for appending");
    return;
  }
  if (file.print(message)) {
    Serial.println("Message appended");
  } else {
    Serial.println("Append failed");
  }
  file.close();
}