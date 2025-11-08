#ifndef RELAY_CONTROLLER_H
#define RELAY_CONTROLLER_H

#include <Arduino.h>

class RelayController {
private:
    static const int LATCH_PIN = 12;  // GPIO12 - Latch pin (RCLK/STCP)
    static const int CLOCK_PIN = 13;  // GPIO13 - Clock pin (SCLK/SHCP)
    static const int DATA_PIN = 14;   // GPIO14 - Data pin (SER/DS)
    static const int OE_PIN = 5;      // GPIO5 - Output Enable pin (OE)
    
    static const int NUM_REGISTERS = 2;  // 2 x 74HC595 chips
    static const int NUM_RELAYS = 16;    // 16 relays total
    
    bool relayState[NUM_RELAYS];
    
    void updateShiftRegisters();
    
public:
    RelayController();
    void begin();
    void setRelay(int relayNum, bool state);
    void setAllRelays(bool state);
    bool getRelayState(int relayNum);
    int getRelayCount() { return NUM_RELAYS; }
    void testSequential();
    void testAllOn();
};

#endif