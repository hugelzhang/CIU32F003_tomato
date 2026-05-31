/************************************************************************************************/
/**
* @file               relay_bsp.c
* @brief              继电器驱动实现
**************************************************************************************************
*/

#include "relay_bsp.h"

static void relay_output(relay_handle_t *r, uint8_t on)
{
    uint8_t level = (r->active_level) ? on : !on;
    if (level)
        std_gpio_set_pin(r->port, r->pin);
    else
        std_gpio_reset_pin(r->port, r->pin);
}

void relay_init(relay_handle_t *r, GPIO_t *port, uint32_t pin, uint8_t active_level)
{
    if (r == NULL) return;
    r->port         = port;
    r->pin          = pin;
    r->active_level = active_level;
    r->mode         = RELAY_MODE_CYCLE;
    r->state        = 1;  /* 从 ON 阶段开始 */
    r->phase_tick   = 0;
    r->on_ticks     = RELAY_ON_TICKS;
    r->off_ticks    = RELAY_OFF_TICKS;
    relay_output(r, 1);    /* 默认打开 */
}

void relay_set_mode(relay_handle_t *r, relay_mode_t mode)
{
    if (r == NULL) return;
    r->mode  = mode;
    r->state = 0;
    r->phase_tick = 0;
}

void relay_set_cycle(relay_handle_t *r, uint32_t on_ticks, uint32_t off_ticks)
{
    if (r == NULL) return;
    r->on_ticks  = on_ticks;
    r->off_ticks = off_ticks;
}

void relay_process(relay_handle_t *r, uint32_t loop_tick)
{
    uint32_t elapsed;

    if (r == NULL) return;

    switch (r->mode)
    {
        case RELAY_MODE_ON:
            relay_output(r, 1);
            break;

        case RELAY_MODE_OFF:
            relay_output(r, 0);
            break;

        case RELAY_MODE_CYCLE:
            elapsed = loop_tick - r->phase_tick;

            if (r->state)
            {
                /* ON 阶段 */
                if (elapsed >= r->on_ticks)
                {
                    r->state      = 0;
                    r->phase_tick = loop_tick;
                    relay_output(r, 0);
                }
            }
            else
            {
                /* OFF 阶段 */
                if (elapsed >= r->off_ticks)
                {
                    r->state      = 1;
                    r->phase_tick = loop_tick;
                    relay_output(r, 1);
                }
            }
            break;
    }
}
