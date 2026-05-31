/************************************************************************************************/
/**
* @file               tomato.c
* @brief              番茄工作钟状态机实现
**************************************************************************************************
*/

#include "tomato.h"
#include <stddef.h>

static void tomato_enter(tomato_t *t)
{
    if (t->seg == TOMATO_SEG_WORK)
        t->total_sec = TOMATO_WORK_SEC;
    else
        t->total_sec = TOMATO_BREAK_SEC;

    t->remain_sec  = t->total_sec;
    t->run         = TOMATO_RUNNING;
    t->last_tick   = 0;
    t->flash_phase = 0;
    t->colon_on    = 1;
    t->colon_tick  = 0;
}

void tomato_init(tomato_t *t)
{
    if (t == NULL) return;
    t->seg         = TOMATO_SEG_WORK;
    t->run         = TOMATO_IDLE;
    t->total_sec   = TOMATO_WORK_SEC;
    t->remain_sec  = TOMATO_WORK_SEC;
    t->last_tick   = 0;
    t->flash_phase = 0;
    t->flash_tick  = 0;
    t->colon_on    = 1;
    t->colon_tick  = 0;
}

void tomato_cmd(tomato_t *t, tomato_cmd_t cmd)
{
    if (t == NULL) return;

    switch (cmd)
    {
        case TOMATO_CMD_START:
            if (t->run == TOMATO_IDLE || t->run == TOMATO_DONE)
                tomato_enter(t);
            else if (t->run == TOMATO_RUNNING)
                t->run = TOMATO_PAUSED;
            else if (t->run == TOMATO_PAUSED)
                t->run = TOMATO_RUNNING;
            break;

        case TOMATO_CMD_RESET:
            t->run        = TOMATO_IDLE;
            t->remain_sec = t->total_sec;
            t->colon_on   = 1;
            break;

        case TOMATO_CMD_SKIP:
            /* 切换到另一段并开始 */
            t->seg = (t->seg == TOMATO_SEG_WORK) ? TOMATO_SEG_BREAK : TOMATO_SEG_WORK;
            tomato_enter(t);
            break;
    }
}

void tomato_process(tomato_t *t, uint32_t loop_tick)
{
    if (t == NULL) return;

    /* ---- 冒号 0.5Hz 闪烁 ---- */
    if ((loop_tick - t->colon_tick) >= (TOMATO_TICK_1S / 2U))
    {
        t->colon_tick = loop_tick;
        t->colon_on   = !t->colon_on;
    }

    /* ---- DONE 闪烁处理 ---- */
    if (t->run == TOMATO_DONE)
    {
        if ((loop_tick - t->flash_tick) >= (TOMATO_TICK_1S / 2U))
        {
            t->flash_tick  = loop_tick;
            t->flash_phase = !t->flash_phase;
        }
        return;
    }

    /* ---- 计时 ---- */
    if (t->run != TOMATO_RUNNING) return;

    if ((loop_tick - t->last_tick) >= TOMATO_TICK_1S)
    {
        t->last_tick = loop_tick;

        if (t->remain_sec > 0U)
        {
            t->remain_sec--;
        }

        if (t->remain_sec == 0U)
        {
            t->run        = TOMATO_DONE;
            t->flash_tick = loop_tick;
            t->flash_phase = 0;
        }
    }
}

uint8_t tomato_is_work(tomato_t *t)
{
    return (t && t->seg == TOMATO_SEG_WORK) ? 1 : 0;
}

uint8_t tomato_is_running(tomato_t *t)
{
    return (t && t->run == TOMATO_RUNNING) ? 1 : 0;
}

uint16_t tomato_remain_sec(tomato_t *t)
{
    return t ? t->remain_sec : 0;
}

uint8_t tomato_colon_on(tomato_t *t)
{
    return t ? t->colon_on : 0;
}
