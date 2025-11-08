#ifndef CLIMATE_CONTROLLER_H
#define CLIMATE_CONTROLLER_H

#include <Arduino.h>
#include <Adafruit_SCD30.h>
#include "I2cController.h"

#define SCD30_ADDRESS 0x61
#define SCD30_MULTIPLEXER_CHANNEL 2

struct ClimateData {
    float temperature;
    float humidity;
    float co2;
    bool valid;
};

class ClimateController {
public:
    ClimateController(I2cController* i2c_controller);
    ~ClimateController();

    bool initialize();
    ClimateData readSensorData();
    bool dataReady();
    void printClimateData(const ClimateData& data);
    
    // Configuration methods
    bool setMeasurementInterval(uint16_t interval);
    uint16_t getMeasurementInterval();
    bool setTemperatureOffset(float offset);
    bool setAltitudeCompensation(uint16_t altitude);

private:
    I2cController* i2c;
    Adafruit_SCD30* scd30;
    bool initialized;
    ClimateData lastValidData;

    bool activateMultiplexerChannel();
};

#endif // CLIMATE_CONTROLLER_H
