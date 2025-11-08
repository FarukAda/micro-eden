/*****************************************************************************
* | File      	:   Touch_Driver.h
* | Author      :   Waveshare team
* | Function    :   Hardware underlying interface
* | Info        :
*                Used to shield the underlying layers of each master 
*                and enhance portability
*----------------
* |	This version:   V1.0
* | Date        :   2022-12-02
* | Info        :   Basic version
*
******************************************************************************/
#ifndef __Touch_DRIVER_H
#define __Touch_DRIVER_H	
#include "DEV_Config.h"
#include <stdlib.h>		//itoa()
#include <stdio.h>

#define TOUCH_I2C_ADDRESS 0x15  //slave address

#define GESTUREID 0x01 //gesture code
#define None 0x00 		//no gesture
#define UP 0x01 		//slide up
#define Down 0x02 		//slide down
#define LEFT 0x03		//Swipe left
#define RIGHT 0x04		//Swipe right
#define CLICK 0x05		//click
#define DOUBLE_CLICK 0x0B//double click
#define LONG_PRESS 0x0C	//Press

#define FingerNum 0X02
#define XposH 0x03 //X coordinate high 4 digits
#define XposL 0x04 //The lower 8 bits of the X coordinate
#define YposH 0x05 //High 4 digits of Y coordinate
#define YposL 0x06 //The lower 8 bits of the Y coordinate

#define BPC0H 0xB0 //High 8 bits of BPC0 value
#define BPC0L 0xB1 //The lower 8 bits of the BPC0 value
#define BPC1H 0xB2 //The upper 8 bits of the BPC1 value
#define BPC1L 0xB3 //The lower 8 bits of the BPC1 value
#define ChipID 0xA7 //Chip model
#define ProjID 0xA8 //Project Number

#define FwVersion 0xA9 //software version number

#define MotionMask 0xEC 
#define EnConLR  0x04 //Enable continuous left and right swipe actions
#define EnConUD  0x02 //Enable continuous up and down sliding action
#define EnDClick 0x01 //Enable double-click action

#define IrqPluseWidth 0xED //The interrupt low pulse output width register of the touch IC 
#define NorScanPer 0xEE //Regular scan period register
#define MotionSlAngle 0xEF //Gesture detection sliding partition angle control register
#define LpScanRaw1H 0xF0 //Low power scan raw data register 1
#define LpScanRaw1L 0xF1 //Low power scan raw data register 1
#define LpScanRaw2H 0xF2 //Low power scan raw data register 2
#define LpScanRaw2L 0xF3 //Low power scan raw data register 2
#define LpAutoWakeTime 0xF4 //Low power automatic wake up period register
#define LpScanTH 0xF5 //Low power scanning thresholds, internal 1200mV
#define LpScanWin 0xF6 //Low power scanning window size
#define LpScanFreq 0xF7 //Low power scanning frequency, default 0x01
#define LpScanIdac 0xF8 //Low power scan current setting register
#define AutoSleepTime 0xF9 //Automatic entry into low power consumption time
#define IrqCtl 0xFA //Interrupt control register (read-only)
#define AutoReset 0xFB //Automatic reset register
#define LongPressTime 0xFC //Long press time register
#define IOCtl 0xFD //IO control register (default is 0x11)
#define DisAutoSleep 0xFE //Disable automatic sleep register

#define TOUCH_IRQ  0x01
#define TOUCH_DRAW 0x02

typedef struct _Touch_1IN28_XY{
    UBYTE mode;
    UWORD x_point;
    UWORD y_point;
    UBYTE Gesture;
} Touch_1IN28_XY;

extern Touch_1IN28_XY XY;

void Touch_INT_callback();
UBYTE Touch_1IN28_init(UBYTE mode);
void Touch_1IN28_WakeUp();
void Touch_1IN28_Set_Mode(UBYTE mode);
Touch_1IN28_XY Touch_1IN28_Get_Point();

#endif
