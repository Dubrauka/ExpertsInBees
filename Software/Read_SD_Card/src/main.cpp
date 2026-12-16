#include <Arduino.h>

#include <Wire.h>
#include <lis2dh12.h>
#include "ESP32_fft.h"
#include "FS.h"
#include "SD.h"
#include "SPI.h"

#define SDA_PIN 21
#define SCL_PIN 22

#define SCK_PIN 4
#define MISO_PIN 5
#define MOSI_PIN 6
#define CS_PIN 7

uint32_t iteration = 0;

void appendFile(fs::FS &fs, const char *path, const char *message) {
  //Serial.printf("Appending to file: %s\n", path);

  File file = fs.open(path, FILE_APPEND);
  if (!file) {
    Serial.println("Failed to open file for appending");
    return;
  }
  if (file.printf(message)) {
    //Serial.println("Message appended");
  } else {
    Serial.println("Append failed");
  }
  file.close();
}
String readFile(fs::FS &fs, const char *path) {

  String Buffer = "";
  File file = fs.open(path);
  if (!file) {
    Serial.println("Failed to open file for reading");
    return;
  }


  while (file.available()) {
    Serial.write(file.read());
  }
  Serial.println();
  while (file.available()) {
    Buffer += (char)file.read();
  }
  Serial.println(Buffer);

  file.close();
  return Buffer;
} 

void setup() {
  Serial.begin(115200);
  
  if (!SD.begin(CS_PIN)) {
    Serial.println("Card Mount Failed");
    return;
}

  Serial.println("SD card initialized");
  // Initialize I2C
  //readFile(SD, "/hx711_calibration_data.txt");
  
}

void loop() {
  String buffer = readFile(SD, "/hx711_calibration_data.txt");
  
  delay(1000);
  // Read acceleration values
  
 

} 


 
void printArrayToSD(float array[], uint16_t array_size)
{
    String route_name = "/fft_output_" + String(iteration) + ".csv";

    Serial.println("Writing FFT to SD card...");

    File file = SD.open(route_name.c_str(), FILE_WRITE);

    if (!file)
    {
        Serial.println("Failed to open file");
        return;
    }

    file.println("Index,Magnitude");

    for (uint16_t i = 0; i < array_size; i++)
    {
        file.printf("%u,%.3f\n", i, array[i]);
    }

    file.close();

    Serial.println("Done!");
}