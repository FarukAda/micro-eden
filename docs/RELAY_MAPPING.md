# Relay Controller Mapping

## Hardware Overview

**Board**: ESP_RELAYX16_VL.2 (16-channel relay board)
**Driver**: 2× 74HC595 shift registers (8-bit serial-to-parallel)
**MCU**: WT32-ETH01 (ESP32 + Ethernet)

## GPIO Pins

| Pin | Function | Description |
|-----|----------|-------------|
| GPIO12 | LATCH (RCLK/STCP) | Latches shift register output |
| GPIO13 | CLOCK (SCLK/SHCP) | Shift clock |
| GPIO14 | DATA (SER/DS) | Serial data input |
| GPIO5 | OE | Output enable (active low) |

## Relay Mapping

### Lighting System (Relays 0-3)

| Relay | Name | Domain | Description |
|-------|------|--------|-------------|
| 0 | LIGHT_MAIN | MEDomain::Light | Main grow lights (LED/HPS) |
| 1 | LIGHT_SUPPLEMENTAL | MEDomain::Light | Supplemental/UV lights |
| 2 | LIGHT_RESERVED_1 | - | Reserved for future lighting |
| 3 | LIGHT_RESERVED_2 | - | Reserved for future lighting |

**Control**:
- Turned ON/OFF based on schedule light hours
- Manual override via remote controller
- Safe state: OFF

**Typical Loads**:
- LED grow lights: 50-300W
- HPS/MH lights: 250-1000W
- Ensure relay rating exceeds load current

---

### Water System (Relays 4-7)

| Relay | Name | Domain | Description |
|-------|------|--------|-------------|
| 4 | WATER_PUMP | MEDomain::Water | Main water circulation pump |
| 5 | WATER_AIR_PUMP | MEDomain::WaterAir | Water aeration/oxygenation pump |
| 6 | WATER_DRAIN_VALVE | MEDomain::Water | Drain solenoid valve |
| 7 | WATER_FILL_VALVE | MEDomain::Water | Fill solenoid valve |

**Control**:
- Water pump: Typically ON during grow cycle
- Air pump: Continuous or timed intervals
- Valves: Activated for drainage/refill cycles
- Safe state: OFF

**Notes**:
- Water pump should have dry-run protection
- Ensure valves are normally-closed (NC) for safety
- Consider interlocks (can't drain and fill simultaneously)

---

### Nutrient System (Relays 8-10)

| Relay | Name | Domain | Description |
|-------|------|--------|-------------|
| 8 | NUTRIENT_PUMP_A | MEDomain::Nutrient | Nutrient solution A dosing pump |
| 9 | NUTRIENT_PUMP_B | MEDomain::Nutrient | Nutrient solution B dosing pump |
| 10 | NUTRIENT_PH_DOWN | MEDomain::Nutrient | pH Down dosing pump |

**Control**:
- Pulsed operation for precise dosing
- Payload byte 0: pump selection (0=A, 1=B, 2=pH)
- Duration controlled by main controller
- Safe state: OFF

**Dosing Protocol Example**:
```cpp
// Turn on pump A for 5 seconds
MEMessage msg;
msg.domain = MEDomain::Nutrient;
msg.type = MEActionType::TurnOn;
msg.size = 1;
msg.payload[0] = 0;  // Pump A
// Send message, wait 5 seconds, send TurnOff
```

**Safety**:
- Never run dosing pumps continuously (can overdose)
- Implement timeout protection in main controller
- Verify pH/EC sensors before auto-dosing

---

### Climate Control (Relays 11-13)

| Relay | Name | Domain | Description |
|-------|------|--------|-------------|
| 11 | HUMIDIFIER | MEDomain::AirFlow | Ultrasonic/evaporative humidifier |
| 12 | DEHUMIDIFIER | MEDomain::AirFlow | Dehumidifier unit |
| 13 | HEATER | MEDomain::Cooling | Space heater (if needed) |

**Control**:
- Humidifier: ON when humidity < target
- Dehumidifier: ON when humidity > target
- Heater: ON when temperature < target
- Safe state: OFF

**Notes**:
- Main controller PWM fans handle primary climate control
- These relays for auxiliary equipment
- Never run humidifier + dehumidifier simultaneously

---

### Reserved (Relays 14-15)

| Relay | Name | Domain | Description |
|-------|------|--------|-------------|
| 14 | RESERVED_1 | - | Future expansion |
| 15 | RESERVED_2 | - | Future expansion |

**Potential Uses**:
- Additional grow chambers
- Backup/redundant systems
- CO2 injection solenoid
- Exhaust fan override
- Security systems (alarms, locks)

---

## Message Handlers

### Light Control

**Domain**: `MEDomain::Light`

**Types**:
- `TurnOn`: Activates both LIGHT_MAIN and LIGHT_SUPPLEMENTAL
- `TurnOff`: Deactivates both
- `Toggle`: Switches between automatic schedule mode

**Implementation**: `handleLightMessage()` in `relay-controller/src/main.cpp`

---

### Water Control

**Domain**: `MEDomain::Water`

**Types**:
- `TurnOn`: Activates WATER_PUMP
- `TurnOff`: Deactivates WATER_PUMP
- `Toggle`: Switches state

**Implementation**: `handleWaterMessage()`

**Future**: Could extend with valve control (drain/fill sequences)

---

### Water Air Control

**Domain**: `MEDomain::WaterAir`

**Types**:
- `TurnOn`: Activates WATER_AIR_PUMP
- `TurnOff`: Deactivates WATER_AIR_PUMP
- `Toggle`: Switches state

**Implementation**: `handleWaterAirMessage()`

---

### Nutrient Control

**Domain**: `MEDomain::Nutrient`

**Types**:
- `TurnOn`: Activates selected pump (payload[0] = pump ID)
- `TurnOff`: Deactivates selected pump

**Payload**:
```
[0] = Pump ID (0=A, 1=B, 2=pH Down)
```

**Implementation**: `handleNutrientMessage()`

**Safety**: Always send TurnOff after dosing period

---

### Schedule Control

**Domain**: `MEDomain::Schedule`

**Types**:
- `Start`: System active, enable relays based on schedule
- `Stop`: Enter safe state, turn OFF all critical relays
- `Pause`: Keep current states
- `Resume`: Continue normal operation

**Implementation**: `handleScheduleMessage()`

**Stop Behavior**:
```cpp
// Relays turned OFF on schedule stop:
- LIGHT_MAIN
- LIGHT_SUPPLEMENTAL
- WATER_PUMP
- NUTRIENT_PUMP_A
- NUTRIENT_PUMP_B
- NUTRIENT_PH_DOWN
```

---

## Wiring Recommendations

### Relay Board Connections

```
Controller (WT32-ETH01)          Relay Board (ESP_RELAYX16_VL.2)
┌─────────────────────┐          ┌──────────────────────────┐
│ GPIO12 ─────────────┼─────────>│ LATCH (RCLK)             │
│ GPIO13 ─────────────┼─────────>│ CLOCK (SCLK)             │
│ GPIO14 ─────────────┼─────────>│ DATA (SER)               │
│ GPIO5  ─────────────┼─────────>│ OE (Output Enable)       │
│ GND    ─────────────┼─────────>│ GND                      │
│ 5V     ─────────────┼─────────>│ VCC                      │
└─────────────────────┘          └──────────────────────────┘
```

### Load Connections

**For each relay**:
```
Relay Board                     Load Device
[NO] [COM] [NC]
 │    │     │
 │    │     └─── Normally Closed (not used)
 │    │
 │    └───────── Common (from power source)
 │
 └────────────── Normally Open (to device)
```

**Safety**: Use NC (Normally Closed) contacts for critical safety devices (emergency stop, etc.)

---

## Safety Considerations

### Electrical Safety

1. **Isolation**: Relay board provides optical isolation between logic and high voltage
2. **Fusing**: Each high-power load should have its own fuse
3. **Grounding**: Ensure all equipment properly grounded
4. **Rating**: Verify relay current rating exceeds load current (with safety margin)

### Failsafe Operation

1. **Safe State**: All relays default to OFF on startup
2. **Watchdog**: 30-second heartbeat timeout triggers safe mode
3. **Connection Loss**: Relays maintain state for 10s, then safe mode at 30s
4. **Manual Override**: Physical E-stop should cut power to all relays

### Recommended Wiring

For grow room applications:

```
Main Power ──> GFCI Breaker ──> Relay Board ──> Individual Loads
    │
    └──> Emergency Stop (NC contact, series with all loads)
```

---

## Troubleshooting

### Relay doesn't switch

1. Check serial monitor for relay command reception
2. Verify shift register wiring (LATCH, CLOCK, DATA, OE)
3. Test relay board with `testSequential()` method
4. Check relay board power supply (5V for logic, load voltage for relay coil)
5. Inspect for blown fuses on relay board

### Relay switches but load doesn't activate

1. Verify load power supply connected
2. Check load is connected to NO (normally open) contact
3. Test with multimeter: should have continuity COM↔NO when relay ON
4. Inspect for blown load fuse
5. Verify load itself is functional

### Multiple relays switch unexpectedly

1. Likely shift register wiring issue (crossed LATCH/CLOCK/DATA)
2. Check `updateShiftRegisters()` bit mapping logic
3. Verify relay board is 74HC595 (not other shift register)
4. Check for electrical noise on control lines (add pull-down resistors)

### Relay chatters (rapid on/off)

1. Indicates unstable control signal
2. Check main controller heartbeat timing
3. Verify ESP-NOW communication quality
4. May indicate failing relay (mechanical issue)

---

## Customization Guide

To change relay assignments:

1. Edit `RelayMap` namespace in `relay-controller/src/main.cpp`:
   ```cpp
   namespace RelayMap {
       enum : uint8_t {
           MY_NEW_DEVICE = 5,  // Assign to relay 5
           // ...
       };
   }
   ```

2. Add message handler:
   ```cpp
   void handleMyNewDeviceMessage(const MEMessage *msg) {
       switch (msg->type) {
           case MEActionType::TurnOn:
               relay->setRelay(RelayMap::MY_NEW_DEVICE, true);
               break;
           // ...
       }
   }
   ```

3. Register in `onMessageReceived()`:
   ```cpp
   case MEDomain::MyNewDomain:
       handleMyNewDeviceMessage(msg);
       break;
   ```

4. Update main controller to send commands
5. Update this documentation

---

## Appendix: Relay Board Specifications

**Model**: ESP_RELAYX16_VL.2
**Channels**: 16
**Control**: 74HC595 shift register (cascaded ×2)
**Relay Type**: SPDT (Single Pole Double Throw)
**Contact Rating**: 10A @ 250VAC, 10A @ 30VDC (typical)
**Coil Voltage**: 5V DC
**Logic Voltage**: 3.3V / 5V compatible
**Isolation**: Optical isolation (PC817)
**Dimensions**: ~160mm × 100mm (typical)

---

**Version**: 1.0
**Last Updated**: 2025-11-08
