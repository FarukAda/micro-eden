#include "DisplayController.h"
#include <string.h>

DisplayController::DisplayController(I2cController* i2c_controller) : i2c(i2c_controller) {
    memset(framebuffer, 0, sizeof(framebuffer));
}

bool DisplayController::initialize() {
    Serial.println("----------------------------- Display Controller -----------------------------");
    
    if (!i2c) {
        Serial.println("I2C controller not set!");
        return false;
    }
    
    Serial.println("Initializing display...");
    
    // Display found on channel 3 according to scan, activate that channel
    if (!i2c->multiplexerActivateChannel(TCA9548A_ADDR, 3)) {
        Serial.println("Failed to activate multiplexer channel 3 for display");
        return false;
    }
    
    // Test if display responds on channel 3
    Wire.beginTransmission(DISPLAY_ADDRESS);
    if (Wire.endTransmission() != 0) {
        Serial.println("Display not responding on channel 3");
        return false;
    }
    
    Serial.println("Display found on multiplexer channel 3");

    // Initialization sequence for SSD1306
    const uint8_t init_commands[] = {
        0xAE,       // Display off
        0x20, 0x00, // Set memory addressing mode to horizontal
        0xB0,       // Set page start address
        0xC8,       // COM output scan direction remapped
        0x00,       // Low column address
        0x10,       // High column address
        0x40,       // Start line address
        0x81, 0xFF, // Set contrast control
        0xA1,       // Segment re-map
        0xA6,       // Normal display
        0xA8, 0x3F, // Set multiplex ratio (1/64 duty)
        0xA4,       // Entire display on (resume RAM content)
        0xD3, 0x00, // Display offset
        0xD5, 0xF0, // Display clock divide ratio/oscillator frequency
        0xD9, 0x22, // Set pre-charge period
        0xDA, 0x12, // COM pins hardware configuration
        0xDB, 0x20, // VCOMH deselect level
        0x8D, 0x14, // Charge pump setting
        0xAF        // Display ON
    };

    for (size_t i = 0; i < sizeof(init_commands); i++) {
        if (!sendCommand(init_commands[i])) {
            Serial.print("Failed to send command 0x");
            Serial.println(init_commands[i], HEX);
            return false;
        }
    }

    // Clear the screen
    return clear();
}

bool DisplayController::clear() {
    memset(framebuffer, 0, sizeof(framebuffer));
    return update();
}

bool DisplayController::update() {
    // Always use multiplexer channel 3 for display
    if (!i2c->multiplexerActivateChannel(TCA9548A_ADDR, 3)) {
        return false;
    }
    
    for (uint8_t page = 0; page < DISPLAY_HEIGHT / 8; page++) {
        if (!sendCommand(0xB0 + page)) return false; // Set page start address
        if (!sendCommand(0x00)) return false;        // Set low column address
        if (!sendCommand(0x10)) return false;        // Set high column address

        if (!sendData(&framebuffer[page * DISPLAY_WIDTH], DISPLAY_WIDTH)) {
            return false;
        }
    }
    return true;
}

bool DisplayController::drawPixel(uint8_t x, uint8_t y, uint8_t color) {
    if (x >= DISPLAY_WIDTH || y >= DISPLAY_HEIGHT) {
        return false;
    }

    uint16_t byte_index = (y / 8) * DISPLAY_WIDTH + x;
    uint8_t bit_mask = 1 << (y % 8);

    if (color) {
        framebuffer[byte_index] |= bit_mask; // Set the bit
    } else {
        framebuffer[byte_index] &= ~bit_mask; // Clear the bit
    }

    return true;
}

bool DisplayController::drawChar(uint8_t x, uint8_t y, char c) {
    if (c < ' ' || c > '~') {
        c = '?'; // Replace unsupported characters with '?'
    }

    const uint8_t* bitmap = font[c - ' '];
    for (uint8_t col = 0; col < 5; col++) {
        uint8_t line = bitmap[col];
        for (uint8_t row = 0; row < 7; row++) {
            drawPixel(x + col, y + row, (line >> row) & 0x01);
        }
    }
    return true;
}

bool DisplayController::drawString(uint8_t x, uint8_t y, const char* str) {
    while (*str) {
        drawChar(x, y, *str++);
        x += 6; // 5 pixels for character + 1 pixel spacing
        if (x + 5 >= DISPLAY_WIDTH) {
            break; // Stop if the string exceeds screen width
        }
    }
    return true;
}

bool DisplayController::drawNumber(uint8_t x, uint8_t y, int number) {
    char num_str[12];
    snprintf(num_str, sizeof(num_str), "%d", number);
    return drawString(x, y, num_str);
}

bool DisplayController::sendCommand(uint8_t command) {
    return i2c->writeRegister(DISPLAY_ADDRESS, 0x00, command);
}

bool DisplayController::sendData(const uint8_t* data, size_t length) {
    // For SSD1306, we need to send 0x40 as control byte for data
    uint8_t buffer[length + 1];
    buffer[0] = 0x40; // Data control byte
    memcpy(&buffer[1], data, length);
    
    Wire.beginTransmission(DISPLAY_ADDRESS);
    Wire.write(buffer, length + 1);
    return (Wire.endTransmission() == 0);
}
