#include "ScheduleController.h"

// Simplified implementation avoiding direct enum-array subscripting issues.
ScheduleController::ScheduleController() { reset(); }

static uint8_t durationFromInput(uint8_t stageIdx, uint8_t option)
{
    const auto *cond = MEStages::getConditions(stageIdx);
    if (!cond)
        return 0;
    if (option >= STAGE_DURATION_OPTIONS)
        option = STAGE_DURATION_OPTIONS - 1;
    return cond->durations[option];
}

void ScheduleController::reset()
{
    currentSchedule.running = false;
    currentSchedule.paused = false;
    currentSchedule.stage = 0;
    currentSchedule.progress = 0;
    currentSchedule.duration = 0;
    currentSchedule.totalDuration = 0;
    currentSchedule.totalProgress = 0;
    for (uint8_t i = 0; i < MEStages::count(); ++i)
        currentSchedule.stageDurations[i] = 0;
    currentSchedule.lightHours = 0;
    currentSchedule.darkHours = 0;
    currentSchedule.minTempC = 0;
    currentSchedule.maxTempC = 0;
    currentSchedule.minHumidity = 0;
    currentSchedule.maxHumidity = 0;
    currentSchedule.startDateTime = RtcTime();
    currentSchedule.lastUpdateDateTime = RtcTime();
}

void ScheduleController::start(const RtcTime &startDate, ScheduleInput input)
{
    uint8_t d[5];
    d[0] = durationFromInput(0, input.germinationDuration);
    d[1] = durationFromInput(1, input.seedlingDuration);
    d[2] = durationFromInput(2, input.vegetativeDuration);
    d[3] = durationFromInput(3, input.preFloweringDuration);
    d[4] = durationFromInput(4, input.floweringDuration);

    currentSchedule.running = true;
    currentSchedule.startDateTime = startDate;
    currentSchedule.duration = d[0];
    currentSchedule.totalDuration = d[0] + d[1] + d[2] + d[3] + d[4];
    for (uint8_t i = 0; i < 5; ++i) currentSchedule.stageDurations[i] = d[i];
    setStageConditions(MEStages::Stage::Germination);
}

void ScheduleController::stop() { reset(); }

void ScheduleController::pause()
{
    if (currentSchedule.running && !currentSchedule.paused)
        currentSchedule.paused = true;
}
void ScheduleController::resume()
{
    if (currentSchedule.running && currentSchedule.paused)
        currentSchedule.paused = false;
}

void ScheduleController::update(ScheduleInput input)
{
    currentSchedule.stageDurations[0] = input.germinationDuration;
    currentSchedule.stageDurations[1] = input.seedlingDuration;
    currentSchedule.stageDurations[2] = input.vegetativeDuration;
    currentSchedule.stageDurations[3] = input.preFloweringDuration;
    currentSchedule.stageDurations[4] = input.floweringDuration;
    currentSchedule.duration = currentSchedule.stageDurations[currentSchedule.stage];
    currentSchedule.totalDuration = 0;
    for (uint8_t i = 0; i < 5; ++i) currentSchedule.totalDuration += currentSchedule.stageDurations[i];
}

void ScheduleController::updateProgress(uint8_t new_progress)
{
    uint8_t old = currentSchedule.progress;
    currentSchedule.progress = new_progress;
    // Prevent underflow when new_progress < old
    if (new_progress >= old) {
        currentSchedule.totalProgress += (new_progress - old);
    } else {
        // If progress is being set backwards, recalculate totalProgress
        currentSchedule.totalProgress = new_progress;
        for (uint8_t i = 0; i < currentSchedule.stage; ++i) {
            currentSchedule.totalProgress += currentSchedule.stageDurations[i];
        }
    }
}

void ScheduleController::progressSchedule(RtcTime currentTime)
{
    if (!currentSchedule.running || currentSchedule.paused)
        return;
    if (isSameDay(currentSchedule.lastUpdateDateTime, currentTime))
        return;
    currentSchedule.progress++;
    currentSchedule.totalProgress++;
    currentSchedule.lastUpdateDateTime = currentTime;
    if (isScheduleCompleted())
    {
        stop();
        return;
    }
    if (isStageCompleted())
    {
        currentSchedule.stage++;
        currentSchedule.progress = 0;
        currentSchedule.duration = currentSchedule.stageDurations[currentSchedule.stage];
        setStageConditions(MEStages::toStage(currentSchedule.stage));
    }
}

bool ScheduleController::isLightTime(RtcTime currentTime) const
{
    uint8_t h = currentTime.hours;
    return (h < currentSchedule.lightHours);
}

void ScheduleController::setStageConditions(MEStages::Stage stage)
{
    const auto *cond = MEStages::getConditions(stage);
    if (!cond)
        return;
    currentSchedule.lightHours = cond->lightHours;
    currentSchedule.darkHours = cond->darkHours;
    currentSchedule.minTempC = cond->minTempC;
    currentSchedule.maxTempC = cond->maxTempC;
    currentSchedule.minHumidity = cond->minHumidity;
    currentSchedule.maxHumidity = cond->maxHumidity;
}

bool ScheduleController::isSameDay(const RtcTime &a, const RtcTime &b) const
{
    return a.year == b.year && a.month == b.month && a.day == b.day;
}

bool ScheduleController::isStageCompleted() const { return currentSchedule.progress >= currentSchedule.duration; }
bool ScheduleController::isScheduleCompleted() const { return currentSchedule.totalProgress >= currentSchedule.totalDuration; }