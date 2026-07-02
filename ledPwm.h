#ifndef LED_PWM_H
#define LED_PWM_H

#include "config.h"

/* 8 路独立软件 PWM，与 config.h 中 PIN_PWM1~8 一一对应 */
#define LED_PWM_CHANNELS    8

/* 亮度 API 为 0~1000，内部用 1000 级占空比 */
#define LED_PWM_BRIGHTNESS_MAX   1000U

/*
 * 输出亮度缩放（百分比）。
 * - 100：不缩放（默认）
 * - 50：整体亮度/电流降为原先 50%
 */
#define LED_PWM_OUTPUT_SCALE_PCT  100U

/*
 * Timer0 重装初值（16 位模式 1，1T，系统时钟 24MHz）
 * 24MHz / 240 计数 = 100kHz -> 中断周期约 10us
 * PWM 相位 0~999 共 1000 级时：PWM 周期 = 1000*10us = 10ms -> 约 100Hz
 */
#define LED_PWM_T0_RELOAD   (65536UL - 240UL)

void LedPwm_Init(void);
void LedPwm_Timer0Isr(void);    /**10us进入一次*/

/*
 * 设置某一组灯的亮度（独立 8 路）
 * index:        0~7，对应 PIN_PWM1~PIN_PWM8 / 第 1~8 组灯
 * brightness:   0~1000，0 最暗，1000 最亮（内部 1000 级软件 PWM）
 * fade_ms:      从当前亮度渐变到目标亮度的时间（毫秒）；0 表示立即到位
 */
void SetLed(uint8_t index, uint16_t brightness, uint16_t fade_ms);

#endif /* LED_PWM_H */
