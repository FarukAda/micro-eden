#include <MenuController.h>

MenuController::MenuController() {}

bool MenuController::initialize(MicroEdenComm *comm)
{
    Config_Init();
    LCD_Init();
    LCD_SetBacklight(255);
    Paint_NewImage(LCD_WIDTH, LCD_HEIGHT, ROTATE_0, WHITE);
    delay(1000);

    this->comm = comm;
    reset();
    current = static_cast<uint8_t>(Menus::Screen::Start);

    drawStart();
    delay(1000);

    return true;
}

void MenuController::update(uint8_t gesture)
{
    switch (current)
    {
    case static_cast<uint8_t>(Menus::Screen::Start):
        if (gesture == LONG_PRESS)
        {
            current = static_cast<uint8_t>(Menus::Screen::ConfigGermination);
            drawConfig(current, current - 1);
        }
        break;

    case static_cast<uint8_t>(Menus::Screen::ConfigGermination):
        handleConfig(gesture);
        break;

    case static_cast<uint8_t>(Menus::Screen::ConfigSeedling):
        handleConfig(gesture);
        break;

    case static_cast<uint8_t>(Menus::Screen::ConfigVegetative):
        handleConfig(gesture);
        break;

    case static_cast<uint8_t>(Menus::Screen::ConfigPreFlowering):
        handleConfig(gesture);
        break;

    case static_cast<uint8_t>(Menus::Screen::ConfigFlowering):
        handleConfig(gesture);
        break;

    case static_cast<uint8_t>(Menus::Screen::ConfigConfirm):
        handleConfirmSchedule(gesture);
        break;

    case static_cast<uint8_t>(Menus::Screen::Main):
        handleMain(gesture);
        break;

    case static_cast<uint8_t>(Menus::Screen::MainStop):
        handleMainStop(gesture);
        break;

    case static_cast<uint8_t>(Menus::Screen::MainPause):
        handleMainPause(gesture);
        break;

    case static_cast<uint8_t>(Menus::Screen::MainUpdate):
        handleMainUpdate(gesture);
        break;

    case static_cast<uint8_t>(Menus::Screen::MainProgress):
        handleMainProgress(gesture);
        break;

    case static_cast<uint8_t>(Menus::Screen::MainLight):
        handleMainLight(gesture);
        break;

    case static_cast<uint8_t>(Menus::Screen::MainCooling):
        handleMainCooling(gesture);
        break;

    case static_cast<uint8_t>(Menus::Screen::MainAirflow):
        handleMainAirflow(gesture);
        break;

    case static_cast<uint8_t>(Menus::Screen::UpdateScheduleGermination):
        handleUpdate(gesture);
        break;

    case static_cast<uint8_t>(Menus::Screen::UpdateScheduleSeedling):
        handleUpdate(gesture);
        break;

    case static_cast<uint8_t>(Menus::Screen::UpdateScheduleVegetative):
        handleUpdate(gesture);
        break;

    case static_cast<uint8_t>(Menus::Screen::UpdateSchedulePreFlowering):
        handleUpdate(gesture);
        break;

    case static_cast<uint8_t>(Menus::Screen::UpdateScheduleFlowering):
        handleUpdate(gesture);
        break;

    case static_cast<uint8_t>(Menus::Screen::UpdateScheduleConfirm):
        handleUpdateConfirm(gesture);
        break;

    case static_cast<uint8_t>(Menus::Screen::UpdateProgress):
        handleUpdateProgress(gesture);
        break;

    case static_cast<uint8_t>(Menus::Screen::UpdateProgressConfirm):
        handleUpdateProgressConfirm(gesture);
        break;

    case static_cast<uint8_t>(Menus::Screen::UpdateLight):
        handleUpdateLight(gesture);
        break;

    case static_cast<uint8_t>(Menus::Screen::UpdateLightConfirm):
        handleUpdateLightConfirm(gesture);
        break;

    case static_cast<uint8_t>(Menus::Screen::UpdateCooling):
        handleUpdateCooling(gesture);
        break;

    case static_cast<uint8_t>(Menus::Screen::UpdateCoolingConfirm):
        handleUpdateCoolingConfirm(gesture);
        break;

    case static_cast<uint8_t>(Menus::Screen::UpdateAirflow):
        handleUpdateAirflow(gesture);
        break;

    case static_cast<uint8_t>(Menus::Screen::UpdateAirflowConfirm):
        handleUpdateAirflowConfirm(gesture);
        break;

    default:
        break;
    }
}

/* Input handling functions */
void MenuController::handleConfig(uint8_t gesture)
{
    switch (gesture)
    {
    case Down:
        selection[current - 1] = (selection[current - 1] + 1) % 3;
        drawConfig(current, current - 1);
        break;

    case UP:
        if (selection[current - 1] == 0) {
            selection[current - 1] = 2;
        } else {
            selection[current - 1] -= 1;
        }
        drawConfig(current, current - 1);
        break;

    case LEFT:
        current++;
        if (current < static_cast<uint8_t>(Menus::Screen::ConfigConfirm))
        {
            drawConfig(current, current - 1);
        }
        else if (current == static_cast<uint8_t>(Menus::Screen::ConfigConfirm))
        {
            drawConfigConfirm();
        }
        break;

    case RIGHT:
        if (current > static_cast<uint8_t>(Menus::Screen::ConfigGermination))
        {
            current--;
            drawConfig(current, current - 1);
        }
        else
        {
            current = static_cast<uint8_t>(Menus::Screen::Start);
            reset();
            drawStart();
        }
        break;
    }
}

void MenuController::handleUpdate(uint8_t gesture)
{
    const uint8_t stageIdx = current - 15;
    const uint8_t indicatorIdx = current - 14;

    switch (gesture)
    {
    case Down:
        selection[stageIdx] += 1;
        drawConfig(indicatorIdx, stageIdx, String(selection[stageIdx]).c_str());
        break;

    case UP:
        if (selection[stageIdx] > 0)
        {
            selection[stageIdx] -= 1;
        }
        drawConfig(indicatorIdx, stageIdx, String(selection[stageIdx]).c_str());
        break;

    case LEFT:
        current++;
        if (current < static_cast<uint8_t>(Menus::Screen::UpdateScheduleConfirm))
        {
            drawConfig(indicatorIdx, stageIdx, String(selection[stageIdx]).c_str());
        }
        else if (current == static_cast<uint8_t>(Menus::Screen::UpdateScheduleConfirm))
        {
            drawConfigConfirm();
        }
        break;

    case RIGHT:
        if (current > static_cast<uint8_t>(Menus::Screen::UpdateScheduleGermination))
        {
            current--;
            drawConfig(indicatorIdx, stageIdx, String(selection[stageIdx]).c_str());
        }
        else
        {
            current = static_cast<uint8_t>(Menus::Screen::Main);
            drawMain();
        }
        break;
    }
}

void MenuController::handleConfirmSchedule(uint8_t gesture)
{
    switch (gesture)
    {
    case LONG_PRESS:
        this->running = true;
        this->current = static_cast<uint8_t>(Menus::Screen::Main);
        this->stageDurations[0] = MEStages::getDurations(MEStages::Stage::Germination)[selection[0]];
        this->stageDurations[1] = MEStages::getDurations(MEStages::Stage::Seedling)[selection[1]];
        this->stageDurations[2] = MEStages::getDurations(MEStages::Stage::Vegetative)[selection[2]];
        this->stageDurations[3] = MEStages::getDurations(MEStages::Stage::PreFlowering)[selection[3]];
        this->stageDurations[4] = MEStages::getDurations(MEStages::Stage::Flowering)[selection[4]];
        this->duration = stageDurations[0];
        this->totalDuration = stageDurations[0] + stageDurations[1] + stageDurations[2] + stageDurations[3] + stageDurations[4];

        MEMessage msg;
        msg.version = 1;
        msg.sender = static_cast<uint8_t>(MEDevices::Device::InputController);
        msg.domain = static_cast<uint8_t>(MEDomain::Schedule);
        msg.type = static_cast<uint8_t>(MEScheduleType::Start);

        msg.payload[0] = static_cast<uint8_t>(selection[0]);
        msg.payload[1] = static_cast<uint8_t>(selection[1]);
        msg.payload[2] = static_cast<uint8_t>(selection[2]);
        msg.payload[3] = static_cast<uint8_t>(selection[3]);
        msg.payload[4] = static_cast<uint8_t>(selection[4]);
        msg.size =5;
        
        comm->sendMessage(MEDevices::getMacBytes(MEDevices::Device::MainController), msg);
        
        drawMain();
        break;

    case RIGHT:
        current = static_cast<uint8_t>(Menus::Screen::ConfigFlowering);
        drawConfig(current, static_cast<uint8_t>(MEStages::Stage::Flowering));
        break;
    }
};

void MenuController::handleUpdateConfirm(uint8_t gesture)
{
    switch (gesture)
    {
    case LONG_PRESS:
        this->current = static_cast<uint8_t>(Menus::Screen::Main);
        this->stageDurations[0] = selection[0];
        this->stageDurations[1] = selection[1];
        this->stageDurations[2] = selection[2];
        this->stageDurations[3] = selection[3];
        this->stageDurations[4] = selection[4];
        this->duration = stageDurations[0];
        this->totalDuration = stageDurations[0] + stageDurations[1] + stageDurations[2] + stageDurations[3] + stageDurations[4];

        MEMessage msg;
        msg.version = 1;
        msg.sender = static_cast<uint8_t>(MEDevices::Device::InputController);
        msg.domain = MEDomain::Schedule;
        msg.type = MEScheduleType::Update;
        msg.payload[0] = selection[0];
        msg.payload[1] = selection[1];
        msg.payload[2] = selection[2];
        msg.payload[3] = selection[3];
        msg.payload[4] = selection[4];
        msg.size = MEStages::count();
        comm->sendMessage(MEDevices::getMacBytes(MEDevices::Device::MainController), msg);
        drawMain();
        break;

    case RIGHT:
        current = static_cast<uint8_t>(Menus::Screen::UpdateScheduleFlowering);
        drawConfig(current - 14, current - 15, String(selection[current - 15]).c_str());
        break;
    }
};

void MenuController::handleMain(uint8_t gesture)
{
    switch (gesture)
    {
    case UP:
        current = static_cast<uint8_t>(Menus::Screen::MainProgress);
        drawToggle("Progress", (String(progress) + "/" + String(duration)).c_str(), "Update", YELLOW);
        break;

    case Down:
        current = static_cast<uint8_t>(Menus::Screen::MainPause);
        drawToggle("Pauze/Resume", paused ? "Resume" : "Pauze", "Toggle", YELLOW, paused ? GREEN : RED);
        break;

    case LEFT:
        current = static_cast<uint8_t>(Menus::Screen::MainLight);
        drawToggle(
            "Lighting",
            (String(light == 0 ? "Off" : "On") + " " + String(lightOverwrite == MEOverwriteType::Clear ? "Auto" : "Manual")).c_str(),
            "Change",
            YELLOW,
            lightOverwrite == MEOverwriteType::Clear ? GREEN : YELLOW);
        break;
    }
}

void MenuController::handleMainProgress(uint8_t gesture)
{
    switch (gesture)
    {
    case UP:
        current = static_cast<uint8_t>(Menus::Screen::MainUpdate);
        drawToggle(
            "Schedule",
            (String(stageDurations[0]) + " " + String(stageDurations[1]) + " " + String(stageDurations[2]) + " " + String(stageDurations[3]) + " " + String(stageDurations[4])).c_str(),
            "Update",
            YELLOW);
        break;

    case LONG_PRESS:
        current = static_cast<uint8_t>(Menus::Screen::UpdateProgress);
        tempProgress = progress;
        drawUpdateProgress();
        break;

    case Down:
        current = static_cast<uint8_t>(Menus::Screen::Main);
        drawMain();
        break;
    }
}

void MenuController::handleMainUpdate(uint8_t gesture)
{
    switch (gesture)
    {
    case LONG_PRESS:
        current = static_cast<uint8_t>(Menus::Screen::UpdateScheduleGermination);
        drawConfig(current - 14, current - 15, String(selection[current - 15]).c_str());
        break;

    case Down:
        current = static_cast<uint8_t>(Menus::Screen::MainProgress);
        drawToggle("Progress", (String(progress) + "/" + String(duration)).c_str(), "Update", YELLOW);
        break;
    }
}

void MenuController::handleMainPause(uint8_t gesture)
{
    switch (gesture)
    {
    case UP:
        current = static_cast<uint8_t>(Menus::Screen::Main);
        drawMain();
        break;

    case LONG_PRESS:
        paused = !paused;
        MEMessage msg;
        msg.version = 1;
        msg.sender = static_cast<uint8_t>(MEDevices::Device::InputController);
        msg.domain = MEDomain::Schedule;
        msg.type = paused ? MEScheduleType::Pauze : MEScheduleType::Resume;
        msg.size = 0;
        comm->sendMessage(MEDevices::getMacBytes(MEDevices::Device::MainController), msg);
        drawToggle("Pauze/Resume", paused ? "Resume" : "Pauze", "Toggle", YELLOW, paused ? GREEN : RED);
        break;

    case Down:
        current = static_cast<uint8_t>(Menus::Screen::MainStop);
        drawToggle("Stop", "Running", "Stop", RED, GREEN);
        break;
    }
}

void MenuController::handleMainStop(uint8_t gesture)
{
    switch (gesture)
    {
    case UP:
        current = static_cast<uint8_t>(Menus::Screen::MainPause);
        drawToggle("Pauze/Resume", paused ? "Resume" : "Pauze", "Toggle", YELLOW, paused ? GREEN : RED);
        break;

    case LONG_PRESS:
        MEMessage msg;
        msg.version = 1;
        msg.sender = static_cast<uint8_t>(MEDevices::Device::InputController);
        msg.domain = MEDomain::Schedule;
        msg.type = MEScheduleType::Stop;
        msg.size = 0;
        comm->sendMessage(MEDevices::getMacBytes(MEDevices::Device::MainController), msg);
        reset();
        current = static_cast<uint8_t>(Menus::Screen::Start);
        drawStart();
        break;
    }
}

void MenuController::handleMainLight(uint8_t gesture)
{
    switch (gesture)
    {
    case LONG_PRESS:
        current = static_cast<uint8_t>(Menus::Screen::UpdateLight);
        drawSwitch("Set Lighting", lightOverwrite, YELLOW);
        tempLightOverwrite = lightOverwrite;
        break;

    case LEFT:
        current = static_cast<uint8_t>(Menus::Screen::MainCooling);
        drawToggle(
            "Cooling",
            (String(cooling) + " " + String(coolingOverwrite == MEOverwriteType::Clear ? "Auto" : "Manual")).c_str(),
            "Change",
            YELLOW,
            coolingOverwrite == MEOverwriteType::Clear ? GREEN : YELLOW);
        break;

    case RIGHT:
        current = static_cast<uint8_t>(Menus::Screen::Main);
        drawMain();
        break;
    }
}

void MenuController::handleMainCooling(uint8_t gesture)
{
    switch (gesture)
    {
    case LONG_PRESS: {
        current = static_cast<uint8_t>(Menus::Screen::UpdateCooling);
        tempCoolingOverwrite = coolingOverwrite;
        tempCoolingLevelOverwrite = coolingLevelOverwrite;
        String tempCoolingState = (tempCoolingOverwrite == MEOverwriteType::On)
                                      ? String(tempCoolingLevelOverwrite)
                                      : String(tempCoolingOverwrite == MEOverwriteType::Clear ? "Auto" : "Off");    
        drawValue("Set Cooling", tempCoolingState.c_str(), YELLOW, coolingOverwrite == MEOverwriteType::Clear ? GREEN : YELLOW);
        break;
    }

    case LEFT:
        current = static_cast<uint8_t>(Menus::Screen::MainAirflow);
        drawToggle(
            "Airflow",
            (String(airflow) + " " + String(airflowOverwrite == MEOverwriteType::Clear ? "Auto" : "Manual")).c_str(),
            "Change", YELLOW,
            airflowOverwrite == MEOverwriteType::Clear ? GREEN : YELLOW);
        break;

    case RIGHT:
        current = static_cast<uint8_t>(Menus::Screen::MainLight);
        drawToggle(
            "Lighting",
            (String(light == 0 ? "Off" : "On") + " " + String(lightOverwrite == MEOverwriteType::Clear ? "Auto" : "Manual")).c_str(),
            "Change", YELLOW,
            lightOverwrite == MEOverwriteType::Clear ? GREEN : YELLOW);
        break;
    }
}

void MenuController::handleMainAirflow(uint8_t gesture)
{
    switch (gesture)
    {
    case LONG_PRESS: {
        current = static_cast<uint8_t>(Menus::Screen::UpdateAirflow);
        tempAirflowOverwrite = airflowOverwrite;
        tempAirflowLevelOverwrite = airflowLevelOverwrite;
        String tempAirflowState = (tempAirflowOverwrite == MEOverwriteType::On)
                                      ? String(tempAirflowLevelOverwrite)
                                      : String(tempAirflowOverwrite == MEOverwriteType::Clear ? "Auto" : "Off");
        drawValue(
            "Set Airflow",
            tempAirflowState.c_str(),
            YELLOW,
            airflowOverwrite == MEOverwriteType::Clear ? GREEN : YELLOW);
        break;
    }

    case RIGHT:
        current = static_cast<uint8_t>(Menus::Screen::MainCooling);
        drawToggle(
            "Cooling",
            (String(cooling) + " " + String(coolingOverwrite == MEOverwriteType::Clear ? "Auto" : "Manual")).c_str(),
            "Change",
            YELLOW,
            coolingOverwrite == MEOverwriteType::Clear ? GREEN : YELLOW);
        break;
    }
}

void MenuController::handleUpdateProgress(uint8_t gesture)
{
    switch (gesture)
    {
        case Down:
            if (tempProgress < duration) {
                tempProgress++;
                drawUpdateProgress();
            }
        break;

        case UP:
            if (tempProgress > 0) {
                tempProgress--;
                drawUpdateProgress();
            }
        break;

        case LONG_PRESS:
            current = static_cast<uint8_t>(Menus::Screen::UpdateProgressConfirm);
            drawUpdateProgressConfirm();
        break;

        case RIGHT:
            current = static_cast<uint8_t>(Menus::Screen::MainProgress);
            drawToggle("Progress", (String(progress) + "/" + String(duration)).c_str(), "Update", YELLOW);
        break;
    }
}

void MenuController::handleUpdateProgressConfirm(uint8_t gesture)
{
    switch (gesture)
    {
        case LONG_PRESS:
            totalProgress = totalProgress - progress + tempProgress;
            progress = tempProgress;
            MEMessage msg;
            msg.version = 1;
            msg.sender = static_cast<uint8_t>(MEDevices::Device::InputController);
            msg.domain = MEDomain::Schedule;
            msg.type = MEScheduleType::UpdateProgress;
            msg.payload[0] = progress;
            msg.size = 1;
            comm->sendMessage(MEDevices::getMacBytes(MEDevices::Device::MainController), msg);
            current = static_cast<uint8_t>(Menus::Screen::Main);
            drawMain();
        break;

        case RIGHT:
            current = static_cast<uint8_t>(Menus::Screen::UpdateProgress);
            drawUpdateProgress();
        break;
    }
}

void MenuController::handleUpdateLight(uint8_t gesture)
{
    switch (gesture)
    {
        case Down:
            tempLightOverwrite = (tempLightOverwrite + 1) % 3;
            drawSwitch("Set Lighting", tempLightOverwrite, YELLOW);
        break;

        case UP:
            tempLightOverwrite = (tempLightOverwrite - 1 + 3) % 3;
            drawSwitch("Set Lighting", tempLightOverwrite, YELLOW);
        break;

        case LONG_PRESS:
            current = static_cast<uint8_t>(Menus::Screen::UpdateLightConfirm);
            drawUpdateLightConfirm();
        break;

        case RIGHT:
            current = static_cast<uint8_t>(Menus::Screen::UpdateLight);
            drawSwitch("Lighting", lightOverwrite, YELLOW);
        break;
    }
}

void MenuController::handleUpdateLightConfirm(uint8_t gesture)
{
    switch (gesture)
    {
        case LONG_PRESS:
            lightOverwrite = tempLightOverwrite;
            MEMessage msg;
            msg.version = 1;
            msg.sender = static_cast<uint8_t>(MEDevices::Device::InputController);
            msg.domain = MEDomain::Light;
            msg.type = lightOverwrite;
            comm->sendMessage(MEDevices::getMacBytes(MEDevices::Device::MainController), msg);
            current = static_cast<uint8_t>(Menus::Screen::Main);
            drawMain();
        break;

        case RIGHT:
            current = static_cast<uint8_t>(Menus::Screen::UpdateLight);
            drawSwitch("Set Lighting", tempLightOverwrite, YELLOW);
        break;
    }
}

void MenuController::handleUpdateCooling(uint8_t gesture)
{
    switch (gesture)
    {
        case Down: {
            tempCoolingLevelOverwrite += 10;
            if(tempCoolingLevelOverwrite > 100) {
                tempCoolingLevelOverwrite = 0;
                tempCoolingOverwrite = MEOverwriteType::Clear;
            } else if (tempCoolingLevelOverwrite > 0) {
                tempCoolingOverwrite = MEOverwriteType::On;
            } else {
                tempCoolingOverwrite = MEOverwriteType::Off;
            }
            String state = (tempCoolingOverwrite == MEOverwriteType::On)
                               ? String(tempCoolingLevelOverwrite)
                               : String(tempCoolingOverwrite == MEOverwriteType::Off ? "Off" : "Auto");
            drawValue("Set Cooling", state.c_str(), YELLOW, tempCoolingOverwrite == MEOverwriteType::Clear ? GREEN : YELLOW);
            break;
        }

        case UP: {
            if( tempCoolingLevelOverwrite != 0) {
                tempCoolingLevelOverwrite -= 10;
            }
            
            if (tempCoolingLevelOverwrite > 0) {
                tempCoolingOverwrite = MEOverwriteType::On;
            }

            if (tempCoolingLevelOverwrite == 0) {
                tempCoolingOverwrite = MEOverwriteType::Off;
            }
            String state = (tempCoolingOverwrite == MEOverwriteType::On)
                               ? String(tempCoolingLevelOverwrite)
                               : String(tempCoolingOverwrite == MEOverwriteType::Off ? "Off" : "Auto");
            drawValue("Set Cooling", state.c_str(), YELLOW, tempCoolingOverwrite == MEOverwriteType::Clear ? GREEN : YELLOW);
            break;
        }

        case LONG_PRESS:
            current = static_cast<uint8_t>(Menus::Screen::UpdateCoolingConfirm);
            drawUpdateCoolingConfirm();
        break;

        case RIGHT: {
            current = static_cast<uint8_t>(Menus::Screen::UpdateCooling);
            tempCoolingOverwrite = coolingOverwrite;
            tempCoolingLevelOverwrite = coolingLevelOverwrite;
            String tempCoolingState = (tempCoolingOverwrite == MEOverwriteType::On)
                                          ? String(tempCoolingLevelOverwrite)
                                          : String(tempCoolingOverwrite == MEOverwriteType::Clear ? "Auto" : "Off");
            drawValue("Set Cooling", tempCoolingState.c_str(), YELLOW, coolingOverwrite == MEOverwriteType::Clear ? GREEN : YELLOW);
            break;
        }
    }
}

void MenuController::handleUpdateCoolingConfirm(uint8_t gesture)
{
    switch (gesture)
    {
        case LONG_PRESS:
            coolingOverwrite = tempCoolingOverwrite;
            coolingLevelOverwrite = tempCoolingLevelOverwrite;

            MEMessage msg;
            msg.version = 1;
            msg.sender = static_cast<uint8_t>(MEDevices::Device::InputController);
            msg.domain = MEDomain::Cooling;
            msg.type = coolingOverwrite;
            msg.payload[0] = coolingLevelOverwrite;
            msg.size = 1;
            comm->sendMessage(MEDevices::getMacBytes(MEDevices::Device::MainController), msg);
            current = static_cast<uint8_t>(Menus::Screen::Main);
            drawMain();
        break;

        case RIGHT:
            current = static_cast<uint8_t>(Menus::Screen::UpdateCooling);
            drawValue("Set Cooling", String(coolingLevelOverwrite).c_str(), YELLOW, coolingOverwrite == MEOverwriteType::Clear ? GREEN : YELLOW);
        break;
    }
}

void MenuController::handleUpdateAirflow(uint8_t gesture)
{
    switch (gesture)
    {
        case Down: {
            tempAirflowLevelOverwrite += 10;
            if(tempAirflowLevelOverwrite > 100) {
                tempAirflowLevelOverwrite = 0;
                tempAirflowOverwrite = MEOverwriteType::Clear;
            } else if (tempAirflowLevelOverwrite > 0) {
                tempAirflowOverwrite = MEOverwriteType::On;
            } else {
                tempAirflowOverwrite = MEOverwriteType::Off;
            }
            String state = (tempAirflowOverwrite == MEOverwriteType::On)
                               ? String(tempAirflowLevelOverwrite)
                               : String(tempAirflowOverwrite == MEOverwriteType::Off ? "Off" : "Auto");
            drawValue("Set Airflow", state.c_str(), YELLOW, tempAirflowOverwrite == MEOverwriteType::Clear ? GREEN : YELLOW);
            break;
        }

        case UP: {
            if( tempAirflowLevelOverwrite != 0) {
                tempAirflowLevelOverwrite -= 10;
            }
            
            if (tempAirflowLevelOverwrite > 0) {
                tempAirflowOverwrite = MEOverwriteType::On;
            }

            if (tempAirflowLevelOverwrite == 0) {
                tempAirflowOverwrite = MEOverwriteType::Off;
            }
            String state = (tempAirflowOverwrite == MEOverwriteType::On)
                               ? String(tempAirflowLevelOverwrite)
                               : String(tempAirflowOverwrite == MEOverwriteType::Off ? "Off" : "Auto");
            drawValue("Set Airflow", state.c_str(), YELLOW, tempAirflowOverwrite == MEOverwriteType::Clear ? GREEN : YELLOW);
            break;
        }

        case LONG_PRESS:
            current = static_cast<uint8_t>(Menus::Screen::UpdateAirflowConfirm);
            drawUpdateAirflowConfirm();
        break;

        case RIGHT: {
            current = static_cast<uint8_t>(Menus::Screen::UpdateAirflow);
            tempAirflowOverwrite = airflowOverwrite;
            tempAirflowLevelOverwrite = airflowLevelOverwrite;
            String tempAirflowState = (tempAirflowOverwrite == MEOverwriteType::On)
                                          ? String(tempAirflowLevelOverwrite)
                                          : String(tempAirflowOverwrite == MEOverwriteType::Clear ? "Auto" : "Off");
            drawValue("Set Airflow", tempAirflowState.c_str(), YELLOW, airflowOverwrite == MEOverwriteType::Clear ? GREEN : YELLOW);
            break;
        }
    }
}

void MenuController::handleUpdateAirflowConfirm(uint8_t gesture)
{
    switch (gesture)
    {
        case LONG_PRESS:
            airflowOverwrite = tempAirflowOverwrite;
            airflowLevelOverwrite = tempAirflowLevelOverwrite;

            MEMessage msg;
            msg.version = 1;
            msg.sender = static_cast<uint8_t>(MEDevices::Device::InputController);
            msg.domain = MEDomain::AirFlow;
            msg.type = airflowOverwrite;
            msg.payload[0] = airflowLevelOverwrite;
            msg.size = 1;
            comm->sendMessage(MEDevices::getMacBytes(MEDevices::Device::MainController), msg);
            current = static_cast<uint8_t>(Menus::Screen::Main);
            drawMain();
        break;

        case RIGHT:
            current = static_cast<uint8_t>(Menus::Screen::UpdateAirflow);
            drawValue("Set Airflow", String(airflowLevelOverwrite).c_str(), YELLOW, airflowOverwrite == MEOverwriteType::Clear ? GREEN : YELLOW);
        break;
    }
}

/* Drawing functions */
void MenuController::drawStart()
{
    LCD_Clear(BLACK);
    drawCenteredString(60, "Micro Eden", &Font16, WHITE, WHITE);
    drawCenteredString(80, "- Controller -", &Font16, WHITE, WHITE);
    drawCenteredString(130, "Hold to Start", &Font16, GREEN, BLACK);
}

void MenuController::drawConfig(uint8_t _current, uint8_t _stage, const char *valueOverride)
{
    auto title = String(_current) + String("/5 ") + String(MEStages::name(_stage));
    auto value = valueOverride 
        ? valueOverride 
        : String(MEStages::getConditions(_stage)->durations[selection[_stage]]);

    LCD_Clear(BLACK);
    drawCenteredString(30, "Stage:", &Font16, WHITE, WHITE);
    drawCenteredString(60, title.c_str(), &Font16, WHITE, GREEN);
    drawCenteredString(90, "Select duration:", &Font16, WHITE, WHITE);
    drawCenteredString(120, value.c_str(), &Font24, WHITE, YELLOW);
    drawCenteredString(160, "swipe UP/DOWN", &Font16, GRAY, WHITE);
}

void MenuController::drawConfigConfirm()
{
    auto tempTotalDuration = MEStages::getDurations(MEStages::Stage::Germination)[selection[0]] +
                         MEStages::getDurations(MEStages::Stage::Seedling)[selection[1]] +
                         MEStages::getDurations(MEStages::Stage::Vegetative)[selection[2]] +
                         MEStages::getDurations(MEStages::Stage::PreFlowering)[selection[3]] +
                         MEStages::getDurations(MEStages::Stage::Flowering)[selection[4]];
    LCD_Clear(BLACK);
    drawCenteredString(30, "Settings:", &Font16, WHITE, GREEN);
    drawCenteredString(60, ("Germination: " + String(MEStages::getDurations(MEStages::Stage::Germination)[selection[0]])).c_str(), &Font16, WHITE, WHITE);
    drawCenteredString(80, ("Seedling: " + String(MEStages::getDurations(MEStages::Stage::Seedling)[selection[1]])).c_str(), &Font16, WHITE, WHITE);
    drawCenteredString(100, ("Vegetative: " + String(MEStages::getDurations(MEStages::Stage::Vegetative)[selection[2]])).c_str(), &Font16, WHITE, WHITE);
    drawCenteredString(120, ("Preflowering: " + String(MEStages::getDurations(MEStages::Stage::PreFlowering)[selection[3]])).c_str(), &Font16, WHITE, WHITE);
    drawCenteredString(140, ("Flowering: " + String(MEStages::getDurations(MEStages::Stage::Flowering)[selection[4]])).c_str(), &Font16, WHITE, WHITE);
    drawCenteredString(160, ("Total Days: " + String(tempTotalDuration)).c_str(), &Font16, WHITE, GREEN);
    drawCenteredString(190, "Hold to confirm", &Font16, GRAY, DARKBLUE);
}

void MenuController::drawMain()
{
    LCD_Clear(BLACK);
    drawCenteredString(20, "Stage:", &Font16, WHITE, WHITE);
    drawCenteredString(40, MEStages::name(this->stage), &Font16, WHITE, GREEN);

    Paint_DrawString_EN(23, 70, "Progress:", &Font16, WHITE, WHITE);
    Paint_DrawString_EN(130, 70, (String(this->progress) + "/" + String(this->duration)).c_str(), &Font16, WHITE, GREEN);

    Paint_DrawString_EN(55, 90, "Total:", &Font16, WHITE, WHITE);
    Paint_DrawString_EN(130, 90, (String(this->totalProgress) + "/" + String(this->totalDuration)).c_str(), &Font16, WHITE, GREEN);

    Paint_DrawString_EN(77, 110, "CO2:", &Font16, WHITE, WHITE);
    Paint_DrawString_EN(130, 110, (String(this->co2) + "ppm").c_str(), &Font16, WHITE, GREEN);

    Paint_DrawString_EN(55, 130, "Humid:", &Font16, WHITE, WHITE);
    Paint_DrawString_EN(130, 130, (String(this->humidity) + "%").c_str(), &Font16, WHITE, GREEN);

    Paint_DrawString_EN(65, 150, "Temp:", &Font16, WHITE, WHITE);
    Paint_DrawString_EN(130, 150, (String(this->temperature) + "C").c_str(), &Font16, WHITE, GREEN);

    Paint_DrawString_EN(65, 170, "Fans:", &Font16, WHITE, WHITE);
    Paint_DrawString_EN(130, 170, (String(this->cooling) + "%").c_str(), &Font16, WHITE, GREEN);

    Paint_DrawString_EN(55, 190, "Light:", &Font16, WHITE, WHITE);
    Paint_DrawString_EN(130, 190, this->light ? "On" : "Off", &Font16, WHITE, GREEN);
}

void MenuController::drawToggle(const char *label, const char *state, const char *action, int16_t label_color, int16_t state_color)
{
    LCD_Clear(BLACK);
    drawCenteredString(60, label, &Font16, WHITE, label_color);
    drawCenteredString(90, state, &Font24, WHITE, state_color);
    drawCenteredString(130, ("Hold to " + String(label)).c_str(), &Font16, GRAY, WHITE);
}

void MenuController::drawSwitch(const char *label, uint8_t state, int16_t label_color, int16_t state_color)
{
    const char *stateStr;

    switch (state)
    {
    case MEOverwriteType::Clear:
        stateStr = "Clear";
        break;

    case MEOverwriteType::On:
        stateStr = "On";
        break;

    case MEOverwriteType::Off:
        stateStr = "Off";
        break;
    }

    LCD_Clear(BLACK);
    drawCenteredString(60, label, &Font16, WHITE, label_color);
    drawCenteredString(90, stateStr, &Font24, WHITE, state_color);
    drawCenteredString(130, "swipe UP/DOWN", &Font16, GRAY, WHITE);
    drawCenteredString(160, "Hold to Confirm", &Font16, GRAY, WHITE);
    drawCenteredString(190, "Right to Cancel", &Font16, GRAY, WHITE);
}

void MenuController::drawValue(const char *label, const char *state, int16_t label_color, int16_t state_color)
{
    LCD_Clear(BLACK);
    drawCenteredString(60, label, &Font16, WHITE, label_color);
    drawCenteredString(90, state == "-1" ? "Auto" : state, &Font24, WHITE, state_color);
    drawCenteredString(130, "swipe UP/DOWN", &Font16, GRAY, WHITE);
    drawCenteredString(160, "Hold to Confirm", &Font16, GRAY, WHITE);
    drawCenteredString(190, "Right to Cancel", &Font16, GRAY, WHITE);
}

void MenuController::drawUpdateProgress() {
    LCD_Clear(BLACK);
    drawCenteredString(60, "Set Progress", &Font16, WHITE, WHITE);
    drawCenteredString(90, (String(this->tempProgress) + "/" + String(this->duration)).c_str(), &Font24, WHITE, YELLOW);
    drawCenteredString(130, "swipe UP/DOWN", &Font16, GRAY, WHITE);
    drawCenteredString(160, "Hold to Confirm", &Font16, GRAY, WHITE);
    drawCenteredString(190, "Right to Cancel", &Font16, GRAY, WHITE);
}

void MenuController::drawUpdateProgressConfirm() {
    LCD_Clear(BLACK);
    drawCenteredString(60, "Confirm Progress", &Font16, WHITE, WHITE);
    drawCenteredString(90, (String(this->tempProgress) + "/" + String(this->duration)).c_str(), &Font24, WHITE, YELLOW);
    drawCenteredString(130, "Hold to Confirm", &Font16, GRAY, WHITE);
    drawCenteredString(160, "Right to Cancel", &Font16, GRAY, WHITE);
}

void MenuController::drawUpdateLightConfirm(){
    LCD_Clear(BLACK);
    drawCenteredString(60, "Confirm Lighting", &Font16, WHITE, WHITE);
    const char *stateStr;

    switch (tempLightOverwrite)
    {
    case MEOverwriteType::Clear:
        stateStr = "Clear";
        break;

    case MEOverwriteType::On:
        stateStr = "On";
        break;

    case MEOverwriteType::Off:
        stateStr = "Off";
        break;
    }

    drawCenteredString(90, stateStr, &Font24, WHITE, YELLOW);
    drawCenteredString(130, "Hold to Confirm", &Font16, GRAY, WHITE);
    drawCenteredString(160, "Right to Cancel", &Font16, GRAY, WHITE);
}

void MenuController::drawUpdateCoolingConfirm(){
    LCD_Clear(BLACK);
    drawCenteredString(60, "Confirm Cooling", &Font16, WHITE, WHITE);
    drawCenteredString(90, (tempCoolingOverwrite == MEOverwriteType::Clear ? "Auto" : (tempCoolingOverwrite == MEOverwriteType::Off ? "Off" : String(tempCoolingLevelOverwrite).c_str())), &Font24, WHITE, YELLOW);
    drawCenteredString(130, "Hold to Confirm", &Font16, GRAY, WHITE);
    drawCenteredString(160, "Right to Cancel", &Font16, GRAY, WHITE);
}

void MenuController::drawUpdateAirflowConfirm(){
    LCD_Clear(BLACK);
    drawCenteredString(60, "Confirm Airflow", &Font16, WHITE, WHITE);
    drawCenteredString(90, (tempAirflowOverwrite == MEOverwriteType::Clear ? "Auto" : (tempAirflowOverwrite == MEOverwriteType::Off ? "Off" : String(tempAirflowLevelOverwrite).c_str())), &Font24, WHITE, YELLOW);
    drawCenteredString(130, "Hold to Confirm", &Font16, GRAY, WHITE);
    drawCenteredString(160, "Right to Cancel", &Font16, GRAY, WHITE);
}

/* Utility functions */
void MenuController::reset()
{
    this->running = false;
    this->paused = false;
    this->lightOverwrite = MEOverwriteType::Clear;
    this->coolingOverwrite = MEOverwriteType::Clear;
    this->airflowOverwrite = MEOverwriteType::Clear;
    this->coolingLevelOverwrite = 0;
    this->airflowLevelOverwrite = 0;
    for (uint8_t i = 0; i < MEStages::count(); i++)
    {
        this->stageDurations[i] = 0;
        this->selection[i] = 0;
    }
    this->stage = 0;
    this->progress = 0;
    this->duration = 0;
    this->totalDuration = 0;
    this->totalProgress = 0;
    this->light = 0;
    this->cooling = 0;
    this->airflow = 0;
    this->temperature = 0;
    this->humidity = 0;
    this->co2 = 0;

    // temporary variables for overwrites
    this->tempProgress = 0;
    this->tempLightOverwrite = MEOverwriteType::Clear;
    this->tempCoolingOverwrite = MEOverwriteType::Clear;
    this->tempAirflowOverwrite = MEOverwriteType::Clear;
    this->tempCoolingLevelOverwrite = 0;
    this->tempAirflowLevelOverwrite = 0;
}

uint16_t MenuController::getCenteredX(const char *text, sFONT *font)
{
    uint16_t textLength = strlen(text);
    uint16_t textWidth = textLength * font->Width;
    uint16_t centeredX = (LCD_WIDTH - textWidth) / 2;
    if (centeredX > LCD_WIDTH)
    {
        centeredX = 0;
    }

    return centeredX;
}

void MenuController::drawCenteredString(uint16_t y, const char *text, sFONT *font, uint16_t textColor, uint16_t bgColor)
{
    uint16_t centeredX = getCenteredX(text, font);
    Paint_DrawString_EN(centeredX, y, text, font, textColor, bgColor);
}