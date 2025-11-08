#include <Arduino.h>
#include <MicroEdenLib.h>
#include <MicroEdenComm.h>
#include <MenuController.h>

MicroEdenComm commObj;
MicroEdenComm *comm = &commObj;
MenuController menuObj;
MenuController *menu = &menuObj;

volatile UBYTE TOUCH_FLAG = 0;
unsigned long lastHeartbeatTime = 0;
bool connectionLost = false;
const unsigned long HEARTBEAT_TIMEOUT_MS = 10000; // 10 seconds

void onMessageReceived(const uint8_t *mac, const MEMessage *msg) {
  if(!msg) return;
  if(!comm->compareMac(mac, MEDevices::getMacBytes(MEDevices::Device::MainController))) return;

  if(msg->domain == MEDomain::System) {
    if(msg->type == MESystemType::Heartbeat) {
      // Update heartbeat timestamp
      lastHeartbeatTime = millis();
      if (connectionLost) {
        connectionLost = false;
        Serial.println("Connection restored!");
      }

      menu->running = msg->payload[MetricsIdx::ScheduleRunning];
      menu->stage = msg->payload[MetricsIdx::Stage];
      menu->progress = msg->payload[MetricsIdx::StageProgress];
      menu->duration = msg->payload[MetricsIdx::StageDuration];
      menu->totalProgress = msg->payload[MetricsIdx::TotalProgress];
      menu->totalDuration = msg->payload[MetricsIdx::TotalDuration];
      uint16_t t10 = (uint16_t)msg->payload[MetricsIdx::TemperatureCx10_L] | ((uint16_t)msg->payload[MetricsIdx::TemperatureCx10_H] << 8);
      uint16_t h10 = (uint16_t)msg->payload[MetricsIdx::Humidityx10_L] | ((uint16_t)msg->payload[MetricsIdx::Humidityx10_H] << 8);
      uint16_t co2 = (uint16_t)msg->payload[MetricsIdx::CO2_L] | ((uint16_t)msg->payload[MetricsIdx::CO2_H] << 8);
      menu->temperature = t10 / 10;
      menu->humidity = h10 / 10;
      menu->co2 = co2;
      menu->light = msg->payload[MetricsIdx::LightState];
      menu->cooling = msg->payload[MetricsIdx::CoolingSpeed];
      menu->airflow = msg->payload[MetricsIdx::AirflowSpeed];
      menu->lightOverwrite = msg->payload[MetricsIdx::LightOverwrite];
      menu->coolingOverwrite = msg->payload[MetricsIdx::CoolingOverwrite];
      menu->airflowOverwrite = msg->payload[MetricsIdx::AirflowOverwrite];
      menu->coolingLevelOverwrite = msg->payload[MetricsIdx::CoolingLevelOverwrite];
      menu->airflowLevelOverwrite = msg->payload[MetricsIdx::AirflowLevelOverwrite];

      // Send ACK back to main controller (optional, for diagnostics)
      static unsigned long lastAck = 0;
      if (millis() - lastAck > 5000) {  // ACK every 5 seconds to avoid flooding
        MEMessage ack{};
        ack.version = MICROEDENLIB_VERSION;
        ack.sender = static_cast<uint8_t>(MEDevices::Device::InputController);
        ack.domain = MEDomain::System;
        ack.type = MESystemType::Ack;
        ack.size = 0;
        comm->sendMessage(MEDevices::getMacBytes(MEDevices::Device::MainController), ack);
        lastAck = millis();
      }
    }
  }
}

void setup()
{
  Serial.begin(SERIAL_BAUD_RATE);
  while (!Serial)
  {
    delay(10);
  }
  Serial.println();
  Serial.println("=== MicroEden Remote Controller Starting ===");

  // ESP-NOW with retry logic
  int espnow_retries = 0;
  const int max_retries = 3;
  while (!comm->initialize(MEDevices::Device::InputController) && espnow_retries < max_retries)
  {
    espnow_retries++;
    Serial.print("Failed to initialize ESP-NOW! Retry ");
    Serial.print(espnow_retries);
    Serial.print("/");
    Serial.println(max_retries);
    delay(1000);
  }

  if (espnow_retries >= max_retries)
  {
    Serial.println("FATAL: ESP-NOW initialization failed after retries. System halted.");
    Serial.println("Please check WiFi hardware and restart device.");
    while(true) { delay(1000); } // Halt system
  }

  comm->setMessageCallback(onMessageReceived);
  comm->addPeer(MEDevices::getMacBytes(MEDevices::Device::MainController));
  comm->addPeer(MEDevices::getMacBytes(MEDevices::Device::RelayController));

  // Menu Controller with retry logic
  int menu_retries = 0;
  while (!menu->initialize(comm) && menu_retries < max_retries)
  {
    menu_retries++;
    Serial.print("Failed to initialize Menu Controller! Retry ");
    Serial.print(menu_retries);
    Serial.print("/");
    Serial.println(max_retries);
    delay(1000);
  }

  if (menu_retries >= max_retries)
  {
    Serial.println("FATAL: Menu Controller initialization failed after retries. System halted.");
    Serial.println("Please check LCD/Touch hardware and restart device.");
    while(true) { delay(1000); } // Halt system
  }

  // Initialize touch
  Serial.println("Initializing touch...");
  Touch_1IN28_XY touchXY;
  touchXY.mode = 2;
  touchXY.x_point = 0;
  touchXY.y_point = 0;

  if (Touch_1IN28_init(touchXY.mode))
  {
    Serial.println("Touch controller initialized successfully!");
    uint8_t chipId = DEV_I2C_Read_Byte(TOUCH_I2C_ADDRESS, 0xA7);
    uint8_t fwVersion = DEV_I2C_Read_Byte(TOUCH_I2C_ADDRESS, 0xA9);
    Serial.printf("Touch chip ID: 0x%02X (should be 0xB5)\n", chipId);
    Serial.printf("Touch firmware version: 0x%02X\n", fwVersion);
    Serial.printf("Touch interrupt pin (GPIO %d) state: %d\n", TP_INT_PIN, digitalRead(TP_INT_PIN));
  }
  else
  {
    Serial.println("Touch controller initialization failed!");
  }

  // Setup touch interrupt
  pinMode(TP_INT_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(TP_INT_PIN), Touch_INT_callback, LOW);

  Serial.println("=== System Initialization Complete ===");
}

void loop()
{
  static unsigned long lastPoll = 0;
  static unsigned long lastGestureTime = 0;
  static UBYTE lastProcessedGesture = None;

  // Check for touch events via interrupt (atomic read and clear)
  UBYTE touchFlag;
  noInterrupts();
  touchFlag = TOUCH_FLAG;
  if (touchFlag == TOUCH_IRQ) {
    TOUCH_FLAG = TOUCH_DRAW;
  }
  interrupts();

  if (touchFlag == TOUCH_IRQ)
  {
    UBYTE gesture = DEV_I2C_Read_Byte(TOUCH_I2C_ADDRESS, 0x01);
    Touch_1IN28_XY touchData = Touch_1IN28_Get_Point();
    Serial.printf("INTERRUPT Touch1 - X: %d, Y: %d, Gesture: 0x%02X\n", touchData.x_point, touchData.y_point, gesture);
    if (gesture != lastProcessedGesture || (millis() - lastGestureTime > 1000))
    {
      menu->update(gesture);
      lastProcessedGesture = gesture;
      lastGestureTime = millis();
    }
  }

  // Polling the touch controller directly every 10ms
  if (millis() - lastPoll > 10)
  {
    UBYTE gesture = DEV_I2C_Read_Byte(TOUCH_I2C_ADDRESS, 0x01);

    if (gesture != None && gesture != lastProcessedGesture)
    {
      menu->update(gesture);
      lastProcessedGesture = gesture;
      lastGestureTime = millis();
    }
    else if (gesture == None)
    {
      // If no gesture is detected, reset the last processed gesture after a delay
      if (millis() - lastGestureTime > 50)
      {
        if (lastProcessedGesture != None)
        {
          lastProcessedGesture = None;
        }
      }
    }
    else
    {
      DEV_I2C_Write_Byte(TOUCH_I2C_ADDRESS, 0x01, None);
    }
    lastPoll = millis();
  }

  // Check for heartbeat timeout
  if (lastHeartbeatTime > 0 && !connectionLost)
  {
    unsigned long timeSinceHeartbeat = millis() - lastHeartbeatTime;
    if (timeSinceHeartbeat > HEARTBEAT_TIMEOUT_MS)
    {
      connectionLost = true;
      Serial.println("WARNING: Connection to MainController lost!");
      Serial.print("Last heartbeat was ");
      Serial.print(timeSinceHeartbeat / 1000);
      Serial.println(" seconds ago.");
    }
  }
}