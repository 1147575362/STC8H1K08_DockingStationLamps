#include "ledPwm.h"

/* --------------------------------------------------------------------------
 * 软件 PWM（每路相同）：
 * - pwm_phase_run 从 0 递增到 PWM_RES-1，再回 0，为一个 PWM 周期
 * - 亮度 0~1000 映射为占空比：相位 < current[i] 时输出高（current 即当前占空比刻度）
 * - 占空比 ≈ current/1000；8 路独立
 * -------------------------------------------------------------------------- */

#define PWM_RES             1000U

/* 每 100 次 PWM 中断(10us) = 1ms，用于 SysTick 与渐变 */
#define TICKS_PER_MS        100U

static uint16_t pwm_phase_run;
static uint8_t  tick_div;

static uint16_t current_brightness[LED_PWM_CHANNELS];
static uint16_t target_brightness[LED_PWM_CHANNELS];
static uint16_t fade_rem_ms[LED_PWM_CHANNELS];

extern volatile uint32_t xdata g_SysTick;

static void LedPwm_ApplyOutputs(uint16_t phase)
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
        if (next > (int32_t)LED_PWM_BRIGHTNESS_MAX) {
            next = (int32_t)LED_PWM_BRIGHTNESS_MAX;
        }
        current_brightness[i] = (uint16_t)next;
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

/// @brief 点亮LED接口
/// @param index 0~7映射到24颗LED
/// @param brightness 设置目标亮度，范围0~1000
/// @param fade_ms 渐变时间，尽量选择能够被1000整除的值，如100、200、500
void SetLed(uint8_t index, uint16_t brightness, uint16_t fade_ms)
{
    uint16_t b;
    // uint16_t scaled;
    // uint16_t tmp;

    if (index >= LED_PWM_CHANNELS) {
        return;
    }

    b = brightness;
    if (b > LED_PWM_BRIGHTNESS_MAX) {
        b = LED_PWM_BRIGHTNESS_MAX;
    }

    /* 全局输出缩放：保持上层仍使用 0~1000 API，但实际输出按百分比降额 */
    // tmp = (uint16_t)(b * (uint16_t)LED_PWM_OUTPUT_SCALE_PCT); /* 50% 时最大 50000，不会溢出 16 位无符号 */
    // scaled = (uint16_t)((tmp + 50U) / 100U);                  /* 四舍五入到最接近的整数 */
    // if (scaled > (uint16_t)LED_PWM_BRIGHTNESS_MAX) {
    //     scaled = (uint16_t)LED_PWM_BRIGHTNESS_MAX;
    // }
    // b = scaled;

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
