# MicroEden Hardware Setup Guide

Complete hardware assembly and wiring instructions for all three controllers.

---

## Parts List

### Main Controller (ESP32-S3 Freenove)

| Component | Quantity | Notes |
|-----------|----------|-------|
| Freenove ESP32-S3 Wroom Dev Board | 1 | Main MCU |
| Adafruit SCD30 Sensor | 1 | CO2/Temp/Humidity |
| DS3231 RTC Module | 1 | Real-time clock with battery |
| I2C LCD Display (128x64) | 1 | Status display |
| 12V/24V PWM Fans | 2 | Cooling + Airflow |
| MOSFET Modules (or L298N) | 2 | For PWM fan control |
| CR2032 Battery | 1 | RTC backup |
| 5V Power Supply (≥2A) | 1 | Board power |
| Jumper Wires | ~20 | Connections |

### Relay Controller (WT32-ETH01)

| Component | Quantity | Notes |
|-----------|----------|-------|
| WT32-ETH01 Board | 1 | ESP32 + Ethernet |
| 16-Channel Relay Board | 1 | With 74HC595 shift registers |
| 5V Power Supply (≥1A) | 1 | Logic power |
| High Voltage Power | 1 | For relay loads (120V/240V AC) |
| Fuses | 16 | One per relay load |
| Wire (14-16 AWG) | As needed | For AC loads |
| Enclosure | 1 | Safety enclosure |
| Emergency Stop Button | 1 | Mandatory safety feature |

### Remote Controller (AZ-Delivery DevKit V4)

| Component | Quantity | Notes |
|-----------|----------|-------|
| AZ-Delivery ESP32 DevKit V4 | 1 | Main MCU |
| Waveshare 1.28" Round Touch LCD | 1 | Display + touch |
| 5V Power Supply (≥500mA) | 1 | Board power |
| Jumper Wires | ~10 | Connections |

---

## Main Controller Wiring

### Pin Assignments

```
ESP32-S3 Freenove Wroom
┌─────────────────────┐
│                     │
│ GPIO8  ──────────────┼─── SDA (I2C Bus)
│ GPIO9  ──────────────┼─── SCL (I2C Bus)
│                     │
│ GPIO10 ──────────────┼─── Fan 1 PWM (Cooling)
│ GPIO11 ──────────────┼─── Fan 2 PWM (Airflow)
│                     │
│ 3.3V   ──────────────┼─── I2C Devices VCC
│ GND    ──────────────┼─── Common Ground
│                     │
└─────────────────────┘
```

### I2C Bus Wiring

All I2C devices share the same bus:

```
ESP32-S3          SCD30          DS3231 RTC     LCD Display
  │                │                │               │
  ├─ SDA (GPIO8) ──┼─ SDA ──────────┼─ SDA ─────────┼─ SDA
  ├─ SCL (GPIO9) ──┼─ SCL ──────────┼─ SCL ─────────┼─ SCL
  ├─ 3.3V ─────────┼─ VCC ──────────┼─ VCC ─────────┼─ VCC
  └─ GND ──────────┼─ GND ──────────┼─ GND ─────────┼─ GND
```

**Important**:
- Use 4.7kΩ pull-up resistors on SDA and SCL lines (to 3.3V)
- Some modules have built-in pull-ups
- Keep I2C wires short (<30cm) for reliability
- SCD30 can use 3.3V or 5V (check your module)

### Fan Control Wiring

Each fan needs a MOSFET driver for PWM control:

```
ESP32-S3                MOSFET Module           Fan (12V/24V)
  │                          │                       │
  ├─ GPIO10 (PWM) ───────────┼─ Signal               │
  │                          │                       │
  └─ GND ────────────────────┼─ GND                  │
                             │                       │
Fan Power Supply (12V/24V) ──┼─ VCC ─────────────────┼─ + (Red)
                             │                       │
                             └─ OUT ─────────────────┼─ - (Black)
```

**MOSFET Modules**:
- Use IRF520/IRF540 MOSFET modules (cheap, readily available)
- Or L298N motor driver (can drive 2 fans)
- Ensure fan voltage matches power supply (12V or 24V)
- Fan current typically 0.1-0.5A

---

## Relay Controller Wiring

### WT32-ETH01 to Relay Board

```
WT32-ETH01          Relay Board (ESP_RELAYX16_VL.2)
┌─────────────┐     ┌──────────────────────────────┐
│             │     │                              │
│ GPIO12 ─────┼─────┼─ LATCH (RCLK/STCP)          │
│ GPIO13 ─────┼─────┼─ CLOCK (SCLK/SHCP)          │
│ GPIO14 ─────┼─────┼─ DATA (SER/DS)              │
│ GPIO5  ─────┼─────┼─ OE (Output Enable)         │
│             │     │                              │
│ GND    ─────┼─────┼─ GND                         │
│ 5V     ─────┼─────┼─ VCC (Logic Power)          │
│             │     │                              │
└─────────────┘     └──────────────────────────────┘
```

### Relay Board Power

**Two power sources required**:

1. **Logic Power (5V)**:
   - Powers shift registers and relay coils
   - Connect to WT32-ETH01 5V output or separate 5V supply
   - Current: ~500mA

2. **Load Power (120V/240V AC)**:
   - Powers the actual devices (lights, pumps, etc.)
   - **⚠️ HIGH VOLTAGE - Use qualified electrician**
   - Each relay has COM, NO, NC contacts

### Relay Load Wiring

**Single relay example (Light control)**:

```
Wall Power (120V AC)
     │
     ├─── Hot (Black) ───┐
     │                   │
     └─── Neutral (White)┼───────────────┐
         Ground (Green)  │               │
                        │               │
                 ┌──────┴──────┐        │
                 │  RELAY 0    │        │
                 │             │        │
                 │ [NC][COM][NO]       │
                 │      │   │  │        │
                 │      │   │  └────────┼─── Hot to Light
                 │      │   │           │
                 └──────┼───┼───────────┘
                        X   │
                     (unused)│
                             └────────────── Common (from wall)

Light Fixture ───────── Hot ──────────── From Relay NO
              └──────── Neutral ────────── Direct to wall
              └──────── Ground  ────────── Direct to wall
```

**Safety Requirements**:
- All loads MUST be fused individually
- Use correct wire gauge for load current
- Proper grounding on all equipment
- Use GFCI breaker for wet locations
- Emergency stop button wired in series with all hot lines

### Status LED (Optional)

The built-in LED on GPIO2 provides visual feedback:
- **Slow blink (1 Hz)**: Waiting for main controller
- **Solid ON**: Normal operation
- **Fast blink (4 Hz)**: Connection lost warning
- **OFF**: Safe mode or disabled

To disable LED: Set `STATUS_LED_PIN = -1` in code.

---

## Remote Controller Wiring

### Waveshare 1.28" Round Touch LCD Connection

The Waveshare display uses both SPI (for LCD) and I2C (for touch):

```
ESP32 DevKit V4          Waveshare 1.28" LCD
┌────────────────┐      ┌─────────────────────┐
│                │      │                     │
│ 3.3V ──────────┼──────┼─ VCC                │
│ GND  ──────────┼──────┼─ GND                │
│                │      │                     │
│ GPIO18 (SCK) ──┼──────┼─ SCK (SPI Clock)    │
│ GPIO23 (MOSI) ─┼──────┼─ MOSI (SPI Data)    │
│ GPIO5  (CS) ───┼──────┼─ CS (Chip Select)   │
│ GPIO16 (DC) ───┼──────┼─ DC (Data/Command)  │
│ GPIO17 (RST) ──┼──────┼─ RST (Reset)        │
│ GPIO4  (BL) ───┼──────┼─ BL (Backlight)     │
│                │      │                     │
│ GPIO21 (SDA) ──┼──────┼─ SDA (Touch I2C)    │
│ GPIO22 (SCL) ──┼──────┼─ SCL (Touch I2C)    │
│ GPIO0  (INT) ──┼──────┼─ INT (Touch IRQ)    │
│                │      │                     │
└────────────────┘      └─────────────────────┘
```

**Notes**:
- Pin assignments may vary - check your actual display module
- Some displays have different pinouts
- 4.7kΩ pull-ups on I2C lines (SDA/SCL) if not built-in

---

## Power Supply Recommendations

### Main Controller

**Option 1: USB Power** (Development)
- 5V/2A USB power adapter
- Simple, clean, good for testing
- Plug into ESP32-S3 USB port

**Option 2: Barrel Jack** (Production)
- 5V/3A regulated power supply
- More robust for 24/7 operation
- Wire to 5V and GND pins

### Relay Controller

**Logic + Loads**:
- 5V/1A for WT32-ETH01 + relay logic
- Separate high-voltage supply for loads
- **NEVER** power loads from logic supply

### Remote Controller

**USB or External**:
- 5V/500mA minimum
- Display draws ~100-200mA
- Standard USB power adequate

---

## Assembly Steps

### Step 1: Breadboard Prototype (Recommended)

1. **Start with Main Controller**:
   - Wire I2C bus on breadboard
   - Connect SCD30 sensor
   - Connect RTC module
   - Test I2C communication (i2c_scanner sketch)
   - Add LCD display
   - Verify all I2C devices detected

2. **Add Fan Control**:
   - Connect one MOSFET module
   - Test PWM with simple sketch
   - Add second fan circuit
   - Verify independent speed control

3. **Test ESP-NOW**:
   - Flash main controller with MicroEden firmware
   - Check serial monitor for initialization
   - Verify all I2C devices working

### Step 2: Remote Controller

1. **Connect Display**:
   - Wire SPI connections carefully
   - Wire I2C for touch
   - Test with Waveshare example code
   - Flash MicroEden firmware

2. **Test Touch**:
   - Verify gestures detected
   - Check serial for touch coordinates
   - Calibrate if needed

### Step 3: Relay Controller (⚠️ Caution)

**Low Voltage First**:
1. Wire WT32-ETH01 to relay board (5V side only)
2. Flash MicroEden firmware
3. Test relay clicking (should hear relays)
4. Use `relay->testSequential()` function
5. Verify all 16 relays functional

**High Voltage** (Qualified electrician only):
1. Power OFF and LOCK OUT main breaker
2. Wire emergency stop button
3. Wire individual fuses for each load
4. Wire COM contacts to power source
5. Wire NO contacts to loads
6. Double-check all connections
7. Verify proper grounding
8. Close enclosure
9. Test with multimeter (power still OFF)
10. Power ON one circuit at a time
11. Test each relay activation
12. Test emergency stop

### Step 4: System Integration

1. Power on all three controllers
2. Check serial monitors for initialization
3. Verify ESP-NOW peer discovery
4. Test heartbeat messages (main → remote)
5. Test relay commands (remote → main → relay)
6. Monitor for errors
7. Test safe mode (disconnect main controller)
8. Verify schedule persistence (power cycle)

---

## Troubleshooting Hardware

### I2C Devices Not Detected

**Symptoms**: I2C scanner shows no devices

**Checks**:
- Verify SDA/SCL connections not swapped
- Check pull-up resistors present (4.7kΩ)
- Verify 3.3V power to all devices
- Check common ground connection
- Try one device at a time
- Check I2C addresses (SCD30=0x61, DS3231=0x68, LCD varies)

**Solution**:
```cpp
// Run I2C scanner sketch
#include <Wire.h>
Wire.begin(SDA_PIN, SCL_PIN);
// Scan for devices at all addresses
```

### Fans Not Responding to PWM

**Symptoms**: Fans don't spin or stuck at full speed

**Checks**:
- Verify MOSFET module connections
- Check fan power supply voltage (12V/24V)
- Test MOSFET with simple HIGH/LOW (not PWM)
- Verify PWM frequency (default 5kHz usually works)
- Check fan is PWM-capable (some are ON/OFF only)

**Solution**:
- Try different PWM frequency (1-20kHz)
- Ensure MOSFET gate voltage adequate
- Test with LED instead of fan

### Relays Not Switching

**Symptoms**: No relay click, or wrong relay activates

**Checks**:
- Verify shift register wiring (LATCH, CLOCK, DATA)
- Check OE pin pulled LOW (output enable)
- Test with relay board test sketch
- Verify 5V power to relay board
- Check relay board ground connected

**Solution**:
```cpp
// Simple test - should turn on relay 0
digitalWrite(LATCH_PIN, LOW);
shiftOut(DATA_PIN, CLOCK_PIN, MSBFIRST, 0x01);
digitalWrite(LATCH_PIN, HIGH);
```

### Touch Not Responding

**Symptoms**: No touch events, or erratic behavior

**Checks**:
- Verify I2C connection to touch controller
- Check INT (interrupt) pin connection
- Test with polling mode (not interrupt)
- Verify touch controller powered
- Check for ground loops

**Solution**:
- Enable serial debug in touch library
- Check chip ID (should be 0xB5 for CST816S)
- Try different I2C speed (100kHz vs 400kHz)

---

## Safety Checklist

Before connecting to mains power:

- [ ] All connections double-checked
- [ ] All loads properly fused
- [ ] Emergency stop wired and tested
- [ ] Proper wire gauge for load current
- [ ] All equipment properly grounded
- [ ] No exposed high voltage connections
- [ ] Enclosure properly closed
- [ ] GFCI breaker if wet location
- [ ] Fire extinguisher nearby
- [ ] Another person present during first power-on

---

## Maintenance

**Weekly**:
- Visual inspection of all connections
- Check for overheating (especially relays/MOSFETs)
- Verify fans spinning

**Monthly**:
- Clean dust from enclosures
- Check RTC battery voltage
- Tighten any loose connections
- Verify fuses intact

**Quarterly**:
- Replace RTC battery
- Check relay contacts for wear
- Inspect wiring for damage
- Test emergency stop

---

**Version**: 1.0
**Last Updated**: 2025-11-08
**Author**: MicroEden Development Team

---

**⚠️ DISCLAIMER**: Working with high voltage AC power is dangerous. This guide is for educational purposes. Always hire a qualified electrician for mains power connections. The authors assume no liability for injury or damage.
