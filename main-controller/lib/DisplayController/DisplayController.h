#ifndef DISPLAY_CONTROLLER_H
#define DISPLAY_CONTROLLER_H

#include <Arduino.h>
#include "I2cController.h"
#include "DisplayFont.h"

// Define display dimensions
#define DISPLAY_WIDTH  128
#define DISPLAY_HEIGHT 64

// Display I2C configurations
#define DISPLAY_ADDRESS  0x3C

class DisplayController {
public:
    // Constructor
    DisplayController(I2cController* i2c_controller);
    
    // Initialize the display
    bool initialize();
    
    // Clear the display
    bool clear();
    
    // Update display with framebuffer
    bool update();
    
    // Draw a pixel
    bool drawPixel(uint8_t x, uint8_t y, uint8_t color);
    
    // Draw a character
    bool drawChar(uint8_t x, uint8_t y, char c);
    
    // Draw a string
    bool drawString(uint8_t x, uint8_t y, const char* str);
    
    // Draw a number
    bool drawNumber(uint8_t x, uint8_t y, int number);

private:
    I2cController* i2c;
    uint8_t framebuffer[DISPLAY_WIDTH * DISPLAY_HEIGHT / 8];
    
    // Helper functions
    bool sendCommand(uint8_t command);
    bool sendData(const uint8_t* data, size_t length);
};

#endif // DISPLAY_CONTROLLER_H
