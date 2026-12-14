#include "hx711.h"

int hx711::init(uint8_t clk, uint8_t data, uint8_t sck, uint8_t miso, uint8_t mosi, uint8_t cs){
    // assign the pin values for communication protocol for internal use
    _clk = clk;
    _data = data;
    
    SPI.begin(sck, miso, mosi, cs); // initialize SPI communication
    if (!SD.begin(cs)) { // initialize SD card
        Serial.println("SD card was not detected - calibration data for scale could not be read");
        return 1;
    }

    if (!SD.exists("/hx711_calibration_data.txt")) { // check if calibration data exists
        Serial.println("Calibration data not found, proceed with calibration");
        _calibration_required = 1;
        return 1;
    }

    File calibration_file = SD.open("/hx711_calibration_data.txt"); // open the calibration file
    String buffer; // create string buffer for reading the file

    // file structure: _weight_conversion_coefficient+','+_weight_offset

    while (calibration_file.available()) { // read the whole file
        if (calibration_file.peek() == ',') { // if encountering separating comma
            _weight_conversion_coefficient = atof(buffer.c_str()); // convert the read value to float and assign it to the conversion coefficient
            buffer = ""; // reset the buffer to read next value
        }

        buffer += (char)calibration_file.read(); // add the character to the buffer string
    }

    _weight_offset = atof(buffer.c_str()); // convert the rest of the file content to float and assign it to the offset
    calibration_file.close(); // close file
    wake_up(); // start the ADC
    return 0; // return success
}

bool hx711::data_ready() {
    if (digitalRead(_data) == HIGH) return 0; // read the data pin, if high, data is not ready
    return 1; // return that data is ready when data pin is low
}

uint32_t hx711::read_raw_data(HX711_GAIN gain = HX711_GAIN_128) {
    uint32_t reading = 0;
    for (uint8_t i = 0; i < gain; i++) {
        digitalWrite(_clk, HIGH); // set the clock to high
        delayMicroseconds(1); // leave it high for 1 microsecond
        if (i < 24) reading |= digitalRead(_data)<<(24-i); // write the bit to the reading variable
        digitalWrite(_clk, LOW); // set the clock to low
        delayMicroseconds(1); // leave it low for 1 microsecond
    }
    reading ^= 0x800000;
    return reading; // return the reading
}

void hx711::tare(uint8_t iteration = 10, HX711_GAIN gain = HX711_GAIN_128) {
    _weight_offset = read_raw_average(iteration, gain); // read the average and assign it to the weight offset (tare)
}

void hx711::calibrate(float weight, uint16_t wait) {
    tare(); // get the offset first
    delay(wait); // wait for the weight to be placed on the scale
    _weight_conversion_coefficient = weight/(read_raw_average()-_weight_offset); // calculate the conversion coefficient

    if (!SD.exists("/hx711_calibration_data.txt")) SD.mkdir("hx711_calibration_data.txt"); // create calibration data file if it doesn't exist already

    File calibration_file = SD.open("/hx711_calibration_data.txt", O_WRITE); // open the file for writing

    calibration_file.printf("%f,%f", _weight_conversion_coefficient, _weight_offset); // write the conversion coefficient and offset separated by comma
    calibration_file.close(); // close the file
}

float hx711::read_raw_average(uint8_t iteration = 10, HX711_GAIN gain = HX711_GAIN_128) {
    float averaged_reading;
    for (uint8_t i = 0; i < iteration; i++) averaged_reading += read_raw_data(gain);
    return (float)averaged_reading/iteration;
}

float hx711::read_average(uint8_t iteration = 10, HX711_GAIN gain = HX711_GAIN_128) {
    return _weight_conversion_coefficient*(read_raw_average(iteration, gain)-_weight_offset);
}

void hx711::power_down() {
    digitalWrite(_clk, HIGH);
}

void hx711::wake_up() {
    digitalWrite(_clk, LOW);
}