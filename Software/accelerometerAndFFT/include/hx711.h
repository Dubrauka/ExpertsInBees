#ifndef Arduino_h
#include <Arduino.h>
#endif

#ifndef _SPI_H_INCLUDED
#include <SPI.h>
#endif

#ifndef __SD_H__
#include "SD.h"
#endif

#ifndef HX711
#define HX711

enum HX711_GAIN {
    HX711_GAIN_128 = 25,
    HX711_GAIN_32 = 26,
    HX711_GAIN_64 = 27,
};

class hx711{
    public:
        /**
         * @brief initializes ADC communication
         * 
         * @param[in] clk - HX711 ADC clock pin
         * @param[in] data - HX711 ADC data pin
         * @param[in] sck - SPI serial clock pin
         * @param[in] miso - SPI miso pin
         * @param[in] mosi - SPI mosi pin
         * @param[in] cs - SPI chip select pin
         * 
         * @return returns whether initialization was successfull
         */
        int init(uint8_t clk, uint8_t data, uint8_t sck, uint8_t miso, uint8_t mosi, uint8_t cs);

        /**
         * @brief checks whether data is ready at the data rail
         * 
         * @return returns bool, 0 for not ready, 1 for ready
         */
        bool data_ready();

        /**
         * @brief reads one measurement 
         * 
         * @param[in] gain specifies the gain (64 or 128 for channel A, 32 for channel B)
         * @return returns the 24 bit output of the reading
         */
        uint32_t read_raw_data(HX711_GAIN gain = HX711_GAIN_128);

        /**
         * @brief tare function for the scale - detects the offset
         * 
         * @param[in] iteration - number of iterations for the averaged output
         * @param[in] gain - specifies the gain of the measurements
         */
        void tare(uint8_t iteration = 10, HX711_GAIN gain = HX711_GAIN_128);

        /**
         * @brief calibrates the scale with a known weight
         * 
         * @param[in] weight known weight in grams for calibration
         */
        void calibrate(float weight, uint16_t wait);

        /**
         * @brief reads multiple samples and returns its average
         * 
         * @param[in] iteration specifies how many consequtive samples shall be read
         * @param[in] gain - specifies the gain of the measurements
         * @return returns the average of the read samples
         */
        float read_raw_average(uint8_t iteration = 10, HX711_GAIN gain = HX711_GAIN_128);

        /**
         * @brief measures the weight in grams 
         * 
         * @param[in] iteration specifies the sample count for averaging
         * @param[in] gain specifies the gain
         */
        float read_average(uint8_t iteration = 10, HX711_GAIN gain = HX711_GAIN_128);

        /**
         * @brief powers down the adc
         */
        void power_down();

        /**
         * @brief wakes the adc up
         */
        void wake_up();

        bool _calibration_required = 0;
    
    private:
        uint8_t _clk;
        uint8_t _data;
        float _weight_conversion_coefficient;
        float _weight_offset;
};

#endif