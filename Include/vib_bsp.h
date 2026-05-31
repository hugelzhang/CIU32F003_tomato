/************************************************************************************************/
/**
* @file               vib_bsp.h
* @brief              震动传感器驱动 (非阻塞)
*
* @note               检测逻辑:
*                     1. 监测 GPIO 高电平 (震动触发)
*                     2. 1 秒内连续两次高电平 → 触发事件
*                     3. 通过回调通知上层 (发送串口数据等)
**************************************************************************************************
*/

#ifndef __VIB_BSP_H
#define __VIB_BSP_H

#include "ciu32f003_std_gpio.h"

#ifdef __cplusplus
extern "C" {
#endif

#define VIB_DEBOUNCE_TICKS   2000U     /* 去抖 (~20ms)              */
#define VIB_WINDOW_TICKS     100000U   /* 两次检测窗口 (~1s)        */

typedef void (*vib_callback_t)(void);

typedef struct {
    GPIO_t        *port;
    uint32_t       pin;
    vib_callback_t callback;

    uint8_t  state;          /* 0=等待首次, 1=等待二次           */
    uint8_t  raw_last;       /* 上次原始电平                      */
    uint32_t first_tick;     /* 首次触发时刻                      */
    uint32_t debounce_tick;  /* 去抖计时                          */
    uint8_t  debouncing;     /* 正在去抖                          */
} vib_handle_t;

void vib_init(vib_handle_t *vib, GPIO_t *port, uint32_t pin);
void vib_set_callback(vib_handle_t *vib, vib_callback_t cb);
void vib_process(vib_handle_t *vib, uint32_t loop_tick);

#ifdef __cplusplus
}
#endif

#endif /* __VIB_BSP_H */
