# RtcController

A Real-Time Clock (RTC) library for ESP32 devices in the MicroEden project, providing accurate timekeeping with DS3231/DS1307 support.

## Overview

The RtcController provides a simple interface for reading and setting time on I2C-based Real-Time Clock modules. It maintains accurate time even when the main system is powered off, using a backup battery for continuous operation.

## Features

- **DS3231 and DS1307 RTC support** via I2C communication
- **Battery-backed timekeeping** for continuous operation
- **BCD conversion handling** for RTC data format
- **Multiplexer support** via I2cController integration
- **Simple time structure** for easy date/time manipulation
- **Serial debugging** with formatted time/date output
- **Automatic oscillator management**

## Hardware Support

### Supported RTC Modules
- **DS3231**: High-precision RTC with temperature compensation
- **DS1307**: Basic RTC with external crystal
- **Compatible modules**: Most I2C RTC chips with similar register layout

### RTC Specifications
- **Interface**: I2C (address 0x68)
- **Accuracy**: ±2ppm (DS3231), ±2min/month (DS1307)
- **Battery backup**: CR2032 or similar
- **Temperature range**: -40°C to +85°C
- **I2C speed**: Up to 400kHz

## Usage

### Basic Setup

```cpp
#include "RtcController.h"
#include "I2cController.h"

I2cController i2c;
RtcController rtc(&i2c);

void setup() {
    Serial.begin(115200);
    
    // Initialize I2C first
    if (!i2c.initialize(21, 22)) {
        Serial.println("I2C initialization failed!");
        return;
    }
    
    // Initialize RTC
    if (rtc.initialize()) {
        Serial.println("RTC initialized successfully");
    }
}
```

### Reading Time

#### Get Current Time

```cpp
void loop() {
    RtcTime current_time = rtc.getTime();
    
    Serial.print("Current time: ");
    Serial.print(current_time.hours);
    Serial.print(":");
    Serial.print(current_time.minutes);
    Serial.print(":");
    Serial.println(current_time.seconds);
    
    delay(1000);
}
```

#### Formatted Time Display

```cpp
void displayCurrentTime() {
    // Use built-in formatting functions
    Serial.print("Time: ");
    rtc.printTime();    // Prints: HH:MM:SS
    
    Serial.print("Date: ");
    rtc.printDate();    // Prints: DD/MM/YYYY
}
```

#### Complete Date/Time Information

```cpp
void showCompleteDateTime() {
    RtcTime time = rtc.getTime();
    
    Serial.print("Date: ");
    Serial.print(time.day);
    Serial.print("/");
    Serial.print(time.month);
    Serial.print("/");
    Serial.println(time.year);
    
    Serial.print("Time: ");
    if (time.hours < 10) Serial.print("0");
    Serial.print(time.hours);
    Serial.print(":");
    if (time.minutes < 10) Serial.print("0");
    Serial.print(time.minutes);
    Serial.print(":");
    if (time.seconds < 10) Serial.print("0");
    Serial.println(time.seconds);
    
    // Day of week (1-7, where 1 = Sunday)
    const char* days[] = {"", "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
    Serial.print("Day: ");
    Serial.println(days[time.day_of_week]);
}
```

### Setting Time

#### Set Specific Date/Time

```cpp
void setInitialTime() {
    RtcTime new_time;
    
    // Set date: January 15, 2025
    new_time.year = 2025;
    new_time.month = 1;
    new_time.day = 15;
    new_time.day_of_week = 4;  // Wednesday (1=Sunday, 7=Saturday)
    
    // Set time: 14:30:00 (2:30 PM)
    new_time.hours = 14;
    new_time.minutes = 30;
    new_time.seconds = 0;
    
    if (rtc.setTime(new_time)) {
        Serial.println("Time set successfully");
    } else {
        Serial.println("Failed to set time");
    }
}
```

#### Set from Serial Input

```cpp
void setTimeFromSerial() {
    Serial.println("Enter time (HH MM SS DD MM YYYY DOW):");
    Serial.println("Example: 14 30 0 15 1 2025 4");
    
    while (Serial.available() < 7) {
        delay(100);  // Wait for input
    }
    
    RtcTime new_time;
    new_time.hours = Serial.parseInt();
    new_time.minutes = Serial.parseInt();
    new_time.seconds = Serial.parseInt();
    new_time.day = Serial.parseInt();
    new_time.month = Serial.parseInt();
    new_time.year = Serial.parseInt();
    new_time.day_of_week = Serial.parseInt();
    
    if (rtc.setTime(new_time)) {
        Serial.println("Time updated from serial input");
        rtc.printTime();
        rtc.printDate();
    }
}
```

### Advanced Examples

#### Time-Based Events

```cpp
void timeBasedControl() {
    RtcTime time = rtc.getTime();
    
    // Turn on lights at sunset (18:00)
    if (time.hours == 18 && time.minutes == 0 && time.seconds == 0) {
        Serial.println("Sunset - turning on lights");
        // Control lights here
    }
    
    // Turn off lights at bedtime (23:00)
    if (time.hours == 23 && time.minutes == 0 && time.seconds == 0) {
        Serial.println("Bedtime - turning off lights");
        // Control lights here
    }
    
    // Daily sensor readings at noon
    if (time.hours == 12 && time.minutes == 0 && time.seconds == 0) {
        Serial.println("Daily sensor reading");
        // Take sensor readings
    }
}
```

#### Data Logging with Timestamps

```cpp
void logSensorData(float temperature, float humidity) {
    RtcTime timestamp = rtc.getTime();
    
    // Format: YYYY-MM-DD HH:MM:SS,TEMP,HUMID
    Serial.print(timestamp.year);
    Serial.print("-");
    if (timestamp.month < 10) Serial.print("0");
    Serial.print(timestamp.month);
    Serial.print("-");
    if (timestamp.day < 10) Serial.print("0");
    Serial.print(timestamp.day);
    Serial.print(" ");
    if (timestamp.hours < 10) Serial.print("0");
    Serial.print(timestamp.hours);
    Serial.print(":");
    if (timestamp.minutes < 10) Serial.print("0");
    Serial.print(timestamp.minutes);
    Serial.print(":");
    if (timestamp.seconds < 10) Serial.print("0");
    Serial.print(timestamp.seconds);
    Serial.print(",");
    Serial.print(temperature);
    Serial.print(",");
    Serial.println(humidity);
}
```

#### Weekly Schedule

```cpp
void weeklySchedule() {
    RtcTime time = rtc.getTime();
    
    // Weekend behavior (Saturday=7, Sunday=1)
    if (time.day_of_week == 1 || time.day_of_week == 7) {
        Serial.println("Weekend mode");
        // Different behavior for weekends
    } 
    // Weekday behavior (Monday=2 to Friday=6)
    else if (time.day_of_week >= 2 && time.day_of_week <= 6) {
        Serial.println("Weekday mode");
        
        // Work hours (9 AM to 5 PM)
        if (time.hours >= 9 && time.hours < 17) {
            Serial.println("Work hours active");
        }
    }
}
```

## API Reference

### Data Structures

#### `RtcTime` Structure
```cpp
struct RtcTime {
    uint8_t seconds;      // 0-59
    uint8_t minutes;      // 0-59  
    uint8_t hours;        // 0-23 (24-hour format)
    uint8_t day_of_week;  // 1-7 (1=Sunday, 7=Saturday)
    uint8_t day;          // 1-31
    uint8_t month;        // 1-12
    uint16_t year;        // Full year (e.g., 2025)
};
```

### Constructor

#### `RtcController(I2cController* i2c_controller)`
Creates an RtcController instance.
- **Parameters**: `i2c_controller` - Pointer to initialized I2cController

### Public Methods

#### `bool initialize()`
Initializes the RTC module and enables the oscillator.
- **Returns**: `true` if initialization successful, `false` otherwise
- **Note**: Activates multiplexer channel 0 by default

#### `RtcTime getTime()`
Reads the current time from the RTC.
- **Returns**: `RtcTime` structure with current date/time
- **Note**: Returns zeros if read fails

#### `bool setTime(const RtcTime& time)`
Sets the RTC to the specified time.
- **Parameters**: `time` - RtcTime structure with desired date/time
- **Returns**: `true` if time set successfully, `false` otherwise

#### `void printTime()`
Prints the current time in HH:MM:SS format to Serial.

#### `void printDate()`
Prints the current date in DD/MM/YYYY format to Serial.

## Configuration

### I2C Settings
```cpp
#define RTC_ADDRESS 0x68  // Standard DS3231/DS1307 address
```

### Multiplexer Integration
The RtcController automatically uses multiplexer channel 0:
```cpp
// Automatic multiplexer activation in initialize() and operations
i2c->multiplexerActivateChannel(0x70, 0);
```

### BCD Conversion
The library handles Binary-Coded Decimal conversion automatically:
```cpp
// Internal conversion functions
uint8_t decimalToBcd(uint8_t decimal);  // Convert 25 -> 0x25
uint8_t bcdToDecimal(uint8_t bcd);      // Convert 0x25 -> 25
```

## Time Format Details

### 24-Hour Format
- **Hours**: 0-23 (midnight = 0, noon = 12, 11 PM = 23)
- **No AM/PM**: Always 24-hour format

### Day of Week Encoding
```cpp
1 = Sunday
2 = Monday  
3 = Tuesday
4 = Wednesday
5 = Thursday
6 = Friday
7 = Saturday
```

### Year Handling
- **Storage**: 2-digit year in RTC (0-99)
- **API**: 4-digit year (automatically adds/subtracts 2000)
- **Range**: 2000-2099

## Battery Backup

### Battery Requirements
- **Type**: CR2032 lithium coin cell (typical)
- **Voltage**: 3V nominal
- **Life**: 2-10 years (depending on RTC module)
- **Function**: Maintains time when main power is off

### Battery Status
```cpp
// Check if RTC lost time (battery dead or first use)
void checkRTCStatus() {
    RtcTime time = rtc.getTime();
    
    // Check for invalid time (indicates battery issue)
    if (time.year < 2020 || time.year > 2030) {
        Serial.println("RTC may need time reset - check battery");
        setInitialTime();  // Set correct time
    }
}
```

## Error Handling

```cpp
// Check RTC initialization
if (!rtc.initialize()) {
    Serial.println("RTC initialization failed!");
    Serial.println("Check:");
    Serial.println("- I2C connections");
    Serial.println("- RTC module power");
    Serial.println("- Multiplexer channel 0");
    Serial.println("- Battery installation");
    return;
}

// Validate time data
RtcTime time = rtc.getTime();
if (time.year == 0) {
    Serial.println("Failed to read RTC time");
    Serial.println("Check I2C communication");
}

// Verify time setting
if (!rtc.setTime(new_time)) {
    Serial.println("Failed to set RTC time");
    Serial.println("Check RTC write protection");
}
```

## Accuracy and Drift

### DS3231 (High Precision)
- **Accuracy**: ±2ppm (±2 minutes per year)
- **Temperature compensation**: Built-in
- **Crystal**: Internal TCXO (Temperature Compensated)

### DS1307 (Basic)
- **Accuracy**: ±2 minutes per month (typical)
- **Temperature sensitivity**: Yes
- **Crystal**: External 32.768kHz required

### Drift Compensation
```cpp
// Check and correct for known drift
void correctDrift() {
    // If RTC gains 1 minute per month, correct monthly
    RtcTime time = rtc.getTime();
    
    if (time.day == 1 && time.hours == 0 && time.minutes == 1) {
        // Subtract 1 minute on first day of month
        time.minutes = 0;
        rtc.setTime(time);
        Serial.println("Applied drift correction");
    }
}
```

## Troubleshooting

### Common Issues

1. **Time resets to 2000**
   - Battery dead or not installed
   - Check battery connections
   - Replace CR2032 battery

2. **Time reading fails**
   - I2C communication issue
   - Check SDA/SCL connections  
   - Verify multiplexer channel

3. **Time drifts rapidly**
   - Poor quality crystal (DS1307)
   - Temperature effects
   - Consider upgrading to DS3231

### Debug Information
```cpp
// The library provides status information:
// - Oscillator enable status
// - I2C communication results
// - Multiplexer activation status
// - Time read/write confirmations
```

## Dependencies

- **I2cController** - For I2C communication
- **Arduino Core** - For basic functionality

## Example Applications

- **Data logging** with accurate timestamps
- **Scheduled operations** (irrigation, lighting)
- **Event triggering** based on time of day
- **Long-term monitoring** with time correlation
- **Backup timekeeping** for network-disconnected devices

## License

This library is part of the MicroEden project.
