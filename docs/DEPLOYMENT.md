# MicroEden Deployment Checklist

Complete guide for deploying MicroEden system from scratch to production.

---

## Pre-Deployment Checklist

### ☑️ Hardware Verification

**Main Controller (ESP32-S3 Freenove)**:
- [ ] ESP32-S3 board functional
- [ ] SCD30 sensor connected (I2C: SDA=GPIO8, SCL=GPIO9)
- [ ] DS3231 RTC connected (I2C)
- [ ] I2C LCD display connected
- [ ] Fan 1 connected to GPIO10 (PWM)
- [ ] Fan 2 connected to GPIO11 (PWM)
- [ ] 5V power supply adequate (min 2A recommended)

**Relay Controller (WT32-ETH01)**:
- [ ] WT32-ETH01 board functional
- [ ] 16-channel relay board connected:
  - LATCH → GPIO12
  - CLOCK → GPIO13
  - DATA → GPIO14
  - OE → GPIO5
  - GND → GND
  - VCC → 5V
- [ ] Relay board has separate power supply for loads
- [ ] All loads properly fused
- [ ] Loads properly grounded

**Remote Controller (AZ-Delivery DevKit V4)**:
- [ ] ESP32 DevKit V4 board functional
- [ ] Waveshare 1.28" Round Touch LCD connected
- [ ] Touch controller responding
- [ ] 5V power supply adequate

---

## Configuration Steps

### Step 1: Get MAC Addresses

Flash a simple sketch to each controller to read MAC addresses:

```cpp
#include <WiFi.h>

void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);
  Serial.print("MAC Address: ");
  Serial.println(WiFi.macAddress());
}

void loop() {}
```

Record the MAC addresses:
- **Main Controller**: `__:__:__:__:__:__`
- **Relay Controller**: `__:__:__:__:__:__`
- **Remote Controller**: `__:__:__:__:__:__`

### Step 2: Update Configuration Files

**File**: `shared/MicroEdenCommon/MicroEdenLib.h`

Update with your actual MAC addresses:

```cpp
static constexpr Mac deviceMacs[] = {
    /* MainController */ {{0x__, 0x__, 0x__, 0x__, 0x__, 0x__}},
    /* RelayController */ {{0x__, 0x__, 0x__, 0x__, 0x__, 0x__}},
    /* InputController */ {{0x__, 0x__, 0x__, 0x__, 0x__, 0x__}}
};
```

### Step 3: Verify Pin Mappings

**Main Controller** (`main-controller/src/main.cpp`):

```cpp
// Line 34-38
const int SDA_PIN = 8;   // Verify these match your wiring
const int SCL_PIN = 9;
const int FAN_PINS[] = {10, 11};
```

**Relay Controller** (`relay-controller/lib/RelayController/RelayController.h`):

```cpp
// Line 8-11
static const int LATCH_PIN = 12;
static const int CLOCK_PIN = 13;
static const int DATA_PIN = 14;
static const int OE_PIN = 5;
```

### Step 4: Customize Relay Mapping (Optional)

**File**: `relay-controller/src/main.cpp`

Edit `RelayMap` namespace (lines 8-39) to match your specific loads.

### Step 5: Adjust Growth Stage Parameters (Optional)

**File**: `shared/MicroEdenCommon/MicroEdenStages.h`

Customize stage conditions (lines 31-37) for your crop type.

---

## Build & Flash Process

### Method 1: PlatformIO CLI

```bash
# Main Controller
cd main-controller
pio run -t upload -e freenove_esp32_s3_wroom
pio device monitor -b 115200

# Relay Controller
cd ../relay-controller
pio run -t upload -e wt32-eth01
pio device monitor -b 115200

# Remote Controller
cd ../remote-controller
pio run -t upload -e az-delivery-devkit-v4
pio device monitor -b 115200
```

### Method 2: PlatformIO IDE

1. Open each controller folder in VS Code
2. Select appropriate environment (bottom status bar)
3. Click "Upload" (→ arrow icon)
4. Open Serial Monitor

### Method 3: Deployment Script

Use the provided deployment script:

```bash
./tools/deploy.sh all
# or individually:
./tools/deploy.sh main
./tools/deploy.sh relay
./tools/deploy.sh remote
```

---

## Verification Tests

### Test 1: Controller Initialization

**Expected Serial Output**:

**Main Controller**:
```
=== MicroEden Control Center Starting ===
Configuring watchdog timer...
----------------------------- Communication Controller -----------------------------
Local MAC Address: XX:XX:XX:XX:XX:XX
----------------------------- Communication Controller -----------------------------
Service I2C: UP
Service LCD: UP
Service RTC: UP
Service FAN: UP
Service CLI: UP
=== System Initialization Complete ===
```

**Relay Controller**:
```
=== MicroEden Relay Controller Starting ===
Hardware: WT32-ETH01 | Relays: 16
Initializing relay controller...
All relays set to safe state (OFF)
Initializing ESP-NOW communication...
=== Relay Controller Initialization Complete ===
Waiting for commands from MainController...
```

**Remote Controller**:
```
=== MicroEden Remote Controller Starting ===
----------------------------- Communication Controller -----------------------------
Local MAC Address: XX:XX:XX:XX:XX:XX
----------------------------- Communication Controller -----------------------------
Touch chip ID: 0xB5 (should be 0xB5)
=== System Initialization Complete ===
```

**Status**:
- [ ] Main controller initialized
- [ ] Relay controller initialized
- [ ] Remote controller initialized

### Test 2: ESP-NOW Communication

**Monitor main controller serial**:
```
Last Packet Send Status: Delivery Success
```

**Monitor relay controller serial**:
```
Received message from: XX:XX:XX:XX:XX:XX
Message Domain: 0
Message Type: 0
```

**Monitor remote controller serial**:
```
Received message from: XX:XX:XX:XX:XX:XX
Message Domain: 0
Message Type: 0
Payload Size: 20
```

**Status**:
- [ ] Main → Relay communication working
- [ ] Main → Remote communication working (heartbeat every 1 second)

### Test 3: Relay Control

Via serial monitor or remote controller:

1. Toggle lights ON
2. Verify relay 0 and 1 click
3. Toggle lights OFF
4. Verify relay 0 and 1 click

**Status**:
- [ ] Light relays responding
- [ ] Relay clicks audible
- [ ] Loads activate correctly

### Test 4: Heartbeat Monitoring

**Relay Controller**:
1. Power off main controller
2. Wait 10 seconds
3. Check relay controller serial:
   ```
   WARNING: Connection to MainController lost!
   Last heartbeat was 10 seconds ago
   ```
4. Wait 30 seconds total
5. Verify safe mode triggered:
   ```
   CRITICAL: Extended connection loss - entering safe mode
   === ENTERING SAFE MODE ===
   Turning OFF all relays for safety
   ```

**Status**:
- [ ] 10-second warning triggered
- [ ] 30-second safe mode triggered
- [ ] All relays turned OFF

### Test 5: Schedule Persistence

**Main Controller**:
1. Start a schedule via remote controller
2. Wait 1 minute for auto-save
3. Power cycle main controller
4. Check serial for:
   ```
   Restoring schedule state from flash...
   Schedule restored - Stage: X, Progress: Y/Z days
   ```

**Status**:
- [ ] Schedule state saved
- [ ] Schedule state restored after reboot

---

## Physical Installation

### Wiring Safety

⚠️ **WARNING: High voltage AC wiring - use qualified electrician**

1. **Power isolation**:
   - [ ] Main power disconnected
   - [ ] Lockout/tagout procedures followed
   - [ ] Voltage verified with multimeter

2. **Relay load connections**:
   - [ ] All loads fused individually
   - [ ] Wire gauge appropriate for load current
   - [ ] Connections tight and secure
   - [ ] Proper grounding on all equipment

3. **Low voltage wiring**:
   - [ ] Controller 5V supplies stable
   - [ ] I2C pull-ups present (if needed)
   - [ ] PWM fan connections correct polarity
   - [ ] No shorts between signal wires

### Enclosure Checklist

- [ ] Controllers mounted securely
- [ ] Adequate ventilation for heat dissipation
- [ ] Relay board accessible for maintenance
- [ ] Emergency stop button wired and tested
- [ ] Enclosure properly grounded
- [ ] Cable strain relief on all connections

---

## Final System Test

### Startup Sequence

1. **Power on relay controller** (first, for safety)
   - Verify all relays OFF
   - Check serial monitor for initialization

2. **Power on main controller**
   - Verify sensor readings
   - Check ESP-NOW peer discovery
   - Verify heartbeat to relay controller

3. **Power on remote controller**
   - Verify display shows metrics
   - Check heartbeat reception

### Functional Test Sequence

| Test | Action | Expected Result | Status |
|------|--------|-----------------|--------|
| 1 | View metrics on remote | Display shows temp, humidity, CO2 | [ ] |
| 2 | Toggle lights via remote | Relays 0-1 activate, lights turn on | [ ] |
| 3 | Toggle lights off | Relays 0-1 deactivate, lights turn off | [ ] |
| 4 | Start schedule | Main controller begins schedule, relays follow | [ ] |
| 5 | Monitor climate | Fans adjust based on temp/humidity | [ ] |
| 6 | Pause schedule | System pauses, relays maintain state | [ ] |
| 7 | Resume schedule | System continues | [ ] |
| 8 | Stop schedule | All critical relays turn OFF | [ ] |
| 9 | Power cycle main | Schedule state restores | [ ] |
| 10 | Disconnect main for 30s | Relay controller enters safe mode | [ ] |

---

## Troubleshooting

### Controllers won't communicate

**Symptoms**: No heartbeat messages, relay controller shows connection lost

**Checks**:
1. Verify all three controllers on same WiFi channel
2. Check MAC addresses in code match actual hardware
3. Verify ESP-NOW initialization succeeded (check serial)
4. Test WiFi range (move controllers closer)
5. Check for WiFi interference (2.4GHz devices nearby)

**Solution**:
```cpp
// Get actual MAC address
WiFi.macAddress(mac);
printMacAddress(mac);

// Update in shared/MicroEdenCommon/MicroEdenLib.h
```

### Relays switching erratically

**Symptoms**: Multiple relays activate unexpectedly, random switching

**Checks**:
1. Verify shift register wiring (LATCH, CLOCK, DATA)
2. Check relay board power supply voltage (should be stable 5V)
3. Test with sequential test: `relay->testSequential()`
4. Check for electrical noise on control lines

**Solution**:
- Add 10kΩ pull-down resistors on LATCH, CLOCK, DATA
- Use shielded cable for control lines
- Verify relay board ground connected to controller ground

### Sensor readings invalid

**Symptoms**: Temperature/humidity/CO2 showing 0 or nonsensical values

**Checks**:
1. Verify SCD30 sensor powered (3.3V or 5V)
2. Check I2C connections (SDA, SCL, GND)
3. Verify I2C pull-up resistors present (4.7kΩ to 3.3V)
4. Test I2C bus with i2c scanner

**Solution**:
```bash
# Monitor main controller serial
# Should see periodic climate readings
Temperature: XX.X°C
Humidity: XX.X%
CO2: XXXX ppm
```

### Schedule not persisting

**Symptoms**: Schedule resets after power cycle

**Checks**:
1. Verify RTC battery present and charged
2. Check RTC time is set correctly
3. Monitor serial for Preferences errors
4. Verify flash memory available

**Solution**:
- Replace RTC battery (CR2032)
- Force set time with `FORCE_SET_TIME = true`
- Check flash usage with `ESP.getFreeSketchSpace()`

---

## Production Deployment

### Environmental Considerations

- **Operating temperature**: 0-50°C (controllers)
- **Humidity**: 20-80% RH (non-condensing)
- **Ventilation**: Ensure adequate airflow around controllers
- **Vibration**: Secure mounting to prevent connector loosening

### Maintenance Schedule

**Weekly**:
- [ ] Visual inspection of all connections
- [ ] Check relay operation (listen for clicks)
- [ ] Verify sensor readings reasonable

**Monthly**:
- [ ] Clean dust from enclosures
- [ ] Check RTC time accuracy
- [ ] Verify schedule progress matches expected
- [ ] Test emergency stop function

**Quarterly**:
- [ ] Backup system configuration
- [ ] Test communication failure (safe mode)
- [ ] Inspect relay contacts for wear
- [ ] Check all fuses

**Annually**:
- [ ] Replace RTC battery
- [ ] Recalibrate sensors if available
- [ ] Update firmware if needed
- [ ] Full system functional test

---

## Rollback Procedure

If system exhibits unexpected behavior:

1. **Immediate safe mode**:
   ```
   Power OFF relay controller
   → All loads deactivated
   ```

2. **Revert to previous firmware**:
   ```bash
   git checkout <previous-commit>
   pio run -t upload -e <environment>
   ```

3. **Factory reset**:
   - Hold BOOT button during power-on
   - Flash via USB with stock firmware
   - Reconfigure from scratch

---

## Support & Documentation

- **Architecture**: `docs/ARCHITECTURE.md`
- **Relay Mapping**: `docs/RELAY_MAPPING.md`
- **Hardware Setup**: `docs/HARDWARE_SETUP.md`
- **Issue Tracker**: GitHub Issues

---

## Deployment Sign-Off

**Deployment Date**: ___________________

**Deployed By**: ___________________

**Verification**:
- [ ] All controllers flashed and tested
- [ ] Communication verified
- [ ] Relay control functional
- [ ] Safety features tested
- [ ] Documentation reviewed

**Notes**:
_____________________________________________
_____________________________________________
_____________________________________________

**Production Ready**: ☐ YES  ☐ NO

---

**Version**: 1.0
**Last Updated**: 2025-11-08
