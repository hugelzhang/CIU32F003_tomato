/************************************************************************************************/
/**
* @file               vib_bsp.c
* @brief              震动传感器驱动实现
*
* @note               状态机:
*                     IDLE → 首次高电平(去抖) → FIRST
*                     FIRST 状态下 1s 内再次高电平 → TRIGGER (回调)
*                     FIRST 状态下超时 1s → IDLE
**************************************************************************************************
*/

#include "vib_bsp.h"

void vib_init(vib_handle_t *vib, GPIO_t *port, uint32_t pin)
{
    if (vib == NULL) return;
    vib->port     = port;
    vib->pin      = pin;
    vib->callback = NULL;
    vib->state    = 0;
    vib->raw_last = 0;
    vib->first_tick   = 0;
    vib->debounce_tick = 0;
    vib->debouncing    = 0;
}

void vib_set_callback(vib_handle_t *vib, vib_callback_t cb)
{
    if (vib) vib->callback = cb;
}

void vib_process(vib_handle_t *vib, uint32_t loop_tick)
{
    uint8_t raw;

    if (vib == NULL) return;

    raw = std_gpio_get_input_pin(vib->port, vib->pin) ? 1 : 0;

    /* ---- 边沿检测: 低→高 ---- */
    if (raw && !vib->raw_last)
    {
        /* 上升沿, 启动去抖 */
        vib->debouncing   = 1;
        vib->debounce_tick = loop_tick;
    }
    vib->raw_last = raw;

    /* ---- 去抖确认 ---- */
    if (vib->debouncing)
    {
        if (!raw)
        {
            /* 电平回落, 取消 */
            vib->debouncing = 0;
        }
        else if ((loop_tick - vib->debounce_tick) >= VIB_DEBOUNCE_TICKS)
        {
            /* 去抖通过, 确认为一次震动 */
            vib->debouncing = 0;

            if (vib->state == 0)
            {
                /* 首次触发, 开始 1s 窗口 */
                vib->state      = 1;
                vib->first_tick = loop_tick;
            }
            else
            {
                /* 第二次触发, 检查是否在窗口内 */
                if ((loop_tick - vib->first_tick) <= VIB_WINDOW_TICKS)
                {
                    /* 有效! 触发回调 */
                    if (vib->callback)
                        vib->callback();
                }
                /* 重置状态 */
                vib->state = 0;
            }
        }
    }

    /* ---- 窗口超时 ---- */
    if (vib->state == 1)
    {
        if ((loop_tick - vib->first_tick) > VIB_WINDOW_TICKS)
        {
            vib->state = 0;  /* 超时, 回到 IDLE */
        }
    }
}
