#include "FanController.h"

FanController::FanController() : num_groups(0), initialized(false) {
    for (int i = 0; i < MAX_FAN_GROUPS; i++) {
        groups[i].pin = -1;
        groups[i].pwm_channel = -1;
        groups[i].initialized = false;
    }
}

bool FanController::initialize(size_t groups_count, int* pins) {
    Serial.println("----------------------------- Fan Controller -----------------------------");
    
    if (groups_count < 1 || groups_count > MAX_FAN_GROUPS || !pins) {
        Serial.println("Invalid groups count or pins array");
        return false;
    }
    
    Serial.print("Initializing ");
    Serial.print(groups_count);
    Serial.println(" fan groups...");
    
    num_groups = groups_count;
    
    // Configure each group
    for (size_t i = 0; i < num_groups; i++) {
        if (!configureFanGroup(i, pins[i])) {
            Serial.print("Failed to configure group ");
            Serial.println(i);
            return false;
        }
        
        Serial.print("Group ");
        Serial.print(i + 1);
        Serial.print(" configured on pin ");
        Serial.println(pins[i]);
    }
    
    initialized = true;
    Serial.println("Fan controller initialized");
    return true;
}

bool FanController::setSpeedGroup1(unsigned int percentage) {
    return setSpeedGroup(0, percentage);
}

bool FanController::setSpeedGroup2(unsigned int percentage) {
    return setSpeedGroup(1, percentage);
}

bool FanController::setSpeedGroup(int group, unsigned int percentage) {
    if (!initialized || group < 0 || group >= (int)num_groups) {
        Serial.println("Fan controller not initialized or invalid group");
        return false;
    }
    
    if (!groups[group].initialized) {
        Serial.print("Group ");
        Serial.print(group + 1);
        Serial.println(" not properly initialized");
        return false;
    }
    
    if (percentage > 100) {
        Serial.println("Setting fan speed to 100%");
        percentage = 100;
    }
    
    if (percentage < 1) {
        Serial.println("Setting fan speed to 0%");
        percentage = 0;
    }
    
    uint32_t duty_cycle = calculateDutyCycle(percentage);
    
    // Debug output
    Serial.print("Group ");
    Serial.print(group + 1);
    Serial.print(" (Pin ");
    Serial.print(groups[group].pin);
    Serial.print(", Channel ");
    Serial.print(groups[group].pwm_channel);
    Serial.print("): Setting ");
    Serial.print(percentage);
    Serial.print("% (duty cycle: ");
    Serial.print(duty_cycle);
    Serial.println(")");
    
    // Use ESP32 ledc for PWM
    ledcWrite(groups[group].pwm_channel, duty_cycle);
    
    return true;
}

bool FanController::configureFanGroup(int group_index, int pin) {
    if (group_index < 0 || group_index >= MAX_FAN_GROUPS) {
        Serial.print("Invalid group index: ");
        Serial.println(group_index);
        return false;
    }
    
    Serial.print("Configuring group ");
    Serial.print(group_index);
    Serial.print(" on pin ");
    Serial.println(pin);
    
    groups[group_index].pin = pin;
    groups[group_index].pwm_channel = group_index; // Use group index as channel
    
    // Configure PWM channel
    double freq = ledcSetup(groups[group_index].pwm_channel, PWM_FREQUENCY, PWM_RESOLUTION);
    if (freq == 0) {
        Serial.print("Failed to setup PWM channel ");
        Serial.print(groups[group_index].pwm_channel);
        Serial.print(" with frequency ");
        Serial.println(PWM_FREQUENCY);
        return false;
    }
    
    Serial.print("PWM channel ");
    Serial.print(groups[group_index].pwm_channel);
    Serial.print(" configured at ");
    Serial.print(freq);
    Serial.println(" Hz");
    
    // Attach pin to PWM channel
    ledcAttachPin(pin, groups[group_index].pwm_channel);
    Serial.print("Pin ");
    Serial.print(pin);
    Serial.print(" attached to PWM channel ");
    Serial.println(groups[group_index].pwm_channel);
    
    // Set initial duty cycle to 0 (fan off)
    ledcWrite(groups[group_index].pwm_channel, 0);
    Serial.println("Initial duty cycle set to 0");
    
    groups[group_index].initialized = true;
    return true;
}

uint32_t FanController::calculateDutyCycle(unsigned int percentage) {
    // Convert percentage to duty cycle value (0-255 for 8-bit resolution)
    return (percentage * ((1 << PWM_RESOLUTION) - 1)) / 100;
}

void FanController::testPWM(int group) {
    if (!initialized || group < 0 || group >= (int)num_groups) {
        Serial.println("Cannot test PWM - invalid group");
        return;
    }
    
    Serial.print("Testing PWM for group ");
    Serial.print(group + 1);
    Serial.print(" on pin ");
    Serial.println(groups[group].pin);

    // Test at 0%, 10%, 20%, 30%, 40%, 50%, 60%, 70%, 80%, 90%, 100%
    int test_speeds[] = {0, 10, 20, 30, 40, 50, 60, 70, 80, 90, 100};

    for (int i = 0; i < 11; i++) {
        Serial.print("Setting speed to ");
        Serial.print(test_speeds[i]);
        Serial.println("%");
        
        setSpeedGroup(group, test_speeds[i]);
        delay(10000); // Hold for 10 seconds
    }
    
    // Return to 0%
    setSpeedGroup(group, 0);
    Serial.println("PWM test complete");
}
