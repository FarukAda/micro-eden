/*****************************************************************************
* | File        :   DEV_Config.h
* | Author      :   Waveshare team
* | Function    :   Hardware underlying interface
* | Info        :   Adapted for ESP32
*----------------
* | This version:   V1.0
* | Date        :   2018-11-22
* | Info        :   Modified for ESP32 GPIO mapping

******************************************************************************/
#ifndef _DEV_CONFIG_H_
#define _DEV_CONFIG_H_

#include <Arduino.h>
#include <stdint.h>
#include <stdio.h>
#include <SPI.h>
#include <Wire.h>

#define UBYTE   uint8_t
#define UWORD   uint16_t
#define UDOUBLE uint32_t

/**
 * GPIO config - ESP32 mapping (common LCD pins)
**/
#define DEV_CS_PIN  5    // GPIO 5 (CS)
#define DEV_DC_PIN  17   // GPIO 17 (DC)  
#define DEV_RST_PIN 16   // GPIO 16 (RST)
#define DEV_BL_PIN  32   // GPIO 32 (Backlight PWM)

#define TP_RST_PIN 26    // GPIO 26 (keep same - touch works)
#define TP_INT_PIN 27    // GPIO 27 (keep same - touch works)

// I2C pins for touch (keep same - touch works!)
#define TP_SDA_PIN 21    // GPIO 21
#define TP_SCL_PIN 4     // GPIO 4

/**
 * GPIO read and write
**/
#define DEV_Digital_Write(_pin, _value) digitalWrite(_pin, _value == 0? LOW:HIGH)
#define DEV_Digital_Read(_pin) digitalRead(_pin)

/**
 * SPI
**/
#define DEV_SPI_WRITE(_dat)   SPI.transfer(_dat)

/**
 * delay x ms
**/
#define DEV_Delay_ms(__xms)    delay(__xms)

/**
 * PWM_BL
**/
 #define  DEV_Set_BL(_Pin, _Value)  analogWrite(_Pin, _Value)

/*-----------------------------------------------------------------------------*/
void Config_Init();
uint8_t DEV_I2C_Read_Byte(uint8_t DevAddr, uint8_t RegAddr);
void DEV_I2C_Write_Byte(uint8_t DevAddr, uint8_t RegAddr, uint8_t value);
void DEV_I2C_Read_nByte(UBYTE DevAddr,UBYTE Cmd, UBYTE *data, UBYTE num);

#endif
