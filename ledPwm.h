#ifndef LED_PWM_H
#define LED_PWM_H

#include "config.h"

/* 8 路独立软件 PWM，与 config.h 中 PIN_PWM1~8 一一对应 */
#define LED_PWM_CHANNELS    8

/*
 * Timer0 重装初值（16 位模式 1，1T，系统时钟 24MHz）
 * 24MHz / 2400 计数 = 10kHz -> 中断周期 100us
 * PWM 分辨率为 100 级时，PWM 频率 = 10kHz/100 = 100Hz
 */
#define LED_PWM_T0_RELOAD   (65536UL - 2400UL)

void LedPwm_Init(void);
void LedPwm_Timer0Isr(void);

/*
 * 设置某一组灯的亮度（独立 8 路）
 * index:        0~7，对应 PIN_PWM1~PIN_PWM8 / 第 1~8 组灯
 * brightness:   0~100，0 最暗，100 最亮（内部为 100 级软件 PWM 占空比）
 * fade_ms:      从当前亮度渐变到目标亮度的时间（毫秒）；0 表示立即到位
 */
void SetLed(uint8_t index, uint8_t brightness, uint16_t fade_ms);

#endif /* LED_PWM_H */
