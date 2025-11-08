# DisplayFont

A compact 5x7 pixel ASCII font library for monochrome displays in the MicroEden project.

## Overview

The DisplayFont library provides a complete 5x7 pixel font for ASCII characters 32-126 (95 printable characters). It's optimized for small monochrome displays like OLED screens and designed for minimal memory usage while maintaining readability.

## Features

- **5x7 pixel font** for excellent readability on small displays
- **Complete ASCII set** (characters 32-126)
- **Compact storage** - only 475 bytes total
- **Monochrome optimized** for 1-bit displays
- **Easy integration** with display controllers
- **ROM storage** to preserve RAM

## Font Specifications

### Character Set
- **Range**: ASCII 32-126 (95 characters)
- **Coverage**: All printable ASCII characters
- **Missing characters**: Extended ASCII, Unicode, special symbols

### Font Metrics
- **Character size**: 5×7 pixels
- **Recommended spacing**: 6×8 pixels (includes 1-pixel gaps)
- **Characters per 128px line**: ~21 characters
- **Lines per 64px display**: ~8 lines

### Supported Characters
```
 !"#$%&'()*+,-./0123456789:;<=>?
@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\]^_
`abcdefghijklmnopqrstuvwxyz{|}~
```

## Usage

### Basic Integration

```cpp
#include "DisplayFont.h"

// Access font data directly
const uint8_t* getCharacterData(char c) {
    if (c < 32 || c > 126) {
        c = '?';  // Use '?' for unsupported characters
    }
    return font[c - 32];  // font array is 0-indexed for ASCII 32-126
}
```

### Drawing Characters

```cpp
void drawCharacter(uint8_t x, uint8_t y, char c) {
    if (c < 32 || c > 126) {
        c = '?';  // Replace unsupported characters
    }
    
    const uint8_t* char_data = font[c - 32];
    
    for (int col = 0; col < 5; col++) {
        uint8_t column = char_data[col];
        for (int row = 0; row < 7; row++) {
            if (column & (1 << row)) {
                // Draw pixel at (x + col, y + row)
                drawPixel(x + col, y + row, 1);
            }
        }
    }
}
```

### String Rendering

```cpp
void drawString(uint8_t x, uint8_t y, const char* str) {
    uint8_t cursor_x = x;
    
    for (int i = 0; str[i] != '\0'; i++) {
        drawCharacter(cursor_x, y, str[i]);
        cursor_x += 6;  // Move to next character position (5 + 1 spacing)
        
        // Handle line wrapping at display edge
        if (cursor_x > 122) {  // 128 - 6 pixels for character
            cursor_x = 0;
            y += 8;  // Move to next line (7 + 1 spacing)
        }
    }
}
```

## Font Data Format

### Storage Format
Each character is stored as 5 bytes representing 5 columns of 7 pixels each:

```cpp
// Example: Character 'A' (ASCII 65)
font[33] = {0x7E, 0x09, 0x09, 0x09, 0x7E}
//          |||| |||| |||| |||| ||||
//          vvvv vvvv vvvv vvvv vvvv
//         .###. 
//         #...#
//         #...#
//         #####
//         #...#
//         #...#
//         #...#
```

### Bit Mapping
- **Bit 0 (LSB)**: Top pixel of column
- **Bit 6**: Bottom pixel of column  
- **Bit 7**: Unused (always 0)

### Array Index Calculation
```cpp
// Convert ASCII character to array index
uint8_t getIndex(char c) {
    if (c < 32 || c > 126) return 31;  // '?' character index
    return c - 32;
}
```

## Character Examples

### Numbers (0-9)
```
 ###   #   ###  ###  #.#  #### .##  #### .##  .##
#...# .#  #...# ...# #.#  #... #... ....# #..# #..#
#.#.# .#  #...# ...# #.#  #... #... ...#. #..# #..#
#...# .#  .##.. ###. ### .###  ### ..#.. .##. .###
#...# .#  #....    # ..#  ....# #..# .#... #..# ...#
#...# .#  #....    # ..#  ....# #..# #.... #..# ...#
.###. ### ####  ###. ..#  ####  .##  #.... .##  ###.
```

### Letters (A-Z sample)
```
.###.  ####   ###   ####  ##### #####  ####  #...#
#...#  #...#  #...# #...# #.... #....  #...# #...#
#...#  #...#  #.... #...# #.... #....  #.... #...#
#####  ####   #.... #...# ####. ####.  #.### #####
#...#  #...#  #.... #...# #.... #....  #...# #...#
#...#  #...#  #...# #...# #.... #....  #...# #...#
#...#  ####   .###  ####  ##### #....  .###  #...#
```

## Memory Usage

### Storage Requirements
- **Total font data**: 475 bytes (95 characters × 5 bytes)
- **Storage location**: Program memory (PROGMEM)
- **RAM usage**: 0 bytes (read-only data)

### Memory Layout
```cpp
// Font array structure
const uint8_t font[95][5] = {
    // ASCII 32 (space)
    {0x00, 0x00, 0x00, 0x00, 0x00},
    // ASCII 33 (!)
    {0x00, 0x00, 0x5F, 0x00, 0x00},
    // ... (93 more characters)
    // ASCII 126 (~)
    {0x02, 0x01, 0x02, 0x04, 0x02}
};
```

## Integration Examples

### With DisplayController

```cpp
#include "DisplayController.h"
#include "DisplayFont.h"

// The DisplayController automatically uses DisplayFont
DisplayController display(&i2c);

void setup() {
    display.initialize();
    display.drawString(0, 0, "Hello Font!");
    display.update();
}
```

### Custom Font Renderer

```cpp
class CustomFontRenderer {
private:
    DisplayController* display;
    
public:
    CustomFontRenderer(DisplayController* disp) : display(disp) {}
    
    void drawText(uint8_t x, uint8_t y, const char* text, bool inverted = false) {
        uint8_t cursor_x = x;
        
        for (int i = 0; text[i]; i++) {
            drawChar(cursor_x, y, text[i], inverted);
            cursor_x += 6;
        }
    }
    
private:
    void drawChar(uint8_t x, uint8_t y, char c, bool inverted) {
        if (c < 32 || c > 126) c = '?';
        
        const uint8_t* char_data = font[c - 32];
        
        for (int col = 0; col < 5; col++) {
            for (int row = 0; row < 7; row++) {
                bool pixel = char_data[col] & (1 << row);
                if (inverted) pixel = !pixel;
                display->drawPixel(x + col, y + row, pixel ? 1 : 0);
            }
        }
    }
};
```

## Advanced Features

### Character Width Calculation

```cpp
uint8_t getCharWidth(char c) {
    // All characters in this font are 5 pixels wide
    return 5;
}

uint8_t getStringWidth(const char* str) {
    uint8_t width = 0;
    for (int i = 0; str[i]; i++) {
        width += 6;  // 5 pixels + 1 spacing
    }
    return width > 0 ? width - 1 : 0;  // Remove last spacing
}
```

### Text Alignment

```cpp
void drawCenteredText(const char* text, uint8_t y) {
    uint8_t text_width = getStringWidth(text);
    uint8_t x = (128 - text_width) / 2;  // Center on 128px wide display
    display.drawString(x, y, text);
}

void drawRightAlignedText(const char* text, uint8_t y) {
    uint8_t text_width = getStringWidth(text);
    uint8_t x = 128 - text_width;
    display.drawString(x, y, text);
}
```

## Character Set Reference

### Control and Special Characters (32-47)
```
' '  !   "   #   $   %   &   '   (   )   *   +   ,   -   .   /
```

### Numbers (48-57)
```
0   1   2   3   4   5   6   7   8   9
```

### Symbols and Uppercase (58-90)
```
:   ;   <   =   >   ?   @   A   B   C   D   E   F   G   H   I
J   K   L   M   N   O   P   Q   R   S   T   U   V   W   X   Y   Z
```

### Special Characters and Lowercase (91-126)
```
[   \   ]   ^   _   `   a   b   c   d   e   f   g   h   i   j
k   l   m   n   o   p   q   r   s   t   u   v   w   x   y   z
{   |   }   ~
```

## Limitations

- **Fixed width**: All characters are 5 pixels wide
- **ASCII only**: No extended Unicode support
- **Monochrome**: Single bit per pixel
- **Limited size**: 7 pixels tall maximum
- **No anti-aliasing**: Pure bitmap font

## Performance

- **Access time**: Constant O(1) for any character
- **Memory access**: Direct array lookup, very fast
- **No computation**: Pre-rendered bitmaps
- **Cache friendly**: Small, contiguous data structure

## Dependencies

- **Arduino Core** - For uint8_t data types
- **No external libraries** required

## License

This library is part of the MicroEden project.
