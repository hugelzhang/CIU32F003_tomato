/************************************************************************************************/
/**
* @file               pir_bsp.h
* @brief              PIR (Passive Infrared) 传感器驱动头文件
*
* @note               句柄模式设计，支持多实例、可移植
*                     适用传感器: HC-SR501, AM312, AS312 等数字输出型 PIR
*
**************************************************************************************************
* @attention
* Copyright (c) 2026. All rights reserved.
*
**************************************************************************************************
*/

#ifndef __PIR_BSP_H
#define __PIR_BSP_H

/*------------------------------------------includes--------------------------------------------*/
#include "ciu32f003_std_gpio.h"

#ifdef __cplusplus
extern "C" {
#endif

/*--------------------------------------------define--------------------------------------------*/

/** @brief PIR 默认去抖时间 (ms)，匹配 HC-SR501 输出特性 */
#define PIR_DEFAULT_DEBOUNCE_MS     50U

/*-----------------------------------------type define------------------------------------------*/

/**
* @brief  PIR 传感器状态枚举
*/
typedef enum
{
    PIR_STATE_IDLE     = 0,          /**< 无人（低电平）          */
    PIR_STATE_DETECTED = 1,          /**< 检测到人体（高电平）    */
    PIR_STATE_ERROR    = 2           /**< 错误状态（预留）        */
} pir_state_t;

/**
* @brief  PIR 状态变化回调函数类型
* @param  state  当前检测状态
*/
typedef void (*pir_callback_t)(pir_state_t state);

/**
* @brief  PIR 传感器句柄结构体
* @note   每个 PIR 传感器实例需定义一个此结构体变量
*/
typedef struct
{
    GPIO_t         *port;            /**< GPIO 端口                       */
    uint32_t        pin;             /**< GPIO 引脚号                     */
    pir_state_t     state;           /**< 当前确认的状态                  */
    pir_state_t     raw_state;       /**< 原始 GPIO 读数状态              */
    pir_state_t     pending_state;   /**< 待确认的状态（去抖中）          */
    pir_callback_t  callback;        /**< 状态变化回调函数指针            */
    uint32_t        debounce_ms;     /**< 去抖时间 (ms)                   */
    uint32_t        last_change_ms;  /**< 上次电平变化的时间戳 (ms)       */
} pir_handle_t;

/*-------------------------------------------functions------------------------------------------*/

/**
* @brief  初始化 PIR 传感器
* @param  pir    PIR 句柄指针
* @param  port   GPIO 端口 (e.g. GPIOA, GPIOB, GPIOC)
* @param  pin    GPIO 引脚 (e.g. GPIO_PIN_5)
* @note   初始化后默认: 状态 IDLE, 去抖 50ms, 无回调
*         使用前请确保对应 GPIO 端口时钟已使能并在 gpio_init() 中配置引脚
*/
void pir_init(pir_handle_t *pir, GPIO_t *port, uint32_t pin);

/**
* @brief  设置 PIR 状态变化回调函数
* @param  pir  PIR 句柄指针
* @param  cb   回调函数指针 (NULL = 取消回调)
*/
void pir_set_callback(pir_handle_t *pir, pir_callback_t cb);

/**
* @brief  设置去抖时间
* @param  pir  PIR 句柄指针
* @param  debounce_ms  去抖时间 (ms), 默认 50ms
*/
void pir_set_debounce(pir_handle_t *pir, uint32_t debounce_ms);

/**
* @brief  获取当前 PIR 检测状态（已去抖）
* @param  pir  PIR 句柄指针
* @retval pir_state_t  当前状态
*/
pir_state_t pir_get_state(pir_handle_t *pir);

/**
* @brief  获取原始 GPIO 电平状态（无去抖）
* @param  pir  PIR 句柄指针
* @retval pir_state_t  当前原始状态
*/
pir_state_t pir_get_raw_state(pir_handle_t *pir);

/**
* @brief  PIR 状态机处理（需在主循环或定时中断中周期性调用）
* @param  pir      PIR 句柄指针
* @param  tick_ms  系统毫秒计数器当前值
* @note   此函数执行: GPIO 读取 -> 去抖滤波 -> 状态确认 -> 回调触发
*/
void pir_process(pir_handle_t *pir, uint32_t tick_ms);

#ifdef __cplusplus
}
#endif

#endif /* __PIR_BSP_H */
