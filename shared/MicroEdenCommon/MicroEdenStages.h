#ifndef MICROEDENSTAGES_H
#define MICROEDENSTAGES_H

#include <Arduino.h>

#define MICROEDENSTAGES_VERSION 1
#define STAGE_DURATION_OPTIONS 3

namespace MEStages {
    enum class Stage : uint8_t {
        Germination = 0,
        Seedling = 1,
        Vegetative = 2,
        PreFlowering = 3,
        Flowering = 4,
        Count
    };

    struct Conditions {
        Stage stage;                                 // Stage identifier
        uint8_t durations[STAGE_DURATION_OPTIONS];   // Suggested duration options in days (min / typical / max)
        uint8_t lightHours;                          // Light period (hours ON)
        uint8_t darkHours;                           // Dark period (hours OFF)
        uint8_t minTempC;                            // Minimum temperature (°C)
        uint8_t maxTempC;                            // Maximum temperature (°C)
        uint8_t minHumidity;                         // Minimum relative humidity (%)
        uint8_t maxHumidity;                         // Maximum relative humidity (%)
    };

    // Adjust them to match the specific crop species & system requirements.
    static constexpr Conditions stageConditions[] = {
        /* Germination   */ { Stage::Germination,  { 0, 3, 5 },   0, 0,  22, 26, 70, 90 },
        /* Seedling      */ { Stage::Seedling,     { 14, 21, 28 }, 20, 4,  20, 25, 65, 70 },
        /* Vegetative    */ { Stage::Vegetative,   { 36, 50, 64 }, 18, 6,  21, 29, 40, 70 },
        /* PreFlowering  */ { Stage::PreFlowering, { 6, 10, 14 }, 12, 12,  18, 27, 40, 50 },
        /* Flowering     */ { Stage::Flowering,    { 42, 67, 92 },10, 14, 18, 24, 30, 40 },
    };

    static_assert(static_cast<uint8_t>(Stage::Count) == (sizeof(stageConditions)/sizeof(stageConditions[0])), "stageConditions must match Stage::Count");

    // Return number of defined stages
    inline constexpr uint8_t count() { return static_cast<uint8_t>(Stage::Count); }

    // Convert raw number (e.g. from storage or UI) to Stage enum (returns Stage::Count if invalid)
    inline Stage toStage(uint8_t n) {
        return (n < count()) ? static_cast<Stage>(n) : Stage::Count;
    }

    // Get C string name for a stage
    inline const char* name(Stage s) {
        switch(s) {
            case Stage::Germination:   return "Germination";
            case Stage::Seedling:      return "Seedling";
            case Stage::Vegetative:    return "Vegetative";
            case Stage::PreFlowering:  return "Pre-Flowering";
            case Stage::Flowering:     return "Flowering";
            default:                   return "Unknown";
        }
    }

    // Convenience: name from raw number
    inline const char* name(uint8_t n) { return name(toStage(n)); }

    // Retrieve conditions for a given stage (nullptr if invalid)
    inline const Conditions* getConditions(Stage s) {
        uint8_t idx = static_cast<uint8_t>(s);
        if (idx >= count()) return nullptr;
        return &stageConditions[idx];
    }

    inline const Conditions* getConditions(uint8_t n) { return getConditions(toStage(n)); }

    // Safe accessor helpers for individual fields (return 0 or 0xFF when invalid)
    inline const uint8_t* getDurations(Stage s) { auto c = getConditions(s); return c ? c->durations : nullptr; }

    inline uint8_t getLightHours(Stage s) { auto c = getConditions(s); return c ? c->lightHours : 0; }
    inline uint8_t getDarkHours(Stage s)  { auto c = getConditions(s); return c ? c->darkHours  : 0; }
    inline uint8_t getMinTemp(Stage s)    { auto c = getConditions(s); return c ? c->minTempC   : 0; }
    inline uint8_t getMaxTemp(Stage s)    { auto c = getConditions(s); return c ? c->maxTempC   : 0; }
    inline uint8_t getMinHumidity(Stage s){ auto c = getConditions(s); return c ? c->minHumidity: 0; }
    inline uint8_t getMaxHumidity(Stage s){ auto c = getConditions(s); return c ? c->maxHumidity: 0; }
    
}

#endif // MICROEDENSTAGES_H
