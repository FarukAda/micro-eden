# MicroEden System Architecture

## Overview

MicroEden is a distributed embedded hydroponics automation system built on ESP32 microcontrollers communicating via ESP-NOW wireless protocol. The system controls environmental conditions, lighting schedules, and nutrient delivery for optimal plant growth.

## System Components

### 1. Main Controller (ESP32-S3 Freenove)

**Role**: System orchestrator and environmental monitoring

**Hardware**:
- MCU: ESP32-S3 (dual-core, WiFi)
- Sensors: SCD30 (CO2, temperature, humidity)
- Display: I2C LCD display
- RTC: DS3231 real-time clock
- Fans: 2x PWM-controlled fan groups (cooling + airflow)

**Responsibilities**:
- Monitor environmental conditions (CO2, temp, humidity)
- Execute growth schedules (5 stages: Germination → Flowering)
- Control fan speeds based on climate targets
- Send relay commands to relay-controller
- Send metrics/heartbeat to remote-controller
- Persist schedule state to flash memory

**Communication**:
- Sends to: relay-controller, remote-controller
- Receives from: remote-controller

**File**: `main-controller/src/main.cpp`

---

### 2. Relay Controller (WT32-ETH01)

**Role**: High-power switching control

**Hardware**:
- MCU: ESP32 with Ethernet (WT32-ETH01)
- Relays: 16-channel relay board (2x 74HC595 shift registers)
- GPIO: 12=LATCH, 13=CLOCK, 14=DATA, 5=OE

**Responsibilities**:
- Control 16 relays for lights, pumps, valves, etc.
- Listen for commands from main-controller
- Maintain safe state on connection loss
- Monitor heartbeat for fault detection

**Relay Mapping**:
```
 0-3:   Lighting (main, supplemental, reserved×2)
 4-7:   Water system (pump, air pump, drain, fill)
 8-10:  Nutrients (pump A, pump B, pH down)
11-13:  Climate (humidifier, dehumidifier, heater)
14-15:  Reserved for expansion
```

**Communication**:
- Receives from: main-controller
- No send (listen-only for safety)

**File**: `relay-controller/src/main.cpp`

---

### 3. Remote Controller (AZ-Delivery DevKit V4)

**Role**: User interface and system monitoring

**Hardware**:
- MCU: ESP32 DevKit V4
- Display: Waveshare 1.28" round touch LCD (240x240)
- Input: Capacitive touch with gesture support

**Responsibilities**:
- Display system metrics (schedule, climate, relay states)
- Provide touch UI for manual control
- Send user commands to main-controller
- Receive heartbeat/metrics from main-controller
- Detect connection loss

**Communication**:
- Sends to: main-controller
- Receives from: main-controller

**File**: `remote-controller/src/main.cpp`

---

## Communication Protocol

### Transport: ESP-NOW

All inter-controller communication uses ESP-NOW (Espressif's connectionless WiFi protocol):
- **Range**: ~200m line-of-sight
- **Latency**: <10ms typical
- **Throughput**: 250 bytes/packet max
- **Reliability**: Includes ACK mechanism

### Device Registry

Each controller has a fixed MAC address registered in `MicroEdenLib.h`:

```cpp
enum class Device : uint8_t {
    MainController   = 0,  // E4:B0:63:89:27:28
    RelayController  = 1,  // 44:19:DD:F0:3E:F0
    InputController  = 2,  // C8:C9:A3:C8:3A:98 (remote)
};
```

### Message Structure

```
struct MEMessage {
    uint8_t version;                       // Protocol version (1)
    uint8_t sender;                        // Device ID
    uint8_t domain;                        // Message domain
    uint8_t type;                          // Message type
    uint8_t size;                          // Payload length (0-251)
    uint8_t payload[251];                  // Message data
};  // Total: 256 bytes
```

**Wire format** (optimized):
- Only sends header (5 bytes) + actual payload
- Total wire size = 5 + size (max 256, typically much less)

### Message Domains

```cpp
namespace MEDomain {
    System      = 0,   // Heartbeat, status, acks
    Schedule    = 1,   // Start/stop/pause schedule
    Light       = 2,   // Lighting control
    Cooling     = 3,   // Cooling fan control
    AirFlow     = 4,   // Airflow fan control
    Display     = 5,   // Display updates
    Water       = 6,   // Water pump control
    WaterAir    = 7,   // Water aeration
    Nutrient    = 8,   // Nutrient dosing
    SensorPH    = 9,   // pH sensor (future)
    SensorEC    = 10,  // EC sensor (future)
    SensorWT    = 11,  // Water temp (future)
    SensorWL    = 12,  // Water level (future)
    SensorGWL   = 13,  // Grey water level (future)
}
```

### Message Types

**System**:
- `Heartbeat`: Periodic metrics from main → remote (1 Hz)
- `StatusRequest`: Request device status
- `StatusResponse`: Device status reply

**Schedule**:
- `Start`: Start growth schedule
- `Stop`: Stop schedule, safe state
- `Pause`: Pause schedule
- `Resume`: Resume schedule
- `Update`: Modify schedule parameters
- `UpdateProgress`: Force progress update

**Action**:
- `TurnOn`: Enable device/relay
- `TurnOff`: Disable device/relay
- `SetValue`: Set numeric value (e.g., fan speed)
- `Toggle`: Toggle automatic mode

---

## Data Flow

### Normal Operation

```
┌─────────────────┐      Commands       ┌─────────────────┐
│                 │ ───────────────────> │                 │
│  Remote         │                      │  Main           │
│  Controller     │      Heartbeat       │  Controller     │
│                 │ <─────────────────── │                 │
│  (User Input)   │      (1 Hz)          │  (Orchestrator) │
└─────────────────┘                      └─────────────────┘
                                                 │
                                                 │ Relay
                                                 │ Commands
                                                 ▼
                                         ┌─────────────────┐
                                         │                 │
                                         │  Relay          │
                                         │  Controller     │
                                         │                 │
                                         │  (Actuators)    │
                                         └─────────────────┘
```

### Heartbeat Payload (Main → Remote)

Sent every 1 second via `MEDomain::System / MESystemType::Heartbeat`:

```cpp
payload[0]     = scheduleRunning      (bool)
payload[1]     = stage                (0-4)
payload[2]     = stageProgress        (days)
payload[3]     = stageDuration        (days)
payload[4]     = totalProgress        (days)
payload[5]     = totalDuration        (days)
payload[6-7]   = temperature × 10     (uint16_t, little-endian)
payload[8-9]   = humidity × 10        (uint16_t)
payload[10-11] = CO2 ppm              (uint16_t)
payload[12]    = lightState           (bool)
payload[13]    = coolingSpeed         (0-100%)
payload[14]    = airflowSpeed         (0-100%)
payload[15]    = lightOverwrite       (0=clear, 1=on, 2=off)
payload[16]    = coolingOverwrite
payload[17]    = airflowOverwrite
payload[18]    = coolingLevelOverwrite (0-100%)
payload[19]    = airflowLevelOverwrite (0-100%)
```

### Connection Monitoring

**Main Controller**:
- No explicit monitoring (always sends heartbeat)

**Remote Controller**:
- Monitors heartbeat reception
- Timeout: 10 seconds
- Action: Display warning, maintain UI

**Relay Controller**:
- Monitors heartbeat reception
- Timeout: 10 seconds → warning
- Timeout: 30 seconds → safe mode (all relays OFF)

---

## Growth Schedule System

### Stages

```cpp
enum class Stage {
    Germination   = 0,  // 0-5 days
    Seedling      = 1,  // 14-28 days
    Vegetative    = 2,  // 36-64 days
    PreFlowering  = 3,  // 6-14 days
    Flowering     = 4,  // 42-92 days
}
```

### Stage Conditions

Each stage defines:
- Light hours (on period)
- Dark hours (off period)
- Min/max temperature (°C)
- Min/max humidity (%)
- Duration options (min/typical/max days)

### Schedule Execution

1. **Start**: User selects stage and duration via remote
2. **Progress**: Main controller advances daily (RTC-based)
3. **Climate**: Fans adjust to maintain temp/humidity targets
4. **Lighting**: Relays follow light/dark schedule
5. **Persistence**: State saved to flash every 5 minutes
6. **Recovery**: Restored on power-up

---

## Safety Features

### Relay Controller Safe Mode

**Triggers**:
- ESP-NOW initialization failure
- 30+ second heartbeat loss from main controller

**Actions**:
- Turn OFF all relays
- Halt system (infinite loop)
- Require manual restart

**Rationale**: Prevent uncontrolled operation (lights stuck on, pumps running, etc.)

### Watchdog Timer (Main Controller)

- 30-second timeout
- Monitors main loop execution
- Auto-reset on hang

### Schedule Persistence

- Saves to flash memory every 5 minutes
- Restores on power failure
- Prevents losing multi-month growth progress

---

## File Structure

```
/micro-eden
  /shared
    /MicroEdenCommon          # Shared protocol library (single source of truth)
      MicroEdenLib.h          # Protocol definitions
      MicroEdenComm.h/cpp     # ESP-NOW wrapper
      MicroEdenStages.h       # Growth stage data
      README.md               # Library docs

  /main-controller            # ESP32-S3 orchestrator
    /src/main.cpp             # Main logic
    /lib                      # Controller-specific libraries
      ClimateController       # SCD30 sensor interface
      DisplayController       # I2C LCD
      RtcController           # DS3231 RTC
      FanController           # PWM fan control
      ScheduleController      # Schedule state machine
      I2cController           # I2C bus wrapper
    platformio.ini            # Build config (references ../shared)

  /relay-controller           # WT32-ETH01 relay control
    /src/main.cpp             # Relay logic + ESP-NOW listener
    /lib
      RelayController         # 74HC595 shift register driver
    platformio.ini

  /remote-controller          # ESP32 DevKit touch UI
    /src/main.cpp             # UI logic + ESP-NOW
    /lib
      MenuController          # Touch UI state machine
      WaveshareDrivers        # Display + touch drivers
    platformio.ini

  /docs
    ARCHITECTURE.md           # This file
    PROTOCOL.md               # Detailed protocol spec
    RELAY_MAPPING.md          # Relay assignments
```

---

## Development Guidelines

### Editing Shared Library

⚠️ **CRITICAL**: Only edit `/shared/MicroEdenCommon/`

All controllers reference this via `lib_extra_dirs = ../shared` in `platformio.ini`. Changes automatically propagate to all builds.

### Adding New Message Types

1. Add to appropriate enum in `MicroEdenLib.h`
2. Implement handler in main-controller
3. Implement handler in relay-controller (if applicable)
4. Update remote-controller UI (if applicable)
5. Update `docs/PROTOCOL.md`

### Testing

1. **Unit tests**: Native environment (no hardware)
2. **Hardware tests**: Flash all three controllers
3. **Integration tests**: Test message flow between controllers
4. **Safety tests**: Verify safe mode triggers correctly

---

## Future Enhancements

### Short Term
- [ ] Add sensor domains (pH, EC, water level)
- [ ] Implement nutrient dosing automation
- [ ] Web interface via WT32-ETH01 Ethernet

### Medium Term
- [ ] Data logging to SD card / cloud
- [ ] Multi-zone support (multiple grow chambers)
- [ ] Advanced scheduling (VPD-based climate control)

### Long Term
- [ ] Machine learning for optimal growth parameters
- [ ] Mobile app integration
- [ ] Camera-based plant health monitoring

---

## Troubleshooting

### Controllers won't communicate

1. Check MAC addresses in `MicroEdenLib.h` match actual hardware
2. Verify all controllers on same WiFi channel (ESP-NOW uses WiFi radio)
3. Check serial monitor for ESP-NOW initialization errors
4. Ensure all controllers running same protocol version

### Relay controller enters safe mode

1. Check main-controller is running and sending heartbeat
2. Verify ESP-NOW peer registration succeeded
3. Monitor serial for heartbeat timeout messages
4. Check WiFi interference / range issues

### Schedule not persisting

1. Verify Preferences library initializing correctly
2. Check flash memory space available
3. Monitor serial for save/restore messages
4. Test RTC battery (schedule needs accurate time)

---

**Version**: 1.0
**Last Updated**: 2025-11-08
**Author**: MicroEden Development Team
