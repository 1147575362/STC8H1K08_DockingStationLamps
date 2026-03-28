#include "config.h"
#include "ledPwm.h"

// ==========================================
// 外部接口引用
// ==========================================

// #define KEY_COOLDOWN_CNT   (500U)    /* 熄灭后500ms内忽略按键,防止误触启动流水 */
// static uint16_t keyCooldown = 0U;   /* 熄灭后500ms内忽略按键,防止误触启动流水 */

/* 系统绝对时间计数器（由 ledPwm 内 Timer0 每 1ms 递增一次） */
volatile uint32_t g_SysTick = 0;

void Timer0_Isr(void) interrupt 1 {
    LedPwm_Timer0Isr(); //10us进入一次
}

// ---------------------------------------------------------
// 简易软件延时 (用于上电初期，此时定时器未启动)
// ---------------------------------------------------------
// void Delay_Soft_Ms(uint16_t ms) {
//     uint16_t i, j;
//     for(i=0; i<ms; i++) {
//         // 24MHz主频下，循环大概调整到1ms
//         for(j=0; j<2000; j++) { _nop_(); _nop_(); _nop_(); _nop_(); }
//     }
// }

void GPIO_Init(void) {
    /* PWM 引脚：推挽输出，默认低电平 */
    P1M0 |= 0x3Fu;   /* P1.0~P1.5 */
    P1M1 &= ~0x3Fu;
    P1 &= ~0x3Fu;

    P3M0 |= 0x18u;   /* P3.3、P3.4：PWM6、PWM7 */
    P3M1 &= ~0x18u;
    P3 &= ~0x18u;

    /* DOOR_SIG_MCU、TOUCH_IO、PIN_POWER_CHECK_AD：高阻输入 P3.5~P3.7 */
    P3M0 &= ~0xE0u;
    P3M1 |= 0xE0u;
    LedPwm_Init();
}

/* 单次渐变时长（毫秒）：渐亮、渐灭各 1s */
#define BREATH_FADE_MS  1000U

/*
 * 8 路同时：1s 从暗到亮 -> 1s 从亮到暗，循环。
 * 用 g_SysTick 等待每段渐变结束（与 SetLed 的 fade_ms 一致）。
 */
static void BreathAllLedsLoop(void)
{
    uint8_t i;

    for (;;) {
        {
            uint32_t t0 = g_SysTick;
            for (i = 0; i < LED_PWM_CHANNELS; i++) {
                SetLed(i, LED_PWM_BRIGHTNESS_MAX, BREATH_FADE_MS);
            }
            while ((uint32_t)(g_SysTick - t0) < BREATH_FADE_MS) {
                ;
            }
        }
        {
            uint32_t t0 = g_SysTick;
            for (i = 0; i < LED_PWM_CHANNELS; i++) {
                SetLed(i, 0, BREATH_FADE_MS);
            }
            while ((uint32_t)(g_SysTick - t0) < BREATH_FADE_MS) {
                ;
            }
        }
    }
}

void main() {
    
    // 1. 硬件配置（扩展 SFR 后再配置端口模式）
    P_SW2 |= 0x80;
    GPIO_Init();

    
    /* 2. Timer0：1T 模式，16 位定时器模式 1，周期约 10us（1000 级 PWM，见 ledPwm.h） */
    {
        uint16_t reload = (uint16_t)LED_PWM_T0_RELOAD;
        AUXR |= 0x80;                    /* T0 为 1T */
        TMOD = (TMOD & 0xF0) | 0x01;     /* T0 模式 1：16 位，需在中断里重装初值 */
        TL0 = (uint8_t)(reload & 0xFFU);
        TH0 = (uint8_t)((reload >> 8) & 0xFFU);
    }
    TR0 = 1;
    ET0 = 1;
    EA = 1;
    
    BreathAllLedsLoop();
}