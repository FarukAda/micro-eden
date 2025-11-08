#include "RelayController.h"

RelayController::RelayController() {
    // Initialize all relays to OFF
    for (int i = 0; i < NUM_RELAYS; i++) {
        relayState[i] = false;
    }
}

void RelayController::begin() {
    Serial.println("Initializing ESP_RELAYX16_VL.2 RelayController...");
    Serial.println("74HC595 Configuration: Data=GPIO14, Clock=GPIO13, Latch=GPIO12, OE=GPIO5");
    
    // Initialize shift register pins
    pinMode(LATCH_PIN, OUTPUT);
    pinMode(CLOCK_PIN, OUTPUT);
    pinMode(DATA_PIN, OUTPUT);
    pinMode(OE_PIN, OUTPUT);
    
    // Enable outputs (active low)
    digitalWrite(OE_PIN, LOW);
    
    // Clear all outputs
    digitalWrite(LATCH_PIN, LOW);
    for (int i = 0; i < NUM_REGISTERS; i++) {
        shiftOut(DATA_PIN, CLOCK_PIN, MSBFIRST, 0x00);
    }
    digitalWrite(LATCH_PIN, HIGH);
    
    Serial.println("RelayController initialization complete - All relays OFF");
}

void RelayController::updateShiftRegisters() {
    // Create output data array
    byte outputData[NUM_REGISTERS];
    for (int i = 0; i < NUM_REGISTERS; i++) {
        outputData[i] = 0;
    }
    
    // Set bits based on relay states
    for (int i = 0; i < NUM_RELAYS; i++) {
        int regNum = i / 8;
        int bitNum = i % 8;
        if (relayState[i]) {
            bitSet(outputData[regNum], bitNum);
        }
    }
    
    // Shift out data
    digitalWrite(LATCH_PIN, LOW);
    for (int i = NUM_REGISTERS - 1; i >= 0; i--) {
        shiftOut(DATA_PIN, CLOCK_PIN, MSBFIRST, outputData[i]);
    }
    digitalWrite(LATCH_PIN, HIGH);
}

void RelayController::setRelay(int relayNum, bool state) {
    if (relayNum < 0 || relayNum >= NUM_RELAYS) {
        Serial.print("Error: Invalid relay number ");
        Serial.print(relayNum);
        Serial.print(". Valid range: 0-");
        Serial.println(NUM_RELAYS - 1);
        return;
    }
    
    relayState[relayNum] = state;
    updateShiftRegisters();
    
    Serial.print("Relay ");
    Serial.print(relayNum);
    Serial.print(" set to ");
    Serial.println(state ? "ON" : "OFF");
}

void RelayController::setAllRelays(bool state) {
    Serial.print("Setting all relays to ");
    Serial.println(state ? "ON" : "OFF");
    
    for (int i = 0; i < NUM_RELAYS; i++) {
        relayState[i] = state;
    }
    updateShiftRegisters();
}

bool RelayController::getRelayState(int relayNum) {
    if (relayNum < 0 || relayNum >= NUM_RELAYS) {
        return false;
    }
    return relayState[relayNum];
}

void RelayController::testSequential() {
    Serial.println("Running sequential relay test...");
    
    // Clear all first
    setAllRelays(false);
    delay(1000);
    
    // Test each relay
    for (int i = 0; i < NUM_RELAYS; i++) {
        Serial.print("Testing Relay ");
        Serial.println(i);
        
        setRelay(i, true);
        delay(1000);
        setRelay(i, false);
        delay(500);
    }
    
    Serial.println("Sequential test complete");
}

void RelayController::testAllOn() {
    Serial.println("Testing all relays ON for 3 seconds...");
    
    setAllRelays(true);
    delay(3000);
    setAllRelays(false);
    
    Serial.println("All relays test complete");
}
