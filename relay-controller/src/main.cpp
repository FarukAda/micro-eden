#include <Arduino.h>
#include <MicroEdenLib.h>
#include <MicroEdenComm.h>
#include <RelayController.h>

// Relay Mapping for MicroEden System
// Defines which relay controls which system component
namespace RelayMap {
    enum : uint8_t {
        // Lighting (Relays 0-3)
        LIGHT_MAIN = 0,           // Main grow lights
        LIGHT_SUPPLEMENTAL = 1,   // Supplemental/UV lights
        LIGHT_RESERVED_1 = 2,     // Reserved for future lighting
        LIGHT_RESERVED_2 = 3,     // Reserved for future lighting

        // Water System (Relays 4-7)
        WATER_PUMP = 4,           // Main water circulation pump
        WATER_AIR_PUMP = 5,       // Water aeration pump
        WATER_DRAIN_VALVE = 6,    // Drain valve
        WATER_FILL_VALVE = 7,     // Fill valve

        // Nutrients (Relays 8-10)
        NUTRIENT_PUMP_A = 8,      // Nutrient solution A pump
        NUTRIENT_PUMP_B = 9,      // Nutrient solution B pump
        NUTRIENT_PH_DOWN = 10,    // pH Down dosing pump

        // Climate Control (Relays 11-13)
        // Note: Fans are PWM controlled by main-controller, not relays
        HUMIDIFIER = 11,          // Humidifier
        DEHUMIDIFIER = 12,        // Dehumidifier
        HEATER = 13,              // Heater (if needed)

        // Reserved/Expansion (Relays 14-15)
        RESERVED_1 = 14,          // Reserved for expansion
        RESERVED_2 = 15,          // Reserved for expansion

        COUNT = 16
    };
}

// Controller instances
MicroEdenComm commObj;
MicroEdenComm *comm = &commObj;
RelayController relayObj;
RelayController *relay = &relayObj;

// System state
bool lightState = false;
bool scheduleRunning = false;
unsigned long lastHeartbeatTime = 0;
bool connectionLost = false;
const unsigned long HEARTBEAT_TIMEOUT_MS = 10000; // 10 seconds

// Status LED (optional - set to -1 to disable)
const int STATUS_LED_PIN = 2;  // Built-in LED on most ESP32 boards
enum LedState {
    LED_OFF = 0,
    LED_SLOW_BLINK = 1,      // Waiting for connection
    LED_FAST_BLINK = 2,      // Connection lost warning
    LED_SOLID = 3            // Normal operation
};

// Function declarations
void handleSystemMessage(const MEMessage *msg);
void handleScheduleMessage(const MEMessage *msg);
void handleLightMessage(const MEMessage *msg);
void handleCoolingMessage(const MEMessage *msg);
void handleAirFlowMessage(const MEMessage *msg);
void handleWaterMessage(const MEMessage *msg);
void handleWaterAirMessage(const MEMessage *msg);
void handleNutrientMessage(const MEMessage *msg);
void checkConnectionHealth();
void enterSafeMode();
void sendRelayStatus();
void updateStatusLED();

// Message callback from ESP-NOW
void onMessageReceived(const uint8_t *mac, const MEMessage *msg) {
    if (!msg) return;

    // Only accept messages from MainController
    if (!comm->compareMac(mac, MEDevices::getMacBytes(MEDevices::Device::MainController))) {
        Serial.print("Ignoring message from unknown device: ");
        comm->printMacAddress(mac);
        return;
    }

    // Update heartbeat for connection monitoring
    lastHeartbeatTime = millis();
    if (connectionLost) {
        connectionLost = false;
        Serial.println("Connection to MainController restored!");
    }

    // Route message based on domain
    switch (msg->domain) {
        case MEDomain::System:
            handleSystemMessage(msg);
            break;
        case MEDomain::Schedule:
            handleScheduleMessage(msg);
            break;
        case MEDomain::Light:
            handleLightMessage(msg);
            break;
        case MEDomain::Cooling:
            handleCoolingMessage(msg);
            break;
        case MEDomain::AirFlow:
            handleAirFlowMessage(msg);
            break;
        case MEDomain::Water:
            handleWaterMessage(msg);
            break;
        case MEDomain::WaterAir:
            handleWaterAirMessage(msg);
            break;
        case MEDomain::Nutrient:
            handleNutrientMessage(msg);
            break;
        default:
            Serial.print("Unhandled domain: ");
            Serial.println(msg->domain);
            break;
    }
}

void setup() {
    Serial.begin(SERIAL_BAUD_RATE);

    // Wait for serial with timeout
    uint32_t start = millis();
    while (!Serial && (millis() - start < 3000)) {
        delay(10);
    }

    Serial.println();
    Serial.println("=== MicroEden Relay Controller Starting ===");
    Serial.print("Hardware: WT32-ETH01 | Relays: ");
    Serial.println(RelayMap::COUNT);

    // Initialize status LED (if enabled)
    if (STATUS_LED_PIN >= 0) {
        pinMode(STATUS_LED_PIN, OUTPUT);
        digitalWrite(STATUS_LED_PIN, HIGH);  // LED on during init
        Serial.print("Status LED enabled on GPIO");
        Serial.println(STATUS_LED_PIN);
    }

    // Initialize relay controller first (for safe state)
    Serial.println("Initializing relay controller...");
    relay->begin();

    // Ensure all relays are OFF on startup (safe state)
    relay->setAllRelays(false);
    Serial.println("All relays set to safe state (OFF)");

    // Initialize ESP-NOW communication
    Serial.println("Initializing ESP-NOW communication...");
    if (!comm->initialize(MEDevices::Device::RelayController)) {
        Serial.println("FATAL: Failed to initialize ESP-NOW!");
        Serial.println("System will operate in safe mode (all relays OFF)");
        enterSafeMode();
        return;
    }

    // Set message callback
    comm->setMessageCallback(onMessageReceived);

    // Add peers
    if (!comm->addPeer(MEDevices::getMacBytes(MEDevices::Device::MainController))) {
        Serial.println("Warning: Failed to add MainController as peer");
    }

    if (!comm->addPeer(MEDevices::getMacBytes(MEDevices::Device::InputController))) {
        Serial.println("Warning: Failed to add InputController as peer");
    }

    Serial.println("=== Relay Controller Initialization Complete ===");
    Serial.println("Waiting for commands from MainController...");
}

void loop() {
    static unsigned long lastCheck = 0;
    unsigned long now = millis();

    // Update status LED
    updateStatusLED();

    // Check connection health every second
    if (now - lastCheck >= 1000) {
        lastCheck = now;
        checkConnectionHealth();
    }

    // If in safe mode, do nothing
    if (connectionLost && (now - lastHeartbeatTime > HEARTBEAT_TIMEOUT_MS * 3)) {
        // After 30 seconds of no connection, enter complete safe mode
        static bool safeModeEntered = false;
        if (!safeModeEntered) {
            Serial.println("CRITICAL: Extended connection loss - entering safe mode");
            enterSafeMode();
            safeModeEntered = true;
        }
    }

    delay(10); // Small delay to prevent CPU spinning
}

void handleSystemMessage(const MEMessage *msg) {
    switch (msg->type) {
        case MESystemType::Heartbeat:
            // Heartbeat received - connection is healthy
            // Timestamp already updated in onMessageReceived
            break;

        case MESystemType::StatusRequest:
            Serial.println("Status request received - sending relay status");
            sendRelayStatus();
            break;

        default:
            break;
    }
}

void handleScheduleMessage(const MEMessage *msg) {
    switch (msg->type) {
        case MEScheduleType::Start:
            Serial.println("Schedule started - system active");
            scheduleRunning = true;
            break;

        case MEScheduleType::Stop:
            Serial.println("Schedule stopped - entering safe state");
            scheduleRunning = false;
            // Turn off all relays when schedule stops
            relay->setRelay(RelayMap::LIGHT_MAIN, false);
            relay->setRelay(RelayMap::LIGHT_SUPPLEMENTAL, false);
            relay->setRelay(RelayMap::WATER_PUMP, false);
            relay->setRelay(RelayMap::NUTRIENT_PUMP_A, false);
            relay->setRelay(RelayMap::NUTRIENT_PUMP_B, false);
            relay->setRelay(RelayMap::NUTRIENT_PH_DOWN, false);
            break;

        case MEScheduleType::Pauze:
            Serial.println("Schedule paused");
            // Keep current relay states
            break;

        case MEScheduleType::Resume:
            Serial.println("Schedule resumed");
            break;

        default:
            break;
    }
}

void handleLightMessage(const MEMessage *msg) {
    switch (msg->type) {
        case MEActionType::TurnOn:
            Serial.println("Light: ON");
            relay->setRelay(RelayMap::LIGHT_MAIN, true);
            relay->setRelay(RelayMap::LIGHT_SUPPLEMENTAL, true);
            lightState = true;
            break;

        case MEActionType::TurnOff:
            Serial.println("Light: OFF");
            relay->setRelay(RelayMap::LIGHT_MAIN, false);
            relay->setRelay(RelayMap::LIGHT_SUPPLEMENTAL, false);
            lightState = false;
            break;

        case MEActionType::Toggle:
            Serial.println("Light: TOGGLE");
            lightState = !lightState;
            relay->setRelay(RelayMap::LIGHT_MAIN, lightState);
            relay->setRelay(RelayMap::LIGHT_SUPPLEMENTAL, lightState);
            break;

        default:
            break;
    }
}

void handleCoolingMessage(const MEMessage *msg) {
    // Note: Cooling fans are PWM controlled by main-controller
    // Relays could control additional cooling equipment (AC units, etc.)
    switch (msg->type) {
        case MEActionType::TurnOn:
            Serial.println("Cooling assist: ON");
            // Could control dehumidifier or AC unit here
            break;

        case MEActionType::TurnOff:
            Serial.println("Cooling assist: OFF");
            break;

        default:
            break;
    }
}

void handleAirFlowMessage(const MEMessage *msg) {
    // Note: Airflow fans are PWM controlled by main-controller
    // This could control additional ventilation equipment
    switch (msg->type) {
        case MEActionType::TurnOn:
            Serial.println("Airflow assist: ON");
            break;

        case MEActionType::TurnOff:
            Serial.println("Airflow assist: OFF");
            break;

        default:
            break;
    }
}

void handleWaterMessage(const MEMessage *msg) {
    switch (msg->type) {
        case MEActionType::TurnOn:
            Serial.println("Water pump: ON");
            relay->setRelay(RelayMap::WATER_PUMP, true);
            break;

        case MEActionType::TurnOff:
            Serial.println("Water pump: OFF");
            relay->setRelay(RelayMap::WATER_PUMP, false);
            break;

        case MEActionType::Toggle:
            Serial.println("Water pump: TOGGLE");
            relay->setRelay(RelayMap::WATER_PUMP,
                          !relay->getRelayState(RelayMap::WATER_PUMP));
            break;

        default:
            break;
    }
}

void handleWaterAirMessage(const MEMessage *msg) {
    switch (msg->type) {
        case MEActionType::TurnOn:
            Serial.println("Water air pump: ON");
            relay->setRelay(RelayMap::WATER_AIR_PUMP, true);
            break;

        case MEActionType::TurnOff:
            Serial.println("Water air pump: OFF");
            relay->setRelay(RelayMap::WATER_AIR_PUMP, false);
            break;

        case MEActionType::Toggle:
            Serial.println("Water air pump: TOGGLE");
            relay->setRelay(RelayMap::WATER_AIR_PUMP,
                          !relay->getRelayState(RelayMap::WATER_AIR_PUMP));
            break;

        default:
            break;
    }
}

void handleNutrientMessage(const MEMessage *msg) {
    // Nutrient pumps - typically pulsed for dosing
    // Payload could contain pump selection and duration
    switch (msg->type) {
        case MEActionType::TurnOn:
            if (msg->size >= 1) {
                uint8_t pump = msg->payload[0]; // Which pump (0=A, 1=B, 2=pH)
                Serial.print("Nutrient pump ");
                Serial.print(pump);
                Serial.println(": ON");

                if (pump == 0) relay->setRelay(RelayMap::NUTRIENT_PUMP_A, true);
                else if (pump == 1) relay->setRelay(RelayMap::NUTRIENT_PUMP_B, true);
                else if (pump == 2) relay->setRelay(RelayMap::NUTRIENT_PH_DOWN, true);
            }
            break;

        case MEActionType::TurnOff:
            if (msg->size >= 1) {
                uint8_t pump = msg->payload[0];
                Serial.print("Nutrient pump ");
                Serial.print(pump);
                Serial.println(": OFF");

                if (pump == 0) relay->setRelay(RelayMap::NUTRIENT_PUMP_A, false);
                else if (pump == 1) relay->setRelay(RelayMap::NUTRIENT_PUMP_B, false);
                else if (pump == 2) relay->setRelay(RelayMap::NUTRIENT_PH_DOWN, false);
            }
            break;

        default:
            break;
    }
}

void checkConnectionHealth() {
    if (lastHeartbeatTime == 0) {
        // Haven't received any messages yet
        return;
    }

    unsigned long timeSinceHeartbeat = millis() - lastHeartbeatTime;

    if (timeSinceHeartbeat > HEARTBEAT_TIMEOUT_MS && !connectionLost) {
        connectionLost = true;
        Serial.println("WARNING: Connection to MainController lost!");
        Serial.print("Last heartbeat was ");
        Serial.print(timeSinceHeartbeat / 1000);
        Serial.println(" seconds ago");
        Serial.println("Maintaining current relay states...");
    }
}

void enterSafeMode() {
    Serial.println("=== ENTERING SAFE MODE ===");
    Serial.println("Turning OFF all relays for safety");

    // Turn off all relays
    relay->setAllRelays(false);

    Serial.println("Safe mode active - system halted");
    Serial.println("Please check MainController connection and restart");

    // Halt system in safe mode
    while (true) {
        delay(1000);
    }
}

void sendRelayStatus() {
    MEMessage status{};
    status.version = MICROEDENLIB_VERSION;
    status.sender = static_cast<uint8_t>(MEDevices::Device::RelayController);
    status.domain = MEDomain::System;
    status.type = MESystemType::StatusResponse;
    status.size = 2;  // 2 bytes for 16 relays (bit-packed)

    // Pack relay states into 2 bytes (16 bits)
    uint16_t relayStates = 0;
    for (int i = 0; i < 16; i++) {
        if (relay->getRelayState(i)) {
            relayStates |= (1 << i);
        }
    }

    status.payload[0] = relayStates & 0xFF;        // Low byte
    status.payload[1] = (relayStates >> 8) & 0xFF; // High byte

    comm->sendMessage(MEDevices::getMacBytes(MEDevices::Device::MainController), status);

    Serial.print("Sent relay status: 0x");
    Serial.println(relayStates, HEX);
}

void updateStatusLED() {
    if (STATUS_LED_PIN < 0) return;  // LED disabled

    static unsigned long lastBlink = 0;
    static bool ledState = false;
    unsigned long now = millis();

    // Determine LED mode based on system state
    LedState mode;
    if (lastHeartbeatTime == 0) {
        mode = LED_SLOW_BLINK;  // Waiting for first heartbeat
    } else if (connectionLost) {
        mode = LED_FAST_BLINK;  // Connection lost
    } else {
        mode = LED_SOLID;       // Normal operation
    }

    // Update LED based on mode
    switch (mode) {
        case LED_OFF:
            digitalWrite(STATUS_LED_PIN, LOW);
            break;

        case LED_SOLID:
            digitalWrite(STATUS_LED_PIN, HIGH);
            break;

        case LED_SLOW_BLINK:  // 1 Hz
            if (now - lastBlink >= 500) {
                ledState = !ledState;
                digitalWrite(STATUS_LED_PIN, ledState ? HIGH : LOW);
                lastBlink = now;
            }
            break;

        case LED_FAST_BLINK:  // 4 Hz
            if (now - lastBlink >= 125) {
                ledState = !ledState;
                digitalWrite(STATUS_LED_PIN, ledState ? HIGH : LOW);
                lastBlink = now;
            }
            break;
    }
}
