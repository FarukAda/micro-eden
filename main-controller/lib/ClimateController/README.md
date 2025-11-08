# ClimateController

This library provides an interface to control and read data from the SCD30 CO2, temperature, and humidity sensor through the I2C multiplexer.

## Features

- Initialize and configure SCD30 sensor
- Read CO2, temperature, and humidity data
- Automatic multiplexer channel switching
- Data validation and error handling
- Configurable measurement intervals
- Temperature offset and altitude compensation

## Usage

```cpp
#include "ClimateController.h"

I2cController i2c;
ClimateController* climate;

void setup() {
    i2c.initialize(SDA_PIN, SCL_PIN);
    climate = new ClimateController(&i2c);
    climate->initialize();
}

void loop() {
    if (climate->dataReady()) {
        ClimateData data = climate->readSensorData();
        if (data.valid) {
            climate->printClimateData(data);
        }
    }
    delay(1000);
}
```

## Configuration

- **Multiplexer Channel**: 2
- **I2C Address**: 0x61
- **Default Measurement Interval**: 2 seconds

## Dependencies

- I2cController
- Adafruit_SCD30
- Arduino Wire library
