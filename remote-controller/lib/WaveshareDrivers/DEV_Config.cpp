/*****************************************************************************
* | File        :   DEV_Config.cpp
* | Author      :   Waveshare team
* | Function    :   Hardware underlying interface
* | Info        :   Adapted for ESP32
*----------------
* | This version:   V1.0
* | Date        :   2018-11-22
* | Info        :   Modified for ESP32 GPIO mapping

******************************************************************************/
#include "DEV_Config.h"

void GPIO_Init()
{
  pinMode(DEV_CS_PIN, OUTPUT);
  pinMode(DEV_RST_PIN, OUTPUT);
  pinMode(DEV_DC_PIN, OUTPUT);
  pinMode(DEV_BL_PIN, OUTPUT);
  pinMode(TP_RST_PIN, OUTPUT);
  analogWrite(DEV_BL_PIN, 255); // Set backlight to maximum brightness
}

void Config_Init()
{
  GPIO_Init();
  
  // Serial
  Serial.begin(115200);
  
  // SPI with ESP32 settings
  SPI.setDataMode(SPI_MODE0);  // GC9A01 typically uses MODE0
  SPI.setBitOrder(SPI_MSBFIRST);  // Use ESP32 constant
  SPI.setFrequency(40000000);  // 40MHz
  SPI.begin();

  // I2C with custom pins for ESP32
  Wire.begin(TP_SDA_PIN, TP_SCL_PIN);
  Wire.setClock(100000); // 100kHz for CST816S
}

UBYTE DEV_I2C_Read_Byte(UBYTE DevAddr, UBYTE RegAddr)
{
  UBYTE value;

  Wire.beginTransmission(DevAddr);
  Wire.write(RegAddr);
  Wire.endTransmission();

  Wire.requestFrom(DevAddr, (uint8_t)1);
  value = Wire.read();

  return value;
}

void DEV_I2C_Read_nByte(UBYTE DevAddr,UBYTE Cmd, UBYTE *data, UBYTE num)
{
  Wire.beginTransmission(DevAddr);
  Wire.write(Cmd);
  Wire.endTransmission();
  
  Wire.requestFrom(DevAddr, num);

  UBYTE i = 0;
  for(i = 0; i < num; i++) {
    data[i] = Wire.read();
  }
}

void DEV_I2C_Write_Byte(UBYTE DevAddr, UBYTE RegAddr, UBYTE value)
{
  Wire.beginTransmission(DevAddr);
  Wire.write(RegAddr);
  Wire.write(value);
  Wire.endTransmission();
}
