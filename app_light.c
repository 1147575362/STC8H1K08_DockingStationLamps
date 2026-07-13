#include "app_light.h"
#include "ledPwm.h"
#include "keyRead.h"

extern volatile uint32_t xdata g_SysTick;

#define LIGHT_FX_IDLE     0U
#define LIGHT_FX_WATER    1U
#define LIGHT_FX_FADEOUT  2U

#define WATER_STEP_MS     100U
#define WATER_FADE_MS     200U
#define KEY_POLL_MS       20U
#define KEY_LONG_OFF_MS   3000U
#define KEY_LONG_OFF_CNT  (KEY_LONG_OFF_MS / KEY_POLL_MS)

static uint8_t  s_light_state;
static uint8_t  s_fx;
static uint8_t  s_door_prev;
static uint32_t s_key_last;
static uint8_t  s_water_next_idx;
static uint32_t s_water_next_tick;

static void SyncP35ByLightState(void)
{
    /* 需求：灯亮时 P3.5 拉低，灯灭时 P3.5 拉高 */
    PIN_FAST_CHARGE = (s_light_state == LIGHT_STATE_ON) ? 0 : 1;
}

static void AllLedOffImmediate(void)
{
    uint8_t i;
    for (i = 0; i < LED_PWM_CHANNELS; i++) {
        SetLed(i, 0U, 0U);
    }
}

static void StartWater(void)
{
    uint32_t t;

    AllLedOffImmediate();
    s_light_state = LIGHT_STATE_ON;
    s_fx = LIGHT_FX_WATER;
    t = g_SysTick;
    s_water_next_idx = 1U;
    s_water_next_tick = t + WATER_STEP_MS;
    SetLed(0U, LED_PWM_BRIGHTNESS_MAX, WATER_FADE_MS);
    SyncP35ByLightState();
}

static void StartFadeOut(void)
{
    uint32_t t;

    s_fx = LIGHT_FX_FADEOUT;
    t = g_SysTick;
    s_water_next_idx = 1U;
    s_water_next_tick = t + WATER_STEP_MS;
    SetLed(0U, 0U, WATER_FADE_MS);
}

void App_LightInit(void)
{
    s_light_state = LIGHT_STATE_OFF;
    s_fx = LIGHT_FX_IDLE;
    s_door_prev = (PIN_DOOR_SIG_MCU != 0) ? 1U : 0U;
    s_key_last = 0U;
    AllLedOffImmediate();
    SyncP35ByLightState();
}

void App_LightTask(void)
{
    uint32_t now;
    uint32_t keyVal;
    uint8_t  door_now;

    now = g_SysTick;

    door_now = (PIN_DOOR_SIG_MCU != 0) ? 1U : 0U;
    if (door_now != s_door_prev) {
        if (door_now == 0U) {
            /* 引脚变低：按实测接法对应关门 → 渐灭 */
            StartFadeOut();
        } else {
            /* 引脚变高：按实测接法对应开门 → 流水点亮 */
            StartWater();
        }
        s_door_prev = door_now;
    }

    if (s_fx == LIGHT_FX_WATER) {
        while (s_water_next_idx < LED_PWM_CHANNELS && now >= s_water_next_tick) {
            SetLed(s_water_next_idx, LED_PWM_BRIGHTNESS_MAX, WATER_FADE_MS);
            s_water_next_idx++;
            s_water_next_tick += WATER_STEP_MS;
            now = g_SysTick;
        }
        if (s_water_next_idx >= LED_PWM_CHANNELS && now >= s_water_next_tick) {
            s_fx = LIGHT_FX_IDLE;
        }
    }

    if (s_fx == LIGHT_FX_FADEOUT) {
        while (s_water_next_idx < LED_PWM_CHANNELS && now >= s_water_next_tick) {
            SetLed(s_water_next_idx, 0U, WATER_FADE_MS);
            s_water_next_idx++;
            s_water_next_tick += (s_water_next_idx >= LED_PWM_CHANNELS) ? WATER_FADE_MS : WATER_STEP_MS;
            now = g_SysTick;
        }
        if (s_water_next_idx >= LED_PWM_CHANNELS && now >= s_water_next_tick) {
            s_fx = LIGHT_FX_IDLE;
            s_light_state = LIGHT_STATE_OFF;
            SyncP35ByLightState();
        }
    }

    if ((uint32_t)(now - s_key_last) >= KEY_POLL_MS) {
        s_key_last = now;
        keyVal = Key_Read(KEY_LONG_OFF_CNT);
        if (keyVal != 0U) {
            /* KEY_HOLDING_VALUE：按住未达 3s，忽略避免重复触发 */
            if (keyVal != KEY_HOLDING_VALUE) {
                if (s_fx == LIGHT_FX_FADEOUT) {
                    /* 熄灭过程中短按：与开门信号一致，全灭后重新流水点亮 */
                    if (keyVal == KEY_BTN1_VALUE) {
                        StartWater();
                    }
                } else if (s_light_state == LIGHT_STATE_ON) {
                    /* 灯亮：仅 KEY_BTN1_LONG_HOLD(0x2001) 触发关灯 */
                    if (keyVal == KEY_BTN1_LONG_HOLD) {
                        StartFadeOut();
                    }
                } else if (keyVal == KEY_BTN1_VALUE) {
                    /* 灯灭：短按开灯 */
                    StartWater();
                }
            }
        }
    }
}
