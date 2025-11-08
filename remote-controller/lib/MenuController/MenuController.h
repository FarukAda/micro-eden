#ifndef MENU_CONTROLLER_H
#define MENU_CONTROLLER_H

#include <Arduino.h>
#include "Touch_Driver.h"
#include "LCD_Driver.h"
#include "GUI_Paint.h"
#include "fonts.h"
#include <MicroEdenStages.h>
#include <MicroEdenComm.h>

namespace Menus
{
    enum class Screen : uint8_t {
        Start = 0,
        ConfigGermination = 1,
        ConfigSeedling = 2,
        ConfigVegetative = 3,
        ConfigPreFlowering = 4,
        ConfigFlowering = 5,
        ConfigConfirm = 6,
        Main = 7,
        MainStop = 8,
        MainPause = 9,
        MainUpdate = 10,
        MainProgress = 11,
        MainLight = 12,
        MainCooling = 13,
        MainAirflow = 14,
        UpdateScheduleGermination = 15,
        UpdateScheduleSeedling = 16,
        UpdateScheduleVegetative = 17,
        UpdateSchedulePreFlowering = 18,
        UpdateScheduleFlowering = 19,
        UpdateScheduleConfirm = 20,
        UpdateProgress = 21,
        UpdateProgressConfirm = 22,
        UpdateLight = 23,
        UpdateLightConfirm = 24,
        UpdateCooling = 25,
        UpdateCoolingConfirm = 26,
        UpdateAirflow = 27,
        UpdateAirflowConfirm = 28,
        Count = 29
    };
}


class MenuController {
  public:
    bool running;
    bool paused;
    
    uint8_t lightOverwrite;
    uint8_t coolingOverwrite;
    uint8_t airflowOverwrite;
    uint8_t coolingLevelOverwrite;
    uint8_t airflowLevelOverwrite;
    uint8_t stageDurations[MEStages::count()];
    uint8_t stage;
    uint8_t progress;
    uint8_t duration;
    uint8_t totalDuration;
    uint8_t totalProgress;
    uint8_t light;
    uint8_t cooling;
    uint8_t airflow;
    uint8_t temperature;
    uint8_t humidity;
    uint16_t co2;
    uint8_t tempProgress;
    uint8_t tempLightOverwrite;
    uint8_t tempCoolingOverwrite;
    uint8_t tempAirflowOverwrite;
    uint8_t tempCoolingLevelOverwrite;
    uint8_t tempAirflowLevelOverwrite;
    
    MenuController();
    bool initialize(MicroEdenComm* comm);
    void update(uint8_t gesture);

  private:
    MicroEdenComm* comm;
    uint8_t current;
    uint8_t selection[MEStages::count()];

    void handleConfig(uint8_t gesture);
    void handleUpdate(uint8_t gesture);
    void handleConfirmSchedule(uint8_t gesture);
    void handleUpdateConfirm(uint8_t gesture);
    void handleMain(uint8_t gesture);
    void handleMainProgress(uint8_t gesture);
    void handleMainUpdate(uint8_t gesture);
    void handleMainLight(uint8_t gesture);
    void handleMainCooling(uint8_t gesture);
    void handleMainAirflow(uint8_t gesture);
    void handleMainPause(uint8_t gesture);
    void handleMainStop(uint8_t gesture);
    void handleUpdateProgress(uint8_t gesture);
    void handleUpdateProgressConfirm(uint8_t gesture);
    void handleUpdateLight(uint8_t gesture);
    void handleUpdateLightConfirm(uint8_t gesture);
    void handleUpdateCooling(uint8_t gesture);
    void handleUpdateCoolingConfirm(uint8_t gesture);
    void handleUpdateAirflow(uint8_t gesture);
    void handleUpdateAirflowConfirm(uint8_t gesture);

    void drawStart();
    void drawConfig(uint8_t _current, uint8_t _stage, const char* valueOverride = nullptr);
    void drawConfigConfirm();
    void drawMain();
    void drawToggle(const char* label, const char* state, const char* action, int16_t label_color = WHITE, int16_t state_color = GREEN);
    void drawSwitch(const char* label, uint8_t state, int16_t label_color = WHITE, int16_t state_color = GREEN);
    void drawValue(const char *label, const char *state, int16_t label_color = WHITE, int16_t state_color = GREEN);
    void drawUpdateProgress();
    void drawUpdateProgressConfirm();
    void drawUpdateLightConfirm();
    void drawUpdateCoolingConfirm();
    void drawUpdateAirflowConfirm();

    void reset();
    uint16_t getCenteredX(const char *text, sFONT *font);
    void drawCenteredString(uint16_t y, const char *text, sFONT *font, uint16_t textColor, uint16_t bgColor);
};

#endif // MENU_CONTROLLER_H
