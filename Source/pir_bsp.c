/************************************************************************************************/
/**
* @file               pir_bsp.c
* @brief              PIR (Passive Infrared) 传感器驱动实现
*
* @note               基于句柄模式，支持多实例
*                     去抖算法: 信号需连续保持 debounce_ms 毫秒才确认状态变化
*
**************************************************************************************************
* @attention
* Copyright (c) 2026. All rights reserved.
*
**************************************************************************************************
*/

/*------------------------------------------includes--------------------------------------------*/
#include "pir_bsp.h"

/*-------------------------------------------functions------------------------------------------*/

/**
* @brief  初始化 PIR 传感器
*/
void pir_init(pir_handle_t *pir, GPIO_t *port, uint32_t pin)
{
    if (pir == NULL)
    {
        return;
    }

    pir->port           = port;
    pir->pin            = pin;
    pir->state          = PIR_STATE_IDLE;
    pir->raw_state      = PIR_STATE_IDLE;
    pir->pending_state  = PIR_STATE_IDLE;
    pir->callback       = NULL;
    pir->debounce_ms    = PIR_DEFAULT_DEBOUNCE_MS;
    pir->last_change_ms = 0;
}

/**
* @brief  设置 PIR 状态变化回调函数
*/
void pir_set_callback(pir_handle_t *pir, pir_callback_t cb)
{
    if (pir != NULL)
    {
        pir->callback = cb;
    }
}

/**
* @brief  设置去抖时间
*/
void pir_set_debounce(pir_handle_t *pir, uint32_t debounce_ms)
{
    if (pir != NULL)
    {
        pir->debounce_ms = debounce_ms;
    }
}

/**
* @brief  获取当前 PIR 检测状态（已去抖）
*/
pir_state_t pir_get_state(pir_handle_t *pir)
{
    if (pir == NULL)
    {
        return PIR_STATE_ERROR;
    }
    return pir->state;
}

/**
* @brief  获取原始 GPIO 电平状态（无去抖）
*/
pir_state_t pir_get_raw_state(pir_handle_t *pir)
{
    if (pir == NULL)
    {
        return PIR_STATE_ERROR;
    }

    /* 读取 GPIO 输入电平 */
    if (std_gpio_get_input_pin(pir->port, pir->pin))
    {
        pir->raw_state = PIR_STATE_DETECTED;
    }
    else
    {
        pir->raw_state = PIR_STATE_IDLE;
    }

    return pir->raw_state;
}

/**
* @brief  PIR 状态机处理（需在主循环或定时中断中周期性调用）
*
* @note   去抖逻辑:
*         1. 读取当前 GPIO 原始电平
*         2. 如果与 pending_state 不同，记录变化时间戳
*         3. 如果连续保持超过 debounce_ms，确认新状态
*         4. 状态确认后触发回调
*/
void pir_process(pir_handle_t *pir, uint32_t tick_ms)
{
    pir_state_t current_raw;

    if (pir == NULL)
    {
        return;
    }

    /* 步骤 1: 读取当前 GPIO 原始电平 */
    if (std_gpio_get_input_pin(pir->port, pir->pin))
    {
        current_raw = PIR_STATE_DETECTED;
    }
    else
    {
        current_raw = PIR_STATE_IDLE;
    }

    /* 步骤 2: 检测电平变化 */
    if (current_raw != pir->pending_state)
    {
        /* 记录新状态和时间戳 */
        pir->pending_state  = current_raw;
        pir->last_change_ms = tick_ms;
        return;  /* 等待 debounce_ms 后再确认 */
    }

    /* 步骤 3: 检查去抖时间是否满足 */
    if (pir->pending_state == pir->state)
    {
        /* 待确认状态与当前状态相同，无需更新 */
        return;
    }

    if ((tick_ms - pir->last_change_ms) >= pir->debounce_ms)
    {
        /* 步骤 4: 去抖通过，确认新状态 */
        pir->state = pir->pending_state;

        /* 触发回调 */
        if (pir->callback != NULL)
        {
            pir->callback(pir->state);
        }
    }
}
