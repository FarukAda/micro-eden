#ifndef RTC_CONTROLLER_H
#define RTC_CONTROLLER_H

#include <Arduino.h>
#include "I2cController.h"

#define RTC_ADDRESS 0x68

struct RtcTime {
    uint8_t seconds;
    uint8_t minutes;
    uint8_t hours;
    uint8_t day_of_week;
    uint8_t day;
    uint8_t month;
    uint16_t year;
};

class RtcController {
public:
    RtcController(I2cController* i2c_controller);

    bool initialize();
    RtcTime getTime();
    bool setTime(const RtcTime& time);
    void printTime();
    void printDate();

private:
    I2cController* i2c;
    bool initialized;

    uint8_t decimalToBcd(uint8_t decimal);
    uint8_t bcdToDecimal(uint8_t bcd);
};

#endif // RTC_CONTROLLER_H
