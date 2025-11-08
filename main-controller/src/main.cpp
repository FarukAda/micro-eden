#include <Arduino.h>
#include <esp_task_wdt.h>
#include <Preferences.h>
#include <MicroEdenLib.h>
#include <MicroEdenComm.h>
#include <MicroEdenStages.h>
#include <I2cController.h>
#include <DisplayController.h>
#include <RtcController.h>
#include <FanController.h>
#include <ClimateController.h>
#include "ScheduleController.h"

// Watchdog timeout (30 seconds to accommodate slow I2C operations)
#define WDT_TIMEOUT 30

// Function declarations
void startUpSuccessStatus(u_int8_t height, const char * service);
void startUpFailedStatus(u_int8_t height, const char * service);
void configureRtcTime();
void climateUpdate();
void coolingUpdate();
void airflowUpdate();
void handleScheduleMessage(const MEMessage *msg);
void handleLightMessage(const MEMessage *msg);
void handleCoolingMessage(const MEMessage *msg);
void handleAirFlowMessage(const MEMessage *msg);
void sendRelayMessage(uint8_t domain, uint8_t actionType);
void sendControllerMetrics();
void saveScheduleState();
void restoreScheduleState();

// I2C pins
const int SDA_PIN = 8;
const int SCL_PIN = 9;

// Fan pins
const int FAN_PINS[] = {10, 11};
const int NUM_FAN_GROUPS = 2;

// Time settings fields order in RtcTime: seconds, minutes, hours, day_of_week(1=Mon..7=Sun), day, month, year
// Desired human-readable: 2025-01-01 00:00:00 Wed(=3) -> initialize accordingly
RtcTime setTime = {0, 0, 0, 3, 1, 1, 2025};
const bool FORCE_SET_TIME = false;

// Controllers (static instances to avoid heap fragmentation)
MicroEdenComm commObj;
MicroEdenComm *comm = &commObj;
I2cController i2c;
DisplayController displayObj(&i2c);
DisplayController *display = &displayObj;
RtcController rtcObj(&i2c);
RtcController *rtc = &rtcObj;
FanController fanObj;
FanController *fan = &fanObj;
ClimateController climateObj(&i2c);
ClimateController *climate = &climateObj;
ScheduleController scheduleObj;
ScheduleController *schedule = &scheduleObj;

// Metrics
RtcTime currentTime;
uint16_t co2_ppm;    // full CO2 range
float humidity_pct;  // raw percent
float temperature_c; // raw Celsius
uint8_t light;
uint8_t coolingSpeed;
uint8_t airflowSpeed;

// Overwrites
uint8_t lightOnOverwrite = MEOverwriteType::Clear;
uint8_t coolingOnOverwrite = MEOverwriteType::Clear;
uint8_t airflowOnOverwrite = MEOverwriteType::Clear;
uint8_t coolingLevelOverwrite = 0;
uint8_t airflowLevelOverwrite = 0;

// System state
bool systemInitialized = false;

// Preferences for persistent storage
Preferences preferences;

void onMessageReceived(const uint8_t *mac, const MEMessage *msg)
{
  if (!msg)
    return;

  // Accept messages from InputController (remote) and RelayController
  bool fromRemote = comm->compareMac(mac, MEDevices::getMacBytes(MEDevices::Device::InputController));
  bool fromRelay = comm->compareMac(mac, MEDevices::getMacBytes(MEDevices::Device::RelayController));

  if (!fromRemote && !fromRelay)
    return;

  // Handle system messages from relay controller
  if (fromRelay && msg->domain == MEDomain::System)
  {
    if (msg->type == MESystemType::StatusResponse && msg->size >= 2)
    {
      uint16_t relayStates = msg->payload[0] | (msg->payload[1] << 8);
      Serial.print("Relay status received: 0x");
      Serial.println(relayStates, HEX);
      // Could store relay states for monitoring/diagnostics
    }
    return;
  }

  // Handle ACK from remote controller
  if (fromRemote && msg->domain == MEDomain::System)
  {
    if (msg->type == MESystemType::Ack)
    {
      Serial.println("ACK received from remote controller");
    }
    return;
  }

  // Handle messages from remote controller
  if (!fromRemote)
    return;

  switch (msg->domain)
  {
  case MEDomain::Schedule:
    handleScheduleMessage(msg);
    break;
  case MEDomain::Light:
    handleLightMessage(msg);
    break;
  case MEDomain::Cooling:
    handleCoolingMessage(msg);
    break;
  case MEDomain::AirFlow:
    handleAirFlowMessage(msg);
    break;
  default:
    break;
  }
}

void setup()
{
  Serial.begin(SERIAL_BAUD_RATE);
  // Wait for serial with timeout to prevent hanging
  uint32_t start = millis();
  while (!Serial && (millis() - start < 3000))
  {
    delay(10);
  }
  Serial.println();
  Serial.println("=== MicroEden Control Center Starting ===");

  // Configure watchdog timer
  Serial.println("Configuring watchdog timer...");
  esp_task_wdt_init(WDT_TIMEOUT, true);  // 30 second timeout, enable panic
  esp_task_wdt_add(NULL);                 // Add current task to watchdog
  Serial.println("Watchdog timer enabled");

  // ESP-NOW
  if (!comm->initialize(MEDevices::Device::MainController))
  {
    Serial.println("Failed to initialize ESP-NOW!");
    return;
  }
  else
  {
    comm->setMessageCallback(onMessageReceived);
    comm->addPeer(MEDevices::getMacBytes(MEDevices::Device::InputController));
    comm->addPeer(MEDevices::getMacBytes(MEDevices::Device::RelayController));
  }

  // I2C
  if (!i2c.initialize(SDA_PIN, SCL_PIN, I2C_CLOCK_SPEED))
  {
    Serial.println("Failed to initialize I2C!");
    return;
  }

  // Display
  if (!display->initialize())
  {
    Serial.println("Failed to initialize Display Controller!");
    startUpFailedStatus(0, "I2C");
    startUpFailedStatus(10, "LCD");
  } else {
    startUpSuccessStatus(0, "I2C");
    startUpSuccessStatus(10, "LCD");
  }

  // RTC
  if (!rtc->initialize())
  {
    Serial.println("Failed to initialize RTC!");
    startUpFailedStatus(20, "RTC");
  }
  else
  {
    configureRtcTime();
    startUpSuccessStatus(20, "RTC");
  }

  // Fan
  if (!fan->initialize(NUM_FAN_GROUPS, (int *)FAN_PINS))
  {
    Serial.println("Failed to initialize Fan Controller!");
    startUpFailedStatus(30, "FAN");
  } else {
    startUpSuccessStatus(30, "FAN");
  }

  // Climate
  if (!climate->initialize())
  {
    Serial.println("Failed to initialize Climate Controller!");
    startUpFailedStatus(40, "CLI");
  } else {
    startUpSuccessStatus(40, "CLI");
  }

  // Restore saved schedule state
  restoreScheduleState();

  Serial.println("=== System Initialization Complete ===");
  systemInitialized = true;
}

void loop()
{
  // Reset watchdog timer to prevent automatic reboot
  esp_task_wdt_reset();

  if (!systemInitialized)
  {
    delay(1000);
    return;
  }

  static uint32_t lastTick = 0;
  static uint32_t lastSave = 0;
  uint32_t now = millis();

  if (now - lastTick >= 1000)
  { // 1s periodic
    lastTick = now;
    currentTime = rtc->getTime();
    if (schedule->currentSchedule.running && !schedule->currentSchedule.paused)
    {
      schedule->progressSchedule(currentTime);
      climateUpdate();
      sendControllerMetrics();
    }
  }

  // Save schedule state every 5 minutes if running
  if (now - lastSave >= 300000)  // 5 minutes
  {
    lastSave = now;
    if (schedule->currentSchedule.running)
    {
      saveScheduleState();
    }
  }
}

void startUpSuccessStatus(u_int8_t height, const char * service) {
  String statusMessage = "Service " + String(service) + ": UP";
  display->drawString(0, height, statusMessage.c_str());
  display->update();
};

void startUpFailedStatus(u_int8_t height, const char * service) {
  String statusMessage = "Service " + String(service) + ": DOWN";
  display->drawString(0, height, statusMessage.c_str());
  display->update();
};

void configureRtcTime()
{
  if (FORCE_SET_TIME)
  {
    if (rtc->setTime(setTime))
    {
      Serial.println("RTC time set successfully");
    }
  }

  rtc->printTime();
  rtc->printDate();
}

void climateUpdate()
{
  ClimateData data = climate->readSensorData();
  if (data.valid)
  {
    temperature_c = data.temperature;
    humidity_pct = data.humidity;
    // CO2 may exceed 65535? SCD30 typical max 40000; if so clamp to uint16_t
    co2_ppm = (data.co2 > 65535.0f) ? 65535 : (uint16_t)data.co2;
  }

  bool isLightTime = schedule->isLightTime(currentTime);
  light = isLightTime ? 1 : 0;
  if (lightOnOverwrite == MEOverwriteType::On)
    light = 1;
  else if (lightOnOverwrite == MEOverwriteType::Off)
    light = 0;

  // Always update cooling / airflow (independent of light time)
  coolingUpdate();
  airflowUpdate();

  static uint8_t lastLightSent = 255; // invalid initial
  if (light != lastLightSent)
  {
    lastLightSent = light;
    MEMessage msg{};
    msg.version = 1;
    msg.sender = static_cast<uint8_t>(MEDevices::Device::MainController);
    msg.domain = MEDomain::Light;
    msg.type = light ? MEActionType::TurnOn : MEActionType::TurnOff;
    msg.size = 0;
    comm->sendMessage(MEDevices::getMacBytes(MEDevices::Device::RelayController), msg);
  }
}

void coolingUpdate()
{
  switch (coolingOnOverwrite)
  {
  case MEOverwriteType::On:
    coolingSpeed = coolingLevelOverwrite;
    break;
  case MEOverwriteType::Off:
    coolingSpeed = 0;
    break; // true off
  case MEOverwriteType::Clear:
    if (temperature_c > schedule->currentSchedule.maxTempC)
      coolingSpeed = FAN_SPEED_HIGH;
    else if (temperature_c < schedule->currentSchedule.minTempC)
      coolingSpeed = 0; // Turn off cooling when too cold
    else
      coolingSpeed = FAN_SPEED_MEDIUM;
    break;
  }
  fan->setSpeedGroup1(coolingSpeed);
}

void airflowUpdate()
{
  switch (airflowOnOverwrite)
  {
  case MEOverwriteType::On:
    airflowSpeed = airflowLevelOverwrite;
    break;
  case MEOverwriteType::Off:
    airflowSpeed = 0;
    break; // true off
  case MEOverwriteType::Clear:
    if (humidity_pct > schedule->currentSchedule.maxHumidity)
      airflowSpeed = FAN_SPEED_HIGH;
    else if (humidity_pct < schedule->currentSchedule.minHumidity)
      airflowSpeed = 0; // Turn off airflow when humidity too low
    else
      airflowSpeed = FAN_SPEED_MEDIUM;
    break;
  }
  fan->setSpeedGroup2(airflowSpeed);
}

void handleScheduleMessage(const MEMessage *msg)
{
  switch (msg->type)
  {
  case MEScheduleType::Start:
  {
    if (msg->size >= 5)
    {
      ScheduleInput input{msg->payload[0], msg->payload[1], msg->payload[2], msg->payload[3], msg->payload[4]};
      schedule->start(rtc->getTime(), input);
      sendRelayMessage(MEDomain::Schedule, MEScheduleType::Start);
    }
  }
  break;

  case MEScheduleType::Stop:
    schedule->stop();
    // Clear saved schedule state
    preferences.begin("schedule", false);
    preferences.clear();
    preferences.end();
    sendRelayMessage(MEDomain::Schedule, MEScheduleType::Stop);
    break;

  case MEScheduleType::Pauze:
    schedule->pause();
    sendRelayMessage(MEDomain::Schedule, MEScheduleType::Pauze);
    break;

  case MEScheduleType::Resume:
    schedule->resume();
    sendRelayMessage(MEDomain::Schedule, MEScheduleType::Resume);
    break;

  case MEScheduleType::Update:
    if (msg->size >= 5)
    {
      ScheduleInput input{msg->payload[0], msg->payload[1], msg->payload[2], msg->payload[3], msg->payload[4]};
      schedule->update(input);
    }
    break;

  case MEScheduleType::UpdateProgress:
    if (msg->size >= 1)
      schedule->updateProgress(msg->payload[0]);
    break;

  default:
    break;
  }
}

void handleLightMessage(const MEMessage *msg)
{
  switch (msg->type)
  {
  case MEActionType::TurnOn:
    lightOnOverwrite = MEOverwriteType::On;
    sendRelayMessage(MEDomain::Light, MEActionType::TurnOn);
    break;
  case MEActionType::TurnOff:
    lightOnOverwrite = MEOverwriteType::Off;
    sendRelayMessage(MEDomain::Light, MEActionType::TurnOff);
    break;
  case MEActionType::Toggle:
    lightOnOverwrite = MEOverwriteType::Clear;
    sendRelayMessage(MEDomain::Light, MEActionType::Toggle);
    break;

  default:
    break;
  }
}

void handleCoolingMessage(const MEMessage *msg)
{
  switch (msg->type)
  {
  case MEActionType::TurnOff:
    coolingOnOverwrite = MEOverwriteType::Off;
    sendRelayMessage(MEDomain::Cooling, MEActionType::TurnOff);
    break;
  case MEActionType::Toggle:
    coolingOnOverwrite = MEOverwriteType::Clear;
    coolingLevelOverwrite = 0;
    sendRelayMessage(MEDomain::Cooling, MEActionType::Toggle);
    break;
  case MEActionType::SetValue:
    if (msg->size >= 1)
    {
      uint8_t val = msg->payload[0];
      if (val > 100)
        val = 100;
      coolingOnOverwrite = MEOverwriteType::On;
      coolingLevelOverwrite = val;
    }
    break;
  }
  coolingUpdate(); // immediate application
}

void handleAirFlowMessage(const MEMessage *msg)
{
  switch (msg->type)
  {
  case MEActionType::TurnOff:
    airflowOnOverwrite = MEOverwriteType::Off;
    sendRelayMessage(MEDomain::AirFlow, MEActionType::TurnOff);
    break;
  case MEActionType::Toggle:
    airflowOnOverwrite = MEOverwriteType::Clear;
    airflowLevelOverwrite = 0;
    sendRelayMessage(MEDomain::AirFlow, MEActionType::Toggle);
    break;
  case MEActionType::SetValue:
    if (msg->size >= 1)
    {
      uint8_t val = msg->payload[0];
      if (val > 100)
        val = 100;
      airflowOnOverwrite = MEOverwriteType::On;
      airflowLevelOverwrite = val;
    }
    break;
  }
  airflowUpdate(); // immediate application
}

void sendRelayMessage(uint8_t domain, uint8_t actionType)
{
  MEMessage action{};
  action.version = 1;
  action.sender = static_cast<uint8_t>(MEDevices::Device::MainController);
  action.domain = domain;
  action.type = actionType;
  action.size = 0; // no payload
  comm->sendMessage(MEDevices::getMacBytes(MEDevices::Device::RelayController), action);
}

void sendControllerMetrics()
{
  MEMessage action{};
  action.version = 1;
  action.sender = static_cast<uint8_t>(MEDevices::Device::MainController);
  action.domain = MEDomain::System;
  action.type = MESystemType::Heartbeat;
  action.size = MetricsIdx::Count; // explicit length
  action.payload[MetricsIdx::ScheduleRunning] = schedule->currentSchedule.running ? 1 : 0;
  action.payload[MetricsIdx::Stage] = schedule->currentSchedule.stage;
  action.payload[MetricsIdx::StageProgress] = schedule->currentSchedule.progress;
  action.payload[MetricsIdx::StageDuration] = schedule->currentSchedule.duration;
  action.payload[MetricsIdx::TotalProgress] = schedule->currentSchedule.totalProgress;
  action.payload[MetricsIdx::TotalDuration] = schedule->currentSchedule.totalDuration;
  // Encode scaled values
  uint16_t t10 = (uint16_t)(temperature_c * 10.0f + 0.5f);
  uint16_t h10 = (uint16_t)(humidity_pct * 10.0f + 0.5f);
  action.payload[MetricsIdx::TemperatureCx10_L] = t10 & 0xFF;
  action.payload[MetricsIdx::TemperatureCx10_H] = t10 >> 8;
  action.payload[MetricsIdx::Humidityx10_L] = h10 & 0xFF;
  action.payload[MetricsIdx::Humidityx10_H] = h10 >> 8;
  action.payload[MetricsIdx::CO2_L] = co2_ppm & 0xFF;
  action.payload[MetricsIdx::CO2_H] = co2_ppm >> 8;
  action.payload[MetricsIdx::LightState] = light;
  action.payload[MetricsIdx::CoolingSpeed] = coolingSpeed;
  action.payload[MetricsIdx::AirflowSpeed] = airflowSpeed;
  action.payload[MetricsIdx::LightOverwrite] = lightOnOverwrite;
  action.payload[MetricsIdx::CoolingOverwrite] = coolingOnOverwrite;
  action.payload[MetricsIdx::AirflowOverwrite] = airflowOnOverwrite;
  action.payload[MetricsIdx::CoolingLevelOverwrite] = coolingLevelOverwrite;
  action.payload[MetricsIdx::AirflowLevelOverwrite] = airflowLevelOverwrite;
  comm->sendMessage(MEDevices::getMacBytes(MEDevices::Device::InputController), action);
}

void saveScheduleState()
{
  Serial.println("Saving schedule state to flash...");
  preferences.begin("schedule", false);  // Read/write mode

  // Save schedule state
  preferences.putBool("running", schedule->currentSchedule.running);
  preferences.putBool("paused", schedule->currentSchedule.paused);
  preferences.putUChar("stage", schedule->currentSchedule.stage);
  preferences.putUChar("progress", schedule->currentSchedule.progress);
  preferences.putUChar("duration", schedule->currentSchedule.duration);
  preferences.putUChar("totalProgress", schedule->currentSchedule.totalProgress);
  preferences.putUChar("totalDuration", schedule->currentSchedule.totalDuration);

  // Save stage durations
  for (uint8_t i = 0; i < 5; i++) {
    char key[16];
    snprintf(key, sizeof(key), "stageDur%d", i);
    preferences.putUChar(key, schedule->currentSchedule.stageDurations[i]);
  }

  // Save stage conditions
  preferences.putUChar("lightHours", schedule->currentSchedule.lightHours);
  preferences.putUChar("darkHours", schedule->currentSchedule.darkHours);
  preferences.putUChar("minTempC", schedule->currentSchedule.minTempC);
  preferences.putUChar("maxTempC", schedule->currentSchedule.maxTempC);
  preferences.putUChar("minHumidity", schedule->currentSchedule.minHumidity);
  preferences.putUChar("maxHumidity", schedule->currentSchedule.maxHumidity);

  // Save start time
  preferences.putUChar("startYear", schedule->currentSchedule.startDateTime.year % 100);
  preferences.putUChar("startMonth", schedule->currentSchedule.startDateTime.month);
  preferences.putUChar("startDay", schedule->currentSchedule.startDateTime.day);
  preferences.putUChar("startHour", schedule->currentSchedule.startDateTime.hours);
  preferences.putUChar("startMinute", schedule->currentSchedule.startDateTime.minutes);

  // Save last update time
  preferences.putUChar("lastYear", schedule->currentSchedule.lastUpdateDateTime.year % 100);
  preferences.putUChar("lastMonth", schedule->currentSchedule.lastUpdateDateTime.month);
  preferences.putUChar("lastDay", schedule->currentSchedule.lastUpdateDateTime.day);

  preferences.end();
  Serial.println("Schedule state saved successfully");
}

void restoreScheduleState()
{
  preferences.begin("schedule", true);  // Read-only mode

  // Check if we have saved data
  if (!preferences.getBool("running", false)) {
    preferences.end();
    Serial.println("No saved schedule state found");
    return;
  }

  Serial.println("Restoring schedule state from flash...");

  // Restore schedule state
  schedule->currentSchedule.running = preferences.getBool("running", false);
  schedule->currentSchedule.paused = preferences.getBool("paused", false);
  schedule->currentSchedule.stage = preferences.getUChar("stage", 0);
  schedule->currentSchedule.progress = preferences.getUChar("progress", 0);
  schedule->currentSchedule.duration = preferences.getUChar("duration", 0);
  schedule->currentSchedule.totalProgress = preferences.getUChar("totalProgress", 0);
  schedule->currentSchedule.totalDuration = preferences.getUChar("totalDuration", 0);

  // Restore stage durations
  for (uint8_t i = 0; i < 5; i++) {
    char key[16];
    snprintf(key, sizeof(key), "stageDur%d", i);
    schedule->currentSchedule.stageDurations[i] = preferences.getUChar(key, 0);
  }

  // Restore stage conditions
  schedule->currentSchedule.lightHours = preferences.getUChar("lightHours", 0);
  schedule->currentSchedule.darkHours = preferences.getUChar("darkHours", 0);
  schedule->currentSchedule.minTempC = preferences.getUChar("minTempC", 0);
  schedule->currentSchedule.maxTempC = preferences.getUChar("maxTempC", 0);
  schedule->currentSchedule.minHumidity = preferences.getUChar("minHumidity", 0);
  schedule->currentSchedule.maxHumidity = preferences.getUChar("maxHumidity", 0);

  // Restore start time
  schedule->currentSchedule.startDateTime.year = 2000 + preferences.getUChar("startYear", 25);
  schedule->currentSchedule.startDateTime.month = preferences.getUChar("startMonth", 1);
  schedule->currentSchedule.startDateTime.day = preferences.getUChar("startDay", 1);
  schedule->currentSchedule.startDateTime.hours = preferences.getUChar("startHour", 0);
  schedule->currentSchedule.startDateTime.minutes = preferences.getUChar("startMinute", 0);
  schedule->currentSchedule.startDateTime.seconds = 0;
  schedule->currentSchedule.startDateTime.day_of_week = 1;

  // Restore last update time
  schedule->currentSchedule.lastUpdateDateTime.year = 2000 + preferences.getUChar("lastYear", 25);
  schedule->currentSchedule.lastUpdateDateTime.month = preferences.getUChar("lastMonth", 1);
  schedule->currentSchedule.lastUpdateDateTime.day = preferences.getUChar("lastDay", 1);
  schedule->currentSchedule.lastUpdateDateTime.hours = 0;
  schedule->currentSchedule.lastUpdateDateTime.minutes = 0;
  schedule->currentSchedule.lastUpdateDateTime.seconds = 0;
  schedule->currentSchedule.lastUpdateDateTime.day_of_week = 1;

  preferences.end();

  Serial.print("Schedule restored - Stage: ");
  Serial.print(schedule->currentSchedule.stage);
  Serial.print(", Progress: ");
  Serial.print(schedule->currentSchedule.progress);
  Serial.print("/");
  Serial.print(schedule->currentSchedule.duration);
  Serial.print(" days, Total: ");
  Serial.print(schedule->currentSchedule.totalProgress);
  Serial.print("/");
  Serial.println(schedule->currentSchedule.totalDuration);
}