#ifndef __CONFIG_H__
#define __CONFIG_H__

#include <STC8H.H>  
#include <intrins.h>

// ================= 类型定义 =================
typedef unsigned char   uint8_t;
typedef unsigned int    uint16_t;
typedef unsigned long   uint32_t;
typedef int             int16_t;
typedef long            int32_t;

// ================= 硬件定义 =================
// 1. 灯带信号脚修改为 P1.3
sbit PIN_PWM1 = P1 ^ 1;
sbit PIN_PWM2 = P1 ^ 2;
sbit PIN_PWM3 = P1 ^ 3;
sbit PIN_PWM4 = P1 ^ 4;
sbit PIN_PWM5 = P1 ^ 5;
sbit PIN_PWM6 = P3 ^ 3;
sbit PIN_PWM7 = P3 ^ 4;
sbit PIN_PWM8 = P1 ^ 0;
sbit PIN_TOUCH_IO     = P3 ^ 6;
sbit PIN_DOOR_SIG_MCU = P3 ^ 7;
sbit PIN_POWER_CHECK_AD = P3 ^ 5;

// ================= 参数定义 =================
#define LED_COUNT       24         
#define SYS_CLOCK_HZ    24000000UL 

#endif