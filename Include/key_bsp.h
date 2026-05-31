/************************************************************************************************/
/**
* @file               key_bsp.h
* @brief              按键驱动头文件 (非阻塞, 句柄模式, 可扩展)
*
* @note               支持: 短按 / 长按 检测, 可配置去抖和长按时间
*                     每个按键独立句柄, 新增按键只需新建实例
*
**************************************************************************************************
*/

#ifndef __KEY_BSP_H
#define __KEY_BSP_H

#include "ciu32f003_std_gpio.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---- 默认参数 ---- */
#define KEY_DEFAULT_DEBOUNCE_TICKS     2000U  /* 去抖循环数 */
#define KEY_DEFAULT_LONG_PRESS_TICKS   200000U /* 长按阈值 (~2s @ 100kHz)  */

/* ---- 按键事件 ---- */
typedef enum {
    KEY_EVENT_NONE        = 0,
    KEY_EVENT_SHORT_PRESS = 1,   /* 短按释放 (< 长按阈值) */
    KEY_EVENT_LONG_PRESS  = 2,   /* 长按达到阈值 (仅触发一次) */
} key_event_t;

/* ---- 回调类型 ---- */
typedef void (*key_callback_t)(key_event_t event);

/* ---- 按键句柄 ---- */
typedef struct {
    GPIO_t         *port;              /* GPIO 端口                    */
    uint32_t        pin;               /* GPIO 引脚                    */
    uint8_t         active_level;      /* 有效电平 0=低 1=高           */
    uint32_t        debounce_ticks;    /* 去抖循环数                   */
    uint32_t        long_press_ticks;  /* 长按阈值 (循环计数)          */
    key_callback_t  callback;          /* 事件回调                     */

    /* 内部状态 */
    uint8_t         raw_state;         /* 当前原始电平 (0/1)           */
    uint8_t         stable_state;      /* 去抖后的稳定电平              */
    uint8_t         last_stable;       /* 上次稳定电平                  */
    uint8_t         press_confirmed;   /* 按下已确认                   */
    uint8_t         long_fired;        /* 长按已触发 (防重复)           */
    uint32_t        press_start_tick;  /* 按下开始时刻 (loop tick)      */
    uint32_t        debounce_tick;     /* 去抖计时                     */
} key_handle_t;

/* ---- API ---- */

void key_init(key_handle_t *key, GPIO_t *port, uint32_t pin, uint8_t active_level);
void key_set_callback(key_handle_t *key, key_callback_t cb);
void key_set_long_press(key_handle_t *key, uint32_t ticks);
key_event_t key_get_last_event(key_handle_t *key);
void key_process(key_handle_t *key, uint32_t loop_tick);

#ifdef __cplusplus
}
#endif

#endif /* __KEY_BSP_H */
