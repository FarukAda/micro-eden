#include "I2cController.h"

// Initialize the I2C module
I2cController::I2cController() : initialized(false), sda_pin(-1), scl_pin(-1), clock_speed(I2C_CLOCK_SPEED) {}

bool I2cController::initialize(int sda_pin, int scl_pin, uint32_t clock_speed) {
    Serial.println("----------------------------- I2C Controller -----------------------------");
    if (initialized) {
        return true;
    }

    this->sda_pin = sda_pin;
    this->scl_pin = scl_pin;
    this->clock_speed = clock_speed;

    delay(100);
    bool success = Wire.begin(sda_pin, scl_pin);
    if (!success) {
        Serial.println("Failed to initialize I2C bus!");
        return false;
    }

    Wire.setClock(clock_speed);
    Wire.beginTransmission(0x00);
    uint8_t error = Wire.endTransmission();
    
    initialized = true;

    discoverDevices();
    discoverMultiplexerDevices();

    Serial.println("----------------------------- I2C Controller -----------------------------");
    return true;
}

// Discover I2C devices and multiplexers
void I2cController::discoverDevices() {
    Serial.println("Scanning for I2C devices...");
    bool found = false;

    for (int address = 1; address < 127; address++) {
        if (deviceResponds(address)) {
            Serial.print("  Address: 0x");
            if (address < 16) Serial.print("0");
            Serial.print(address, HEX);
            
            // Add device identification
            switch (address) {
                case 0x3C:
                case 0x3D:
                    Serial.print(" (OLED Display)");
                    break;
                case 0x68:
                    Serial.print(" (RTC DS3231/DS1307)");
                    break;
                case 0x61:
                    Serial.print(" (SCD30 CO2 Sensor)");
                    break;
                case 0x70:
                case 0x71:
                case 0x72:
                case 0x73:
                case 0x74:
                case 0x75:
                case 0x76:
                case 0x77:
                    if (address >= 0x70 && address <= 0x77) {
                        Serial.print(" (TCA9548A Multiplexer or BMP/BME sensor)");
                    }
                    break;
            }
            Serial.println();
            found = true;
        }
    }
    
    if (!found) {
        Serial.println("  No devices found");
    }
    Serial.println("Done scanning.\n");
}

void I2cController::discoverMultiplexerDevices() {
    Serial.println("Scanning for multiplexer I2C devices...");
    int total_devices = 0;
    
    for (uint8_t channel = 0; channel < 8; channel++) {
        if (!multiplexerActivateChannel(TCA9548A_ADDR, channel)) {
            Serial.print("Failed to activate channel ");
            Serial.println(channel);
            continue;
        }

        int device_count = 0;
        uint8_t device_addresses[127];
        
        for (int address = 1; address < 127; address++) {
            if (deviceResponds(address) && address != TCA9548A_ADDR) {
                device_addresses[device_count++] = address;
            }
        }
        
        if (device_count > 0) {
            total_devices += device_count;
            Serial.print(" Channel ");
            Serial.print(channel);
            Serial.println(":");
            
            for (int i = 0; i < device_count; i++) {
                Serial.print("  Address: 0x");
                if (device_addresses[i] < 16) Serial.print("0");
                Serial.println(device_addresses[i], HEX);
            }
        } else {
            Serial.print(" Channel ");
            Serial.print(channel);
            Serial.println(": No devices found.");
        }
    }
    
    Serial.print("Multiplexer scan complete. Total devices: ");
    Serial.println(total_devices);
    Serial.println();
}

// Read and Write to/from register
bool I2cController::writeRegister(uint8_t device_address, uint8_t reg_address, uint8_t data) {
    Wire.beginTransmission(device_address);
    Wire.write(reg_address);
    Wire.write(data);
    return (Wire.endTransmission() == 0);
}

bool I2cController::readRegister(uint8_t device_address, uint8_t reg_address, uint8_t* data, size_t length){
    Wire.beginTransmission(device_address);
    Wire.write(reg_address);
    if (Wire.endTransmission() != 0) {
        return false;
    }

    if (Wire.requestFrom(device_address, length) != length) {
        return false;
    }
    
    for (size_t i = 0; i < length; i++) {
        if (Wire.available()) {
            data[i] = Wire.read();
        } else {
            return false;
        }
    }
    
    return true;
}

// Activate multiplexer channel
bool I2cController::multiplexerActivateChannel(uint8_t multiplexer_address, uint8_t channel) {
    if (!initialized || channel > 7) {
        if (channel > 7) {
            Serial.print("Invalid multiplexer channel: ");
            Serial.println(channel);
        }
        return false;
    }
    
    uint8_t channel_select = 1 << channel;
    
    Wire.beginTransmission(multiplexer_address);
    Wire.write(channel_select);
    uint8_t result = Wire.endTransmission();
    
    if (result != 0) {
        Serial.print("Failed to activate channel ");
        Serial.print(channel);
        Serial.print(" (error: ");
        Serial.print(result);
        Serial.println(")");
    }
    
    return (result == 0);
}

// Check if a device responds at the given address
bool I2cController::deviceResponds(uint8_t address) {
    Wire.beginTransmission(address);
    return (Wire.endTransmission() == 0);
}
