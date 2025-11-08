# DisplayController

A library for controlling SSD1306 OLED displays via I2C in the MicroEden project, with support for text, graphics, and custom fonts.

## Overview

The DisplayController provides a simple interface for drawing text, pixels, and basic graphics on SSD1306 OLED displays. It includes framebuffer management, custom font support, and seamless integration with the I2cController for communication.

## Features

- **SSD1306 OLED display support** (128x64 pixels)
- **Framebuffer management** for smooth updates
- **Text rendering** with custom 5x7 font
- **Pixel-level drawing** capabilities
- **String and number display** functions
- **Multiplexer support** via I2cController integration
- **Automatic display initialization**

## Hardware Support

### Supported Displays
- **SSD1306** 128x64 OLED displays
- **I2C interface** (address 0x3C typical)
- **Monochrome** (1-bit per pixel)
- **Multiple displays** via I2C multiplexer

### Display Specifications
- **Resolution**: 128x64 pixels
- **Interface**: I2C
- **Default Address**: 0x3C
- **Color Depth**: Monochrome (black/white)
- **Memory**: 1024 bytes framebuffer

## Usage

### Basic Setup

```cpp
#include "DisplayController.h"
#include "I2cController.h"

I2cController i2c;
DisplayController display(&i2c);

void setup() {
    Serial.begin(115200);
    
    // Initialize I2C first
    if (!i2c.initialize(21, 22)) {
        Serial.println("I2C initialization failed!");
        return;
    }
    
    // Initialize display
    if (display.initialize()) {
        Serial.println("Display initialized successfully");
    }
}
```

### Basic Drawing Operations

#### Clear and Update Display

```cpp
void loop() {
    // Clear the display
    display.clear();
    
    // Draw content...
    display.drawString(0, 0, "Hello World!");
    
    // Update display with new content
    display.update();
    
    delay(1000);
}
```

#### Drawing Pixels

```cpp
// Draw individual pixels
display.drawPixel(64, 32, 1);  // Center pixel, white
display.drawPixel(65, 32, 0);  // Next pixel, black

// Create a simple pattern
for (int x = 0; x < 128; x += 8) {
    for (int y = 0; y < 64; y += 8) {
        display.drawPixel(x, y, 1);
    }
}

display.update();
```

#### Drawing Text

```cpp
// Draw a single character
display.drawChar(10, 20, 'A');

// Draw strings
display.drawString(0, 0, "Line 1");
display.drawString(0, 8, "Line 2");
display.drawString(0, 16, "Line 3");

// Draw numbers
int temperature = 25;
display.drawString(0, 24, "Temp: ");
display.drawNumber(42, 24, temperature);

display.update();
```

### Advanced Examples

#### Scrolling Text

```cpp
void scrollingText() {
    for (int x = 128; x > -60; x -= 2) {
        display.clear();
        display.drawString(x, 28, "Scrolling Text");
        display.update();
        delay(50);
    }
}
```

#### Simple Graphics

```cpp
void drawBorder() {
    // Draw border around display
    for (int x = 0; x < 128; x++) {
        display.drawPixel(x, 0, 1);    // Top
        display.drawPixel(x, 63, 1);   // Bottom
    }
    for (int y = 0; y < 64; y++) {
        display.drawPixel(0, y, 1);    // Left
        display.drawPixel(127, y, 1);  // Right
    }
    display.update();
}
```

#### Multi-line Status Display

```cpp
void displayStatus(float temp, int humidity, bool connected) {
    display.clear();
    
    // Title
    display.drawString(35, 0, "MicroEden");
    
    // Temperature
    display.drawString(0, 16, "Temp: ");
    display.drawNumber(42, 16, (int)temp);
    display.drawString(65, 16, "C");
    
    // Humidity
    display.drawString(0, 26, "Humidity: ");
    display.drawNumber(72, 26, humidity);
    display.drawString(95, 26, "%");
    
    // Connection status
    display.drawString(0, 36, "WiFi: ");
    display.drawString(42, 36, connected ? "OK" : "ERR");
    
    display.update();
}
```

## API Reference

### Constructor

#### `DisplayController(I2cController* i2c_controller)`
Creates a DisplayController instance.
- **Parameters**: `i2c_controller` - Pointer to initialized I2cController

### Public Methods

#### `bool initialize()`
Initializes the SSD1306 display with default settings.
- **Returns**: `true` if initialization successful, `false` otherwise
- **Note**: Activates multiplexer channel 1 by default

#### `bool clear()`
Clears the framebuffer and updates the display.
- **Returns**: `true` if operation successful, `false` otherwise

#### `bool update()`
Sends the current framebuffer to the display.
- **Returns**: `true` if update successful, `false` otherwise

#### `bool drawPixel(uint8_t x, uint8_t y, uint8_t color)`
Draws a single pixel in the framebuffer.
- **Parameters**:
  - `x` - X coordinate (0-127)
  - `y` - Y coordinate (0-63)
  - `color` - Pixel color (0=black, 1=white)
- **Returns**: `true` if coordinates valid, `false` otherwise

#### `bool drawChar(uint8_t x, uint8_t y, char c)`
Draws a single character using the built-in 5x7 font.
- **Parameters**:
  - `x` - X coordinate for character position
  - `y` - Y coordinate for character position
  - `c` - Character to draw (ASCII 32-126)
- **Returns**: `true` if successful, `false` otherwise

#### `bool drawString(uint8_t x, uint8_t y, const char* str)`
Draws a null-terminated string.
- **Parameters**:
  - `x` - X coordinate for string start
  - `y` - Y coordinate for string start
  - `str` - String to draw
- **Returns**: `true` if successful, `false` otherwise

#### `bool drawNumber(uint8_t x, uint8_t y, int number)`
Draws an integer number.
- **Parameters**:
  - `x` - X coordinate for number start
  - `y` - Y coordinate for number start
  - `number` - Integer to draw
- **Returns**: `true` if successful, `false` otherwise

## Display Layout

### Coordinate System
```
(0,0) --------------------------------- (127,0)
|                                            |
|                                            |
|              128 x 64                      |
|                                            |
|                                            |
(0,63) -------------------------------- (127,63)
```

### Font Characteristics
- **Size**: 5x7 pixels per character
- **Spacing**: 6 pixels width (5 + 1 space)
- **Characters per line**: ~21 characters
- **Lines per display**: ~9 lines
- **Character set**: ASCII 32-126 (printable characters)

### Memory Layout
- **Framebuffer size**: 1024 bytes (128 × 64 ÷ 8)
- **Page organization**: 8 pages of 128 bytes each
- **Bit mapping**: Vertical bytes (8 pixels per byte)

## Configuration

### Display Settings
```cpp
#define DISPLAY_WIDTH  128     // Display width in pixels
#define DISPLAY_HEIGHT 64      // Display height in pixels
#define DISPLAY_ADDRESS 0x3C   // Default I2C address
```

### Multiplexer Integration
The DisplayController automatically uses multiplexer channel 1:
```cpp
// Automatic multiplexer activation in initialize() and update()
i2c->multiplexerActivateChannel(0x70, 1);
```

### SSD1306 Initialization Sequence
The library uses an optimized initialization sequence:
- Display off during setup
- Horizontal addressing mode
- Normal display orientation
- Maximum contrast (0xFF)
- Charge pump enabled
- Display on

## Error Handling

```cpp
// Check I2C controller
if (!display.initialize()) {
    Serial.println("Display initialization failed!");
    Serial.println("Check:");
    Serial.println("- I2C connections");
    Serial.println("- Display power");
    Serial.println("- Multiplexer channel");
    return;
}

// Validate coordinates
if (!display.drawPixel(200, 100, 1)) {
    Serial.println("Invalid pixel coordinates!");
}
```

## Performance Considerations

### Update Frequency
- **Full update**: ~15ms for complete framebuffer transfer
- **Recommended frequency**: 10-60 FPS maximum
- **Power consumption**: Higher update rates increase power usage

### Memory Usage
- **Framebuffer**: 1024 bytes RAM
- **Font data**: ~475 bytes program memory
- **Stack usage**: Minimal during operation

### Optimization Tips
```cpp
// Batch operations before updating
display.clear();
display.drawString(0, 0, "Line 1");
display.drawString(0, 8, "Line 2");
display.drawString(0, 16, "Line 3");
display.update();  // Single update for all changes

// Avoid frequent updates in loops
for (int i = 0; i < 100; i++) {
    display.drawPixel(i, 32, 1);
    // Don't call update() here
}
display.update();  // Update once after loop
```

## Troubleshooting

### Common Issues

1. **Display not initializing**
   - Check I2C connections (SDA, SCL, VCC, GND)
   - Verify display address (use I2C scanner)
   - Ensure multiplexer channel is correct

2. **Garbled display**
   - Check power supply voltage (3.3V)
   - Verify I2C clock speed compatibility
   - Check for electrical interference

3. **Text not displaying**
   - Verify character is in supported range (ASCII 32-126)
   - Check if coordinates are within display bounds
   - Ensure update() is called after drawing

### Debug Output
```cpp
// Enable detailed debugging
Serial.println("Display initialization steps:");
// Library automatically prints initialization status
```

## Dependencies

- **I2cController** - For I2C communication
- **DisplayFont** - For character rendering
- **Arduino Core** - For basic functionality

## Example Applications

- **Status displays** for sensor readings
- **Menu systems** for user interfaces
- **Data logging** with real-time display
- **Diagnostic displays** for system monitoring
- **Simple graphics** and animations

## License

This library is part of the MicroEden project.
