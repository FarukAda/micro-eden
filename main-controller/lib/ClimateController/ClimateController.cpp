#include "ClimateController.h"

ClimateController::ClimateController(I2cController* i2c_controller) : i2c(i2c_controller), initialized(false) {
    scd30 = new Adafruit_SCD30();
    lastValidData = {0.0, 0.0, 0.0, false};
}

ClimateController::~ClimateController() {
    if (scd30) {
        delete scd30;
        scd30 = nullptr;
    }
}

bool ClimateController::initialize() {
    Serial.println("----------------------------- Climate Controller -----------------------------");
    
    if (!i2c) {
        Serial.println("I2C controller not set!");
        return false;
    }
    
    Serial.println("Initializing SCD30 climate sensor...");

    if(!i2c->multiplexerActivateChannel(TCA9548A_ADDR, 2)) {
        Serial.println("Failed to activate multiplexer channel 2 for SCD30");
        return false;
    }
    
    if (!scd30->begin(SCD30_ADDRESS)) {
        Serial.println("SCD30 not found on any channel - device may not be connected");
        return false;
    }
    
    // Configure sensor settings
    Serial.print("SCD30 Measurement Interval: ");
    Serial.print(scd30->getMeasurementInterval());
    Serial.println(" seconds");
    
    // Set measurement interval to 2 seconds for faster readings
    if (!scd30->setMeasurementInterval(2)) {
        Serial.println("Failed to set measurement interval");
    }
    
    initialized = true;
    Serial.println("SCD30 climate sensor initialized successfully");
    
    return true;
}

ClimateData ClimateController::readSensorData() {
    ClimateData data = {0.0, 0.0, 0.0, false};
    
    if (!initialized) {
        Serial.println("Climate controller not initialized!");
        return data;
    }
    
    // Try direct access first, then multiplexer if needed
    if (!scd30->dataReady()) {
        // Try with multiplexer if direct access doesn't work
        if (activateMultiplexerChannel() && !scd30->dataReady()) {
            return lastValidData; // Return last valid data if new data not ready
        }
    }
    
    if (!scd30->read()) {
        Serial.println("Error reading SCD30 sensor data");
        return lastValidData;
    }
    
    data.temperature = scd30->temperature;
    data.humidity = scd30->relative_humidity;
    data.co2 = scd30->CO2;
    data.valid = true;
    
    // Update last valid data
    lastValidData = data;
    
    return data;
}

bool ClimateController::dataReady() {
    if (!initialized) {
        return false;
    }
    
    // Try direct access first
    if (scd30->dataReady()) {
        return true;
    }
    
    // Try with multiplexer
    if (activateMultiplexerChannel()) {
        return scd30->dataReady();
    }
    
    return false;
}

void ClimateController::printClimateData(const ClimateData& data) {
    if (!data.valid) {
        Serial.println("Invalid climate data");
        return;
    }
    
    Serial.print("CO2: ");
    Serial.print(data.co2);
    Serial.print(" ppm, Temp: ");
    Serial.print(data.temperature);
    Serial.print(" °C, Humidity: ");
    Serial.print(data.humidity);
    Serial.println(" %");
}

bool ClimateController::setMeasurementInterval(uint16_t interval) {
    if (!initialized) {
        return false;
    }
    
    if (!activateMultiplexerChannel()) {
        return false;
    }
    
    return scd30->setMeasurementInterval(interval);
}

uint16_t ClimateController::getMeasurementInterval() {
    if (!initialized) {
        return 0;
    }
    
    if (!activateMultiplexerChannel()) {
        return 0;
    }
    
    return scd30->getMeasurementInterval();
}

bool ClimateController::setTemperatureOffset(float offset) {
    if (!initialized) {
        return false;
    }
    
    if (!activateMultiplexerChannel()) {
        return false;
    }
    
    return scd30->setTemperatureOffset(offset);
}

bool ClimateController::setAltitudeCompensation(uint16_t altitude) {
    if (!initialized) {
        return false;
    }
    
    if (!activateMultiplexerChannel()) {
        return false;
    }
    
    return scd30->setAltitudeOffset(altitude);
}

bool ClimateController::activateMultiplexerChannel() {
    return i2c->multiplexerActivateChannel(TCA9548A_ADDR, SCD30_MULTIPLEXER_CHANNEL);
}
