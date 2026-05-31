/************************************************************************************************/
/**
* @file               led_bsp.c
* @brief              LED 驱动实现 (低电平点亮版本)
*
* @note               呼吸灯: 相位累加器 + 预分频 + 软件 PWM
*                     呼吸速度由 BREATH_PRESCALER 控制
*                     越大越慢，调此值匹配主循环速度
*
**************************************************************************************************
* @attention
* Copyright (c) 2026. All rights reserved.
*
**************************************************************************************************
*/

#include "led_bsp.h"

/* ---- PWM 参数 ---- */
#define PWM_STEPS             100U    /* PWM 分辨率 (每周期步数)        */
#define BREATH_LEVELS         100U    /* 呼吸亮度等级数                 */
#define BREATH_CYCLE_STEPS    200U    /* 完整呼吸周期步数 (100升+100降) */

/*
 * 呼吸预分频: 每 BREATH_PRESCALER 次调用才推进 1 步呼吸包络
 * 调大 → 呼吸变慢, 调小 → 呼吸变快
 * 主循环 ~100kHz 时，1000 → 约 2 秒一个完整呼吸周期
 */
#define BREATH_PRESCALER      800U

/* ---- BLINK 分频: loop_tick 太快，实际闪烁周期 = 设定值 * 此系数 ---- */
#define BLINK_LOOP_DIV        800U

/*===========================================================================*/

void led_init(led_handle_t *led, GPIO_t *port, uint32_t pin)
{
    if (led == NULL) return;

    led->port = port;
    led->pin  = pin;

    led->mode             = LED_MODE_OFF;
    led->blink_period_ms  = LED_DEFAULT_BLINK_PERIOD_MS;
    led->breath_period_ms = LED_DEFAULT_BREATH_PERIOD_MS;

    led->last_ms         = 0;
    led->blink_state     = 0;
    led->soft_pwm_phase  = 0;
    led->breath_envelope = 0;
    led->breath_phase    = 0;
    led->breath_tick     = 0;
    led->breath_dir      = 1;

    /* 熄灭 (低电平点亮 → HIGH=灭) */
    std_gpio_set_pin(led->port, led->pin);
}

void led_set_mode(led_handle_t *led, led_mode_t mode)
{
    if (led == NULL) return;

    led->mode          = mode;
    led->blink_state   = 0;
    led->soft_pwm_phase = 0;
    led->breath_envelope = 0;
    led->breath_phase   = 0;
    led->breath_tick    = 0;
    led->breath_dir     = 1;

    switch (mode)
    {
        case LED_MODE_OFF:       std_gpio_set_pin(led->port, led->pin);    break; /* HIGH=灭 */
        case LED_MODE_ON:        std_gpio_reset_pin(led->port, led->pin);  break; /* LOW=亮 */
        case LED_MODE_BLINK:     std_gpio_set_pin(led->port, led->pin);    break; /* 从灭开始 */
        case LED_MODE_BREATHING: std_gpio_set_pin(led->port, led->pin);    break; /* 从暗开始 */
        default: break;
    }
}

void led_set_blink_period(led_handle_t *led, uint32_t period_ms)
{
    if ((led != NULL) && (period_ms >= 2U))
        led->blink_period_ms = period_ms;
}

void led_set_breath_period(led_handle_t *led, uint32_t period_ms)
{
    if ((led != NULL) && (period_ms >= 100U))
        led->breath_period_ms = period_ms;
}

led_mode_t led_get_mode(led_handle_t *led)
{
    return (led != NULL) ? led->mode : LED_MODE_OFF;
}

void led_process(led_handle_t *led, uint32_t tick_ms)
{
    uint16_t pwm_sub;
    uint16_t pwm_duty;

    if (led == NULL) return;

    switch (led->mode)
    {
        case LED_MODE_OFF:
            std_gpio_set_pin(led->port, led->pin);        /* HIGH = 灭 */
            break;

        case LED_MODE_ON:
            std_gpio_reset_pin(led->port, led->pin);      /* LOW = 亮 */
            break;

        case LED_MODE_BLINK:
            /*
             * 闪烁: 内部计数器 + 倍率实现可见闪烁 (约 500ms)
             * blink_period_ms 用作近似半周期循环数 (直接调大小即可)
             */
            led->breath_tick++;
            if (led->breath_tick >= led->blink_period_ms)
            {
                led->breath_tick = 0;
                led->blink_state = !led->blink_state;
                if (led->blink_state)
                    std_gpio_reset_pin(led->port, led->pin);  /* LOW=亮 */
                else
                    std_gpio_set_pin(led->port, led->pin);    /* HIGH=灭 */
            }
            break;

        case LED_MODE_BREATHING:
        {
            /* ---- 步骤1: 软件 PWM 相位 (每调用 +1, 决定 PWM 频率) ---- */
            led->soft_pwm_phase++;
            if (led->soft_pwm_phase >= PWM_STEPS)
                led->soft_pwm_phase = 0;

            /* ---- 步骤2: 呼吸包络 (预分频, 控制变化速度) ---- */
            led->breath_tick++;
            if (led->breath_tick >= BREATH_PRESCALER)
            {
                led->breath_tick = 0;
                led->breath_phase++;
                if (led->breath_phase >= BREATH_CYCLE_STEPS)
                    led->breath_phase = 0;

                /* 三角波: 前半上升, 后半下降 */
                if (led->breath_phase < BREATH_LEVELS)
                    led->breath_envelope = led->breath_phase;          /* 0→99 上升 */
                else
                    led->breath_envelope = BREATH_CYCLE_STEPS - led->breath_phase; /* 100→1 下降 */
            }

            /* ---- 步骤3: PWM 比较输出 ---- */
            pwm_duty = (uint16_t)(((uint32_t)led->breath_envelope * PWM_STEPS) / BREATH_LEVELS);
            pwm_sub  = led->soft_pwm_phase;

            if (pwm_sub < pwm_duty)
                std_gpio_reset_pin(led->port, led->pin);  /* LOW = 亮 */
            else
                std_gpio_set_pin(led->port, led->pin);    /* HIGH = 灭 */
            break;
        }

        default:
            break;
    }
}
