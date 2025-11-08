#ifndef I2C_CONTROLLER_H
#define I2C_CONTROLLER_H

#include <Arduino.h>
#include <Wire.h>

#define TCA9548A_ADDR 0x70
#define I2C_CLOCK_SPEED 100000

class I2cController {
public:
    I2cController();
    bool initialize(int sda_pin, int scl_pin, uint32_t clock_speed = I2C_CLOCK_SPEED);
    void discoverDevices();
    void discoverMultiplexerDevices();
    bool writeRegister(uint8_t device_address, uint8_t reg_address, uint8_t data);
    bool readRegister(uint8_t device_address, uint8_t reg_address, uint8_t* data, size_t length);
    bool multiplexerActivateChannel(uint8_t multiplexer_address, uint8_t channel);
    
private:
    bool initialized;
    int sda_pin;
    int scl_pin;
    uint32_t clock_speed;
    bool deviceResponds(uint8_t address);
};

#endif // I2C_CONTROLLER_H
