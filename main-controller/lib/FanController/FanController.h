#ifndef FAN_CONTROLLER_H
#define FAN_CONTROLLER_H

#include <Arduino.h>

#define MAX_FAN_GROUPS 2
#define FAN_SPEED_LOW 20
#define FAN_SPEED_MEDIUM 50
#define FAN_SPEED_HIGH 100

class FanController {
public:
    // Constructor
    FanController();
    
    // Initialize fan controller with specified groups and pins
    bool initialize(size_t groups, int* pins);
    
    // Set speed for group 1 (0-100%)
    bool setSpeedGroup1(unsigned int percentage);
    
    // Set speed for group 2 (0-100%)
    bool setSpeedGroup2(unsigned int percentage);
    
    // Set speed for specific group
    bool setSpeedGroup(int group, unsigned int percentage);
    
    // Test function to validate PWM output
    void testPWM(int group);

private:
    struct FanGroup {
        int pin;
        int pwm_channel;
        bool initialized;
    };
    
    FanGroup groups[MAX_FAN_GROUPS];
    size_t num_groups;
    bool initialized;
    
    // PWM configuration
    static constexpr int PWM_FREQUENCY = 25000; // 25 kHz for Noctua fans
    static constexpr int PWM_RESOLUTION = 8;    // 8-bit resolution (0-255)
    
    // Helper functions
    bool configureFanGroup(int group_index, int pin);
    uint32_t calculateDutyCycle(unsigned int percentage);
};

#endif // FAN_CONTROLLER_H
