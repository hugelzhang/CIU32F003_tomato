/************************************************************************************************/
/**
* @file               relay_bsp.h
* @brief              继电器驱动 (非阻塞, 周期控制)
**************************************************************************************************
*/

#ifndef __RELAY_BSP_H
#define __RELAY_BSP_H

#include "ciu32f003_std_gpio.h"

#ifdef __cplusplus
extern "C" {
#endif

#define RELAY_ON_TICKS   2000000U   /* 工作 20s (~100kHz)     */
#define RELAY_OFF_TICKS  4000000U   /* 停止 40s               */

typedef enum {
    RELAY_MODE_CYCLE = 0,   /* 周期: 工作20s→停40s 循环     */
    RELAY_MODE_ON    = 1,   /* 常开                         */
    RELAY_MODE_OFF   = 2,   /* 常闭                         */
} relay_mode_t;

typedef struct {
    GPIO_t      *port;
    uint32_t     pin;
    uint8_t      active_level;   /* 0=低有效, 1=高有效       */
    relay_mode_t mode;
    uint8_t      state;          /* 0=OFF阶段, 1=ON阶段      */
    uint32_t     phase_tick;     /* 当前阶段起始时刻           */
    uint32_t     on_ticks;
    uint32_t     off_ticks;
} relay_handle_t;

void relay_init(relay_handle_t *r, GPIO_t *port, uint32_t pin, uint8_t active_level);
void relay_set_mode(relay_handle_t *r, relay_mode_t mode);
void relay_set_cycle(relay_handle_t *r, uint32_t on_ticks, uint32_t off_ticks);
void relay_process(relay_handle_t *r, uint32_t loop_tick);

#ifdef __cplusplus
}
#endif

#endif /* __RELAY_BSP_H */
