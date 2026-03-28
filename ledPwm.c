#include "ledPwm.h"

/* --------------------------------------------------------------------------
 * 软件 PWM 原理（每路相同）：
 * - pwm_phase_run 从 0 递增到 PWM_RES-1，再回 0，形成“一个 PWM 周期”
 * - 当前亮度 current[i] 为 0~100：当相位 < current[i] 时输出高，否则低
 * - 占空比 ≈ current/100，用于平均亮度；8 路彼此独立
 * -------------------------------------------------------------------------- */

#define PWM_RES             100U

/* 每 10 次 PWM 中断(100us) = 1ms，用于 SysTick 与渐变 */
#define TICKS_PER_MS        10U

static uint8_t  pwm_phase_run;
static uint8_t  tick_div;

static uint8_t  current_brightness[LED_PWM_CHANNELS];
static uint8_t  target_brightness[LED_PWM_CHANNELS];
static uint16_t fade_rem_ms[LED_PWM_CHANNELS];

extern volatile uint32_t g_SysTick;

/* 根据相位与亮度更新 8 个 GPIO（在中断里调用，求快） */
static void LedPwm_ApplyOutputs(uint8_t phase)
{
    uint8_t i;
    for (i = 0; i < LED_PWM_CHANNELS; i++) {
        uint8_t on = (phase < current_brightness[i]) ? 1U : 0U;
        switch (i) {
        case 0: PIN_PWM1 = on; break;
        case 1: PIN_PWM2 = on; break;
        case 2: PIN_PWM3 = on; break;
        case 3: PIN_PWM4 = on; break;
        case 4: PIN_PWM5 = on; break;
        case 5: PIN_PWM6 = on; break;
        case 6: PIN_PWM7 = on; break;
        case 7: PIN_PWM8 = on; break;
        default: break;
        }
    }
}

/* 每 1ms 调用一次：把 current 向 target 推进，实现渐变 */
static void LedPwm_FadeStep1ms(void)
{
    uint8_t i;
    for (i = 0; i < LED_PWM_CHANNELS; i++) {
        uint16_t rem;
        int16_t  diff;
        int16_t  step;
        int16_t  next;

        rem = fade_rem_ms[i];
        if (rem == 0U) {
            continue;
        }

        if (rem == 1U) {
            current_brightness[i] = target_brightness[i];
            fade_rem_ms[i] = 0U;
            continue;
        }

        diff = (int16_t)target_brightness[i] - (int16_t)current_brightness[i];
        step = (int16_t)(diff / (int16_t)rem);
        if (step == 0) {
            step = (diff > 0) ? 1 : -1;
        }
        next = (int16_t)current_brightness[i] + step;
        if (next < 0) {
            next = 0;
        }
        if (next > 100) {
            next = 100;
        }
        current_brightness[i] = (uint8_t)next;
        fade_rem_ms[i] = (uint16_t)(rem - 1U);
    }
}

void LedPwm_Init(void)
{
    uint8_t i;

    pwm_phase_run = 0;
    tick_div = 0;

    for (i = 0; i < LED_PWM_CHANNELS; i++) {
        current_brightness[i] = 0U;
        target_brightness[i] = 0U;
        fade_rem_ms[i] = 0U;
    }

    LedPwm_ApplyOutputs(0);
}

void LedPwm_Timer0Isr(void)
{
    /* 16 位定时器模式 1：中断里必须重装 TH0/TL0，否则周期不对 */
    {
        uint16_t reload = (uint16_t)LED_PWM_T0_RELOAD;
        TL0 = (uint8_t)(reload & 0xFFU);
        TH0 = (uint8_t)((reload >> 8) & 0xFFU);
    }

    pwm_phase_run++;
    if (pwm_phase_run >= PWM_RES) {
        pwm_phase_run = 0;
    }

    LedPwm_ApplyOutputs(pwm_phase_run);

    tick_div++;
    if (tick_div >= TICKS_PER_MS) {
        tick_div = 0;
        g_SysTick++;
        LedPwm_FadeStep1ms();
    }
}

void SetLed(uint8_t index, uint8_t brightness, uint16_t fade_ms)
{
    uint8_t b;

    if (index >= LED_PWM_CHANNELS) {
        return;
    }

    b = brightness;
    if (b > 100U) {
        b = 100U;
    }

    EA = 0;
    target_brightness[index] = b;
    if (fade_ms == 0U) {
        current_brightness[index] = b;
        fade_rem_ms[index] = 0U;
    } else {
        fade_rem_ms[index] = fade_ms;
    }
    EA = 1;
}
