# MicroEden

**Distributed Embedded Hydroponics Automation System**

MicroEden is an ESP32-based automation system for controlled environment agriculture (CEA). It manages environmental conditions, lighting schedules, water circulation, and nutrient delivery for optimal plant growth from seed to harvest.

---

## System Overview

Three ESP32 controllers communicate wirelessly via ESP-NOW:

| Controller | Hardware | Role |
|------------|----------|------|
| **Main** | ESP32-S3 Freenove | System orchestrator, climate monitoring, scheduling |
| **Relay** | WT32-ETH01 | 16-channel relay control (lights, pumps, valves) |
| **Remote** | AZ-Delivery DevKit V4 | Touch LCD user interface |

---

## Features

### Automated Growth Scheduling
- 5 growth stages: Germination → Seedling → Vegetative → Pre-Flowering → Flowering
- Stage-specific environmental targets (temperature, humidity, light hours)
- Persistent schedule state (survives power outages)

### Environmental Control
- **Monitoring**: CO2, temperature, humidity (SCD30 sensor)
- **Climate**: PWM fan control for cooling and airflow
- **Lighting**: Relay-controlled grow lights with day/night cycles

### Distributed Architecture
- Wireless ESP-NOW communication (~200m range)
- Heartbeat monitoring for fault detection
- Failsafe relay controller (safe mode on connection loss)

### User Interface
- Waveshare 1.28" round touch display
- Real-time metrics display
- Manual override controls

---

## Quick Start

### Prerequisites

- **PlatformIO**: Install via VS Code or CLI
- **Hardware**: ESP32 boards, relay module, sensors (see docs)
- **WiFi**: All controllers must be on same channel

### Flash Controllers

**Option 1: Using Deployment Script** (Recommended)

```bash
# Deploy all three controllers
./tools/deploy.sh all

# Or deploy individually
./tools/deploy.sh main
./tools/deploy.sh relay
./tools/deploy.sh remote

# Monitor serial output
./tools/deploy.sh monitor-main
```

**Option 2: Manual PlatformIO**

```bash
# Main controller
cd main-controller
pio run -t upload -e freenove_esp32_s3_wroom

# Relay controller
cd ../relay-controller
pio run -t upload -e wt32-eth01

# Remote controller
cd ../remote-controller
pio run -t upload -e az-delivery-devkit-v4
```

### Verify Operation

1. **Serial monitors**: Check each controller initializes successfully
2. **Heartbeat**: Remote should show connection to main
3. **Test relay**: Use remote to toggle a light, verify relay clicks

---

## Project Structure

```
/micro-eden
  /shared
    /MicroEdenCommon          # Shared protocol library (ESP-NOW, messages)
  /main-controller            # ESP32-S3 system orchestrator
  /relay-controller           # WT32-ETH01 relay control
  /remote-controller          # Touch display UI
  /docs
    ARCHITECTURE.md           # System design documentation
    RELAY_MAPPING.md          # Relay assignments and wiring
  README.md                   # This file
```

---

## Documentation

- **[Architecture](docs/ARCHITECTURE.md)**: System design, communication protocol, data flow
- **[Relay Mapping](docs/RELAY_MAPPING.md)**: Relay assignments, wiring, safety guidelines
- **[Shared Library](shared/MicroEdenCommon/README.md)**: Protocol library documentation

---

## Hardware Requirements

### Main Controller
- **MCU**: ESP32-S3 (Freenove Wroom)
- **Sensors**: Adafruit SCD30 (CO2/temp/humidity)
- **RTC**: DS3231 I2C real-time clock
- **Display**: I2C LCD (128x64 or similar)
- **Fans**: 2× PWM-compatible (12V/24V)
- **Pins**: I2C (SDA=GPIO8, SCL=GPIO9), PWM (GPIO10, GPIO11)

### Relay Controller
- **MCU**: WT32-ETH01 (ESP32 + Ethernet)
- **Relays**: 16-channel board with 74HC595 shift registers
- **Pins**: LATCH=GPIO12, CLOCK=GPIO13, DATA=GPIO14, OE=GPIO5
- **Power**: 5V for logic, appropriate voltage for relay coils/loads

### Remote Controller
- **MCU**: AZ-Delivery ESP32 DevKit V4
- **Display**: Waveshare 1.28" Round Touch LCD (240×240)
- **Interface**: Capacitive touch with gesture support
- **Connection**: SPI + I2C

---

## Configuration

### Device MAC Addresses

Update MAC addresses in `shared/MicroEdenCommon/MicroEdenLib.h` to match your hardware:

```cpp
static constexpr Mac deviceMacs[] = {
    /* MainController */  {{0xE4, 0xB0, 0x63, 0x89, 0x27, 0x28}},
    /* RelayController */ {{0x44, 0x19, 0xDD, 0xF0, 0x3E, 0xF0}},
    /* InputController */ {{0xC8, 0xC9, 0xA3, 0xC8, 0x3A, 0x98}},
};
```

**Find MAC Address**: Flash a controller and check serial monitor during ESP-NOW init.

### Relay Assignments

See `relay-controller/src/main.cpp` namespace `RelayMap`:

```cpp
LIGHT_MAIN = 0           // Main grow lights
WATER_PUMP = 4           // Circulation pump
NUTRIENT_PUMP_A = 8      // Nutrient dosing
// ... see RELAY_MAPPING.md for full list
```

### Growth Stage Conditions

Edit `shared/MicroEdenCommon/MicroEdenStages.h` for custom stage parameters:

```cpp
/* Vegetative */ { Stage::Vegetative, {36, 50, 64}, 18, 6, 21, 29, 40, 70 }
//                                      ^^^^^^^^^^^  ^^^^  ^  ^^^^  ^^^^^
//                                      durations    light dark temp humidity
```

---

## Safety

### Electrical
- ⚠️ High voltage relay loads - use qualified electrician for wiring
- Install GFCI breakers and proper grounding
- Fuse all high-power loads individually
- Use relay NC contacts for emergency stop

### Software
- Relay controller enters safe mode (all OFF) on communication loss
- Main controller has 30-second watchdog timer
- Schedule state persists to flash every 5 minutes
- Manual override available via remote controller

---

## Development

### Editing Shared Library

**IMPORTANT**: Only edit `/shared/MicroEdenCommon/` - it is the single source of truth.

All controllers reference it via `lib_extra_dirs = ../shared` in `platformio.ini`. Changes automatically propagate on rebuild.

### Adding Message Types

1. Define in `MicroEdenLib.h` (domain/type enums)
2. Implement handler in main/relay controllers
3. Update remote controller UI (if applicable)
4. Document in `docs/ARCHITECTURE.md`

### Building Tests

```bash
# Main controller native tests
cd main-controller
pio test -e native_test

# Remote controller protocol tests
cd remote-controller
pio test -e native
```

---

## Troubleshooting

### Controllers won't communicate
- Verify MAC addresses match actual hardware
- Check all controllers on same WiFi channel
- Inspect serial monitor for ESP-NOW errors
- Ensure protocol version consistent

### Relay controller safe mode
- Check main controller running and sending heartbeat (1 Hz)
- Verify ESP-NOW peer registration
- Test WiFi range/interference
- Monitor serial for timeout messages

### Schedule not persisting
- Check RTC battery (schedule needs accurate time)
- Verify flash memory available
- Monitor serial for Preferences errors
- Test save/restore functions manually

See `docs/ARCHITECTURE.md` for detailed troubleshooting.

---

## Roadmap

### Phase 1 ✅ (Complete)
- [x] Fix shared library inconsistencies
- [x] Implement relay controller
- [x] Create shared library structure
- [x] Comprehensive documentation

### Phase 2 (Planned)
- [ ] Add sensor domains (pH, EC, water level)
- [ ] Implement nutrient dosing automation
- [ ] Web interface via WT32-ETH01 Ethernet
- [ ] Data logging to SD card

### Phase 3 (Future)
- [ ] Multi-zone support
- [ ] VPD-based climate control
- [ ] Mobile app integration
- [ ] ML-optimized growth parameters

---

## Contributing

1. Fork the repository
2. Create feature branch (`git checkout -b feature/amazing-feature`)
3. Test on hardware (all three controllers)
4. Update documentation
5. Commit changes (`git commit -m 'Add amazing feature'`)
6. Push to branch (`git push origin feature/amazing-feature`)
7. Open Pull Request

**Development Guidelines**:
- Follow existing code style
- Update shared library documentation
- Test ESP-NOW communication thoroughly
- Verify safe mode triggers correctly

---

## License

This project is open source. See LICENSE file for details.

---

## Acknowledgments

- **Adafruit**: SCD30 sensor library
- **Waveshare**: Display driver reference
- **PlatformIO**: Excellent embedded development platform
- **Espressif**: ESP-NOW protocol and ESP32 platform

---

## Contact

For questions, issues, or contributions:
- **Issues**: GitHub Issues
- **Discussions**: GitHub Discussions
- **Email**: [your-email]

---

**Version**: 1.0
**Last Updated**: 2025-11-08
**Status**: Production Ready
