/************************************************************************************************/
/**
* @file               tomato.h
* @brief              番茄工作钟核心状态机
*
* @note               25 分钟工作 + 5 分钟休息, 非阻塞
*                     使用 g_loop_tick 计时 (~100kHz, 100000 ticks ≈ 1s)
**************************************************************************************************
*/

#ifndef __TOMATO_H
#define __TOMATO_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ---- 参数 ---- */
#define TOMATO_WORK_SEC   1500U    /* 工作 25 分钟 */
#define TOMATO_BREAK_SEC  300U     /* 休息  5 分钟 */
#define TOMATO_TICK_1S    100000U  /* 1 秒对应的 loop tick */

/* ---- 命令 ---- */
typedef enum {
    TOMATO_CMD_START = 0,   /* 开始 / 暂停 切换       */
    TOMATO_CMD_RESET,       /* 重置到 IDLE             */
    TOMATO_CMD_SKIP,        /* 跳过当前段              */
} tomato_cmd_t;

/* ---- 段类型 ---- */
typedef enum {
    TOMATO_SEG_WORK  = 0,
    TOMATO_SEG_BREAK = 1,
} tomato_seg_t;

/* ---- 运行状态 ---- */
typedef enum {
    TOMATO_IDLE    = 0,
    TOMATO_RUNNING = 1,
    TOMATO_PAUSED  = 2,
    TOMATO_DONE    = 3,   /* 结束闪烁中 */
} tomato_run_t;

/* ---- 句柄 ---- */
typedef struct {
    tomato_seg_t  seg;            /* 当前段: 工作/休息          */
    tomato_run_t  run;            /* 运行状态                    */
    uint16_t      total_sec;      /* 当前段总秒数                */
    uint16_t      remain_sec;     /* 剩余秒数                    */
    uint32_t      last_tick;      /* 上次 1s 计时                */
    uint8_t       flash_phase;    /* 结束闪烁阶段                */
    uint32_t      flash_tick;     /* 闪烁计时                    */
    uint8_t       colon_on;       /* 冒号闪烁                    */
    uint32_t      colon_tick;     /* 冒号计时                    */
} tomato_t;

/* ---- API ---- */
void tomato_init(tomato_t *t);
void tomato_cmd(tomato_t *t, tomato_cmd_t cmd);
void tomato_process(tomato_t *t, uint32_t loop_tick);

/* 查询 */
uint8_t  tomato_is_work(tomato_t *t);
uint8_t  tomato_is_running(tomato_t *t);
uint16_t tomato_remain_sec(tomato_t *t);
uint8_t  tomato_colon_on(tomato_t *t);

#ifdef __cplusplus
}
#endif

#endif /* __TOMATO_H */
