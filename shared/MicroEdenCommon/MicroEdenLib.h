#ifndef MICROEDENLIB_H
#define MICROEDENLIB_H

#include <Arduino.h>

#define MICROEDENLIB_VERSION 1
#define MAX_MESSAGE_SIZE 256
#define SERIAL_BAUD_RATE 115200

// NOTE: Maintain total struct size == MAX_MESSAGE_SIZE for ESP-NOW transport.
// Header fields: version, sender, domain, type, size (5 bytes)
// Payload bytes = MAX_MESSAGE_SIZE - 5
struct MEMessage
{
    uint8_t version;                       // 0
    uint8_t sender;                        // 1
    uint8_t domain;                        // 2
    uint8_t type;                          // 3
    uint8_t size;                          // 4 (number of valid bytes in payload[])
    uint8_t payload[MAX_MESSAGE_SIZE - 5]; // 251 bytes (total = 256)
};

static_assert(sizeof(MEMessage) == MAX_MESSAGE_SIZE, "MEMessage size mismatch");

namespace MEDevices
{
    struct Mac
    {
        uint8_t bytes[6];
    };

    enum class Device : uint8_t
    {
        MainController = 0,
        RelayController = 1,
        InputController = 2,
        Count
    };

    static constexpr Mac deviceMacs[] = {
        /* MainController */ {{0xE4, 0xB0, 0x63, 0x89, 0x27, 0x28}},
        /* RelayController */ {{68, 25, 0xDD, 0xF0, 0x3E, 0xF0}},
        /* InputController */ {{0xC8, 0xC9, 0xA3, 0xC8, 0x3A, 0x98}}};

    static_assert(static_cast<uint8_t>(Device::Count) == (sizeof(deviceMacs) / sizeof(deviceMacs[0])), "deviceMacs must match Device::Count");

    inline const Mac &getMac(Device d)
    {
        return deviceMacs[static_cast<uint8_t>(d)];
    }

    inline const uint8_t *getMacBytes(Device d)
    {
        return getMac(d).bytes;
    }

    inline String macToString(const uint8_t *macBytes)
    {
        char buf[18]; // 6*2 hex + 5 colons + null
        snprintf(buf, sizeof(buf), "%02X:%02X:%02X:%02X:%02X:%02X",
                 macBytes[0], macBytes[1], macBytes[2], macBytes[3], macBytes[4], macBytes[5]);
        return String(buf);
    }

    inline String macToString(Device d)
    {
        return macToString(getMacBytes(d));
    }
}

namespace MEDomain
{
    enum : uint8_t
    {
        System = 0,
        Schedule = 1,
        Light = 2,
        Cooling = 3,
        AirFlow = 4,
        Display = 5,
        Water = 6,
        WaterAir = 7,
        Nutrient = 8,
        SensorPH = 9,
        SensorEC = 10,
        SensorWT = 11,
        SensorWL = 12,
        SensorGWL = 13,
        Count
    };
}

namespace MESystemType
{
    enum : uint8_t
    {
        Heartbeat = 0,
        Ack = 1,
        StatusRequest = 2,
        StatusResponse = 3,
    };
}

namespace MEScheduleType
{
    enum : uint8_t
    {
        Start = 0,
        Stop = 1,
        Pauze = 2,
        Resume = 3,
        Update = 4,
        UpdateProgress = 5,
    };
}

namespace MEActionType
{
    enum : uint8_t
    {
        TurnOn = 0,
        TurnOff = 1,
        SetValue = 2,
        Toggle = 3,
    };
}

namespace MEOverwriteType
{
    enum : uint8_t
    {
        Clear = 0,
        On = 1,
        Off = 2,
    };
}

namespace MetricsIdx {
    enum : uint8_t {
        ScheduleRunning = 0,     // 1 byte
        Stage = 1,                // 1 byte
        StageProgress = 2,        // 1 byte
        StageDuration = 3,        // 1 byte
        TotalProgress = 4,        // 1 byte
        TotalDuration = 5,        // 1 byte
        TemperatureCx10_L = 6,    // 2 bytes (little-endian) scaled *10
        TemperatureCx10_H = 7,
        Humidityx10_L = 8,        // 2 bytes scaled *10
        Humidityx10_H = 9,
        CO2_L = 10,               // 2 bytes ppm
        CO2_H = 11,
        LightState = 12,          // 1 byte
        CoolingSpeed = 13,        // 1 byte (0-100)
        AirflowSpeed = 14,        // 1 byte (0-100)
        LightOverwrite = 15,      // 1 byte
        CoolingOverwrite = 16,    // 1 byte
        AirflowOverwrite = 17,    // 1 byte
        CoolingLevelOverwrite = 18,// 1 byte
        AirflowLevelOverwrite = 19,// 1 byte
        Count
    };
}

#endif // MICROEDENLIB_H
