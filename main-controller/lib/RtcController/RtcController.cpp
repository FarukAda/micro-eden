#include "RtcController.h"

RtcController::RtcController(I2cController* i2c_controller) : i2c(i2c_controller), initialized(false) {
}

bool RtcController::initialize() {
    Serial.println("----------------------------- RTC Controller -----------------------------");

    if (!i2c) {
        Serial.println("I2C controller not set!");
        return false;
    }
    
    Serial.println("Initializing RTC...");
    
    // Based on error logs, RTC might be on channel 0 with communication issues
    Serial.println("Trying RTC on channel 0 with multiple attempts...");
    
    for (int attempt = 0; attempt < 3; attempt++) {
        Serial.print("Attempt ");
        Serial.print(attempt + 1);
        Serial.print("...");
        
        // Try channel 0 with delays
        i2c->multiplexerActivateChannel(TCA9548A_ADDR, 0);
        delay(50); // Longer delay for stabilization
        
        uint8_t control_register = 0x00;
        if (i2c->readRegister(RTC_ADDRESS, 0x0E, &control_register, 1)) {
            Serial.println(" RTC found on channel 0!");
            control_register &= ~(1 << 7);
            if (!i2c->writeRegister(RTC_ADDRESS, 0x0E, control_register)) {
                Serial.println("Failed to enable RTC oscillator");
                return false;
            }
            initialized = true;
            Serial.println("RTC oscillator enabled");
            return true;
        } else {
            Serial.println(" Failed");
        }
    }
    
    // If channel 0 failed, try other channels quickly
    Serial.println("Trying other channels...");
    for (uint8_t channel = 1; channel < 8; channel++) {
        i2c->multiplexerActivateChannel(TCA9548A_ADDR, channel);
        delay(10);
        
        uint8_t control_register = 0x00;
        if (i2c->readRegister(RTC_ADDRESS, 0x0E, &control_register, 1)) {
            Serial.print("RTC found on channel ");
            Serial.println(channel);
            control_register &= ~(1 << 7);
            if (!i2c->writeRegister(RTC_ADDRESS, 0x0E, control_register)) {
                Serial.println("Failed to enable RTC oscillator");
                return false;
            }
            initialized = true;
            Serial.println("RTC oscillator enabled");
            return true;
        }
    }
    
    Serial.println("RTC not found on any channel - device may not be connected");
    return false;
}

RtcTime RtcController::getTime() {
    RtcTime rtc_time = {0};
    
    if (!initialized) {
        Serial.println("RTC not initialized!");
        return rtc_time;
    }
    
    // Try direct access first
    uint8_t time_data[7];
    if (i2c->readRegister(RTC_ADDRESS, 0x00, time_data, sizeof(time_data))) {
        // Direct access worked
        rtc_time.seconds = bcdToDecimal(time_data[0]);
        rtc_time.minutes = bcdToDecimal(time_data[1]);
        rtc_time.hours = bcdToDecimal(time_data[2]);
        rtc_time.day_of_week = time_data[3];
        rtc_time.day = bcdToDecimal(time_data[4]);
        rtc_time.month = bcdToDecimal(time_data[5]);
        rtc_time.year = 2000 + bcdToDecimal(time_data[6]);
        return rtc_time;
    }
    
    // Try with multiplexer
    if (!i2c->multiplexerActivateChannel(TCA9548A_ADDR, 0)) {
        Serial.println("Failed to activate multiplexer channel 0 for RTC");
        return rtc_time;
    }
    
    if (!i2c->readRegister(RTC_ADDRESS, 0x00, time_data, sizeof(time_data))) {
        Serial.println("Failed to read time from RTC");
        return rtc_time;
    }

    rtc_time.seconds = bcdToDecimal(time_data[0]);
    rtc_time.minutes = bcdToDecimal(time_data[1]);
    rtc_time.hours = bcdToDecimal(time_data[2]);
    rtc_time.day_of_week = time_data[3];
    rtc_time.day = bcdToDecimal(time_data[4]);
    rtc_time.month = bcdToDecimal(time_data[5]);
    rtc_time.year = 2000 + bcdToDecimal(time_data[6]);

    return rtc_time;
}

bool RtcController::setTime(const RtcTime& time) {
    if (!initialized) {
        Serial.println("RTC not initialized!");
        return false;
    }

    // Try direct access first
    uint8_t time_data[7] = {
        decimalToBcd(time.seconds),
        decimalToBcd(time.minutes),
        decimalToBcd(time.hours),
        time.day_of_week,
        decimalToBcd(time.day),
        decimalToBcd(time.month),
        decimalToBcd(time.year % 100)
    };

    bool success = true;
    for (uint8_t i = 0; i < sizeof(time_data); i++) {
        if (!i2c->writeRegister(RTC_ADDRESS, 0x00 + i, time_data[i])) {
            success = false;
            break;
        }
    }
    
    if (success) {
        Serial.println("RTC time successfully written (direct access)");
        return true;
    }

    // Try with multiplexer
    if (!i2c->multiplexerActivateChannel(TCA9548A_ADDR, 0)) {
        Serial.println("Failed to activate multiplexer channel 0 for RTC");
        return false;
    }

    for (uint8_t i = 0; i < sizeof(time_data); i++) {
        if (!i2c->writeRegister(RTC_ADDRESS, 0x00 + i, time_data[i])) {
            Serial.print("Failed to write to RTC register 0x");
            Serial.println(0x00 + i, HEX);
            return false;
        }
    }

    Serial.println("RTC time successfully written");
    return true;
}

void RtcController::printTime() {
    RtcTime time = getTime();
    
    Serial.print("RTC Time: ");
    if (time.hours < 10) Serial.print("0");
    Serial.print(time.hours);
    Serial.print(":");
    if (time.minutes < 10) Serial.print("0");
    Serial.print(time.minutes);
    Serial.print(":");
    if (time.seconds < 10) Serial.print("0");
    Serial.println(time.seconds);
}

void RtcController::printDate() {
    RtcTime time = getTime();
    
    Serial.print("RTC Date: ");
    Serial.print(time.year);
    Serial.print("-");
    if (time.month < 10) Serial.print("0");
    Serial.print(time.month);
    Serial.print("-");
    if (time.day < 10) Serial.print("0");
    Serial.print(time.day);
    Serial.print(" (Day of Week: ");
    Serial.print(time.day_of_week);
    Serial.println(")");
}

uint8_t RtcController::decimalToBcd(uint8_t decimal) {
    return ((decimal / 10) << 4) | (decimal % 10);
}

uint8_t RtcController::bcdToDecimal(uint8_t bcd) {
    return ((bcd >> 4) * 10) + (bcd & 0x0F);
}
