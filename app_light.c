#include "app_light.h"
#include "ledPwm.h"
#include "keyRead.h"

extern volatile uint32_t xdata g_SysTick;

#define LIGHT_FX_IDLE     0U
#define LIGHT_FX_WATER    1U
#define LIGHT_FX_FADEOUT  2U

#define WATER_STEP_MS     100U
#define WATER_FADE_MS     200U
#define FADEOUT_MS        500U
#define KEY_POLL_MS       20U

static uint8_t  s_light_state;
static uint8_t  s_fx;
static uint8_t  s_door_prev;
static uint32_t s_key_last;
static uint8_t  s_water_next_idx;
static uint32_t s_water_next_tick;
static uint32_t s_fade_end_tick;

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
    uint8_t i;

    for (i = 0; i < LED_PWM_CHANNELS; i++) {
        SetLed(i, 0U, FADEOUT_MS);
    }
    s_fx = LIGHT_FX_FADEOUT;
    s_fade_end_tick = g_SysTick + FADEOUT_MS;
}

void App_LightInit(void)
{
    s_light_state = LIGHT_STATE_OFF;
    s_fx = LIGHT_FX_IDLE;
    s_door_prev = (PIN_DOOR_SIG_MCU != 0) ? 1U : 0U;
    s_key_last = 0U;

    if (s_door_prev == 1U) {
        /* 上电时尾门信号已触发，直接流水点亮 */
        StartWater();
    } else {
        AllLedOffImmediate();
        SyncP35ByLightState();
    }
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

    if (s_fx == LIGHT_FX_FADEOUT && now >= s_fade_end_tick) {
        s_fx = LIGHT_FX_IDLE;
        s_light_state = LIGHT_STATE_OFF;
        SyncP35ByLightState();
    }

    /* 尾门信号触发（高电平）时屏蔽按键，未触发时使能按键 */
    // if (door_now == 0U && (uint32_t)(now - s_key_last) >= KEY_POLL_MS) {
    /* 量产软件无需屏蔽按键 */
    if ((uint32_t)(now - s_key_last) >= KEY_POLL_MS) {
        s_key_last = now;
        keyVal = Key_Read(10U);
        if (keyVal != 0U) {
            /* 0xFFFF 为长按未释放占位，避免每 20ms 重复触发 */
            if (keyVal != 0xFFFFU) {
                if (s_light_state == LIGHT_STATE_ON) {
                    StartFadeOut();
                } else {
                    StartWater();
                }
            }
        }
    }
}
