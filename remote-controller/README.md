# MicroEden Remote Controller

![PlatformIO CI](https://github.com/FarukAda/remote-controller/workflows/PlatformIO%20CI/badge.svg)

A wireless ESP32-based touch interface for the MicroEden automated plant cultivation system. Features a 1.28" round LCD display with capacitive touch for configuring and monitoring grow schedules.

## Hardware

### Components
- **MCU**: AZ-Delivery ESP32 DevKit V4
- **Display**: Waveshare 1.28" Round LCD (GC9A01 driver, 240x240 px)
- **Touch**: CST816S capacitive touch controller (I2C)
- **Communication**: ESP-NOW wireless protocol (2.4GHz)

### Pin Configuration
- **LCD SPI**: Default ESP32 SPI pins (see WaveshareDrivers)
- **Touch I2C**: Address 0x15
- **Touch Interrupt**: Configured in DEV_Config.h (TP_INT_PIN)

## System Architecture

This is one of three devices in the MicroEden system:

```
┌─────────────────────┐
│  InputController    │ <- This Device
│  (Remote Display)   │
└──────────┬──────────┘
           │ ESP-NOW
           ▼
┌─────────────────────┐      ┌─────────────────────┐
│  MainController     │◄────►│  RelayController    │
│  (Logic & Sensors)  │      │  (Hardware Control) │
└─────────────────────┘      └─────────────────────┘
```

### Device Communication
- **MainController** → **InputController**: Heartbeat messages with sensor data (temp, humidity, CO2, system status)
- **InputController** → **MainController**: User commands (start/stop schedule, configuration updates, manual overrides)
- **InputController** → **RelayController**: Peer registration only (no direct commands)

### MAC Addresses (Hardcoded)
**⚠️ IMPORTANT**: Update these in `lib/MicroEdenCommon/MicroEdenLib.h:40-43` to match your devices:

```cpp
static constexpr Mac deviceMacs[] = {
    /* MainController */  {{0xE4, 0xB0, 0x63, 0x89, 0x27, 0x28}},
    /* RelayController */ {{68, 25, 0xDD, 0xF0, 0x3E, 0xF0}},
    /* InputController */ {{0xC8, 0xC9, 0xA3, 0xC8, 0x3A, 0x98}}
};
```

To find your ESP32's MAC address:
```cpp
WiFi.mode(WIFI_STA);
uint8_t mac[6];
esp_read_mac(mac, ESP_MAC_WIFI_STA);
// Print mac array
```

## Features

### Plant Growth Stage Management
Configure schedules for 5 growth stages:
1. **Germination** (0-5 days) - 0h light, 22-26°C, 70-90% humidity
2. **Seedling** (14-28 days) - 20h light/4h dark, 20-25°C, 65-70% humidity
3. **Vegetative** (36-64 days) - 18h/6h, 21-29°C, 40-70% humidity
4. **Pre-Flowering** (6-14 days) - 12h/12h, 18-27°C, 40-50% humidity
5. **Flowering** (42-92 days) - 10h/14h, 18-24°C, 30-40% humidity

### Real-time Monitoring
- Temperature (°C with 0.1° precision)
- Relative humidity (%)
- CO2 concentration (ppm)
- Light status (on/off)
- Cooling fan speed (0-100%)
- Airflow speed (0-100%)
- Schedule progress (days completed/total)

### Manual Control
Override automatic systems:
- **Light**: Auto / On / Off
- **Cooling**: Auto / Off / 0-100% (10% increments)
- **Airflow**: Auto / Off / 0-100% (10% increments)

### Touch Gestures
- **Swipe Up/Down**: Adjust values, navigate options
- **Swipe Left/Right**: Navigate screens, confirm/cancel
- **Long Press**: Confirm actions, enter configuration
- **Single Tap**: (Reserved for future use)
- **Double Tap**: (Reserved for future use)

## Building & Flashing

### Prerequisites
```bash
# Install PlatformIO
pip install platformio

# Or use PlatformIO IDE extension for VS Code
```

### Build
```bash
cd remote-controller
pio run
```

### Upload
```bash
# Auto-detect port
pio run --target upload

# Specify port
pio run --target upload --upload-port /dev/ttyUSB0
```

### Monitor Serial
```bash
pio device monitor --baud 115200
```

### Testing
```bash
# Run protocol tests (no hardware required)
pio test -e native

# Note: Hardware-dependent tests in test_menu_controller.cpp.disabled
# require actual ESP32 hardware to run
```

## Configuration

### Update MAC Addresses
1. Flash your ESP32 devices and read MAC addresses from serial output
2. Update `lib/MicroEdenCommon/MicroEdenLib.h:40-43`
3. Rebuild and reflash all devices

### Adjust Timeouts
In `src/main.cpp:14`:
```cpp
const unsigned long HEARTBEAT_TIMEOUT_MS = 10000; // Connection timeout (ms)
```

### Modify Stage Conditions
Edit `lib/MicroEdenCommon/MicroEdenStages.h:31-37` to adjust temperature, humidity, and duration ranges for each growth stage.

## Troubleshooting

### Display shows nothing
1. Check LCD SPI connections
2. Verify `LCD_Init()` succeeds in serial monitor
3. Test backlight with `LCD_SetBacklight(255)`

### Touch not responding
1. Check I2C connections (SDA, SCL, interrupt pin)
2. Verify touch chip ID is 0xB5 in serial output
3. Check `Touch_1IN28_init()` return value

### No communication with MainController
1. Verify MAC addresses match on both devices
2. Check ESP-NOW initialization: should see "Delivery Success" messages
3. Monitor for "Connection to MainController lost!" warnings
4. Ensure devices are within WiFi range (~50m open space)

### Messages rejected
If you see "Received message length mismatch":
- Ensure all devices use the same `MICROEDENLIB_VERSION`
- Check that `MEMessage` structure is identical across devices
- Verify no padding differences between compiler settings

## Continuous Integration

This project uses GitHub Actions for automated testing and building:

- **On every push**: Firmware is built and tests are run
- **Protocol tests**: Run in native environment (no hardware needed)
- **Firmware artifacts**: Automatically uploaded for successful builds
- **Build size analysis**: Included in workflow summary

See `.github/workflows/ci.yml` for details.

## Development

### Project Structure
```
├── src/
│   └── main.cpp              # Entry point, touch handling, message routing
├── lib/
│   ├── MenuController/       # UI state machine & rendering
│   ├── MicroEdenCommon/      # Shared protocol definitions
│   │   ├── MicroEdenLib.h    # Message structures, devices, domains
│   │   ├── MicroEdenComm.*   # ESP-NOW communication layer
│   │   └── MicroEdenStages.h # Growth stage definitions
│   └── WaveshareDrivers/     # LCD & touch hardware drivers
├── include/                  # (Empty - using lib/)
├── test/                     # (No tests yet)
└── platformio.ini            # Build configuration
```

### Adding a New Screen
1. Add enum to `Menus::Screen` in `lib/MenuController/MenuController.h:14-45`
2. Add handler function declaration in `MenuController` class
3. Implement handler in `lib/MenuController/MenuController.cpp`
4. Add case to `MenuController::update()` switch statement
5. Implement draw function if needed

### Adding a New Message Type
1. Define domain in `MEDomain` namespace (`MicroEdenLib.h:71-91`)
2. Define message type enum (e.g., `MEScheduleType`)
3. Update `onMessageReceived()` to handle new domain/type
4. Set `msg.size` to number of payload bytes
5. Pack data into `msg.payload[]` array

## License

[Add your license here]

## Contributing

This is a personal project for the MicroEden automated grow system. See the main repository for contribution guidelines.

## Safety Notes

⚠️ This system controls plant growth environments with heating, cooling, and lighting equipment:
- Ensure proper electrical safety for all connected devices
- Add thermal cutoffs for heating elements
- Implement emergency shutoff mechanisms
- Never leave the system unattended during initial testing
- Monitor for overheating, water leaks, and electrical faults

## Future Improvements

See TODO list:
- [ ] Unit tests for MenuController state machine
- [ ] Configurable MAC addresses (EEPROM storage)
- [ ] ACK/retry mechanism for critical commands
- [ ] Structured logging framework
- [ ] OTA (Over-The-Air) firmware updates
- [ ] Historical data visualization
- [ ] Alert notifications (WiFi/MQTT)

## Credits

- Waveshare for LCD/Touch drivers
- ESP-NOW protocol by Espressif
- PlatformIO for build system
