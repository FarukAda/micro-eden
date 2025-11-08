#ifndef SCHEDULECONTROLLER_H
#define SCHEDULECONTROLLER_H

#include <Arduino.h>
#include <MicroEdenStages.h>
#include <RtcController.h>

struct Schedule
{
    bool running;
    bool paused;
    uint8_t stageDurations[MEStages::count()];
    uint8_t stage;
    uint8_t lightHours;
    uint8_t darkHours;
    uint8_t minTempC;
    uint8_t maxTempC;
    uint8_t minHumidity;
    uint8_t maxHumidity;
    uint8_t progress;
    uint8_t duration;
    uint8_t totalDuration;
    uint8_t totalProgress;
    RtcTime startDateTime;
    RtcTime lastUpdateDateTime;    
};

struct ScheduleInput {
    uint8_t germinationDuration;
    uint8_t seedlingDuration;
    uint8_t vegetativeDuration;
    uint8_t preFloweringDuration;
    uint8_t floweringDuration;
};

class ScheduleController {
    public:
        ScheduleController();
        Schedule currentSchedule;
        void start(const RtcTime &startDate, ScheduleInput input);
        void stop();
        void pause();
        void resume();
        void update(ScheduleInput input);
        void updateProgress(uint8_t new_progress);
        void progressSchedule(RtcTime currentTime);
        bool isLightTime(RtcTime currentTime) const;

    private:
        void setStageConditions(MEStages::Stage stage);
        bool isSameDay(const RtcTime& time1, const RtcTime& time2) const;
        bool isStageCompleted() const;
        bool isScheduleCompleted() const;
        void reset();
};

#endif // SCHEDULECONTROLLER_H