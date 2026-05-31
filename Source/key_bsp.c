/************************************************************************************************/
/**
* @file               key_bsp.c
* @brief              按键驱动实现 (非阻塞状态机)
*
* @note               状态机:
*                     IDLE → 电平变化 → DEBOUNCE → PRESS_START
*                     → (短按释放) → SHORT_PRESS 事件
*                     → (长按超时) → LONG_PRESS 事件 (仅一次)
*                     → 释放 → DEBOUNCE → IDLE
*
*                     去抖: 信号需连续保持 debounce_ticks 才确认变化
*                     长按: 按下后超过 long_press_ticks 触发, 只触发一次
**************************************************************************************************
*/

#include "key_bsp.h"

/*===========================================================================*/

void key_init(key_handle_t *key, GPIO_t *port, uint32_t pin, uint8_t active_level)
{
    if (key == NULL) return;

    key->port            = port;
    key->pin             = pin;
    key->active_level    = active_level;
    key->debounce_ticks  = KEY_DEFAULT_DEBOUNCE_TICKS;
    key->long_press_ticks = KEY_DEFAULT_LONG_PRESS_TICKS;
    key->callback        = NULL;

    /* 读取初始电平 */
    key->raw_state       = std_gpio_get_input_pin(port, pin) ? 1 : 0;
    key->stable_state    = key->raw_state;
    key->last_stable     = key->raw_state;
    key->press_confirmed = 0;
    key->long_fired      = 0;
    key->press_start_tick = 0;
    key->debounce_tick   = 0;
}

void key_set_callback(key_handle_t *key, key_callback_t cb)
{
    if (key) key->callback = cb;
}

void key_set_long_press(key_handle_t *key, uint32_t ticks)
{
    if (key && ticks > key->debounce_ticks)
        key->long_press_ticks = ticks;
}

key_event_t key_get_last_event(key_handle_t *key)
{
    (void)key;
    return KEY_EVENT_NONE;  /* 实际事件通过回调通知 */
}

/* ---- 内部: 判断是否按下 ---- */
static uint8_t is_pressed(key_handle_t *key)
{
    uint8_t raw = std_gpio_get_input_pin(key->port, key->pin) ? 1 : 0;
    return (raw == key->active_level);
}

void key_process(key_handle_t *key, uint32_t loop_tick)
{
    uint8_t pressed;
    uint32_t elapsed;

    if (key == NULL) return;

    pressed = is_pressed(key);

    /* ===== 状态: 未确认按下 ===== */
    if (!key->press_confirmed)
    {
        if (pressed)
        {
            /* 开始去抖计时 */
            if (key->debounce_tick == 0)
                key->debounce_tick = loop_tick;

            if ((loop_tick - key->debounce_tick) >= key->debounce_ticks)
            {
                /* 按下确认 */
                key->press_confirmed  = 1;
                key->press_start_tick = loop_tick;
                key->long_fired       = 0;
                key->debounce_tick    = 0;
            }
        }
        else
        {
            /* 未按下，重置去抖 */
            key->debounce_tick = 0;
        }
        return;
    }

    /* ===== 状态: 已确认按下 ===== */

    /* -- 长按检测 (仅触发一次) -- */
    if (!key->long_fired)
    {
        elapsed = loop_tick - key->press_start_tick;
        if (elapsed >= key->long_press_ticks)
        {
            key->long_fired = 1;
            if (key->callback)
                key->callback(KEY_EVENT_LONG_PRESS);
        }
    }

    /* -- 释放检测 -- */
    if (!pressed)
    {
        /* 释放去抖 */
        if (key->debounce_tick == 0)
            key->debounce_tick = loop_tick;

        if ((loop_tick - key->debounce_tick) >= key->debounce_ticks)
        {
            /* 释放确认 */
            if (!key->long_fired)
            {
                /* 短按: 未触发过长按即释放 */
                if (key->callback)
                    key->callback(KEY_EVENT_SHORT_PRESS);
            }

            /* 复位状态 */
            key->press_confirmed = 0;
            key->debounce_tick   = 0;
        }
    }
    else
    {
        /* 仍按下，清除释放去抖 */
        key->debounce_tick = 0;
    }
}
