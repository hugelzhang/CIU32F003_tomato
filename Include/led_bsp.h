/************************************************************************************************/
/**
* @file               led_bsp.h
* @brief              LED 驱动头文件
*
* @note               句柄模式设计，支持多实例、可移植
*                     支持模式: 常亮、常灭、闪烁、呼吸灯
*                     呼吸灯使用软件 PWM，无需硬件定时器，任意 GPIO 均可
*                     扩展: 新增 LED 只需创建新的句柄实例
*
**************************************************************************************************
* @attention
* Copyright (c) 2026. All rights reserved.
*
**************************************************************************************************
*/

#ifndef __LED_BSP_H
#define __LED_BSP_H

/*------------------------------------------includes--------------------------------------------*/
#include "ciu32f003_std_gpio.h"

#ifdef __cplusplus
extern "C" {
#endif

/*--------------------------------------------define--------------------------------------------*/

/** @brief 默认闪烁周期 (ms) — 亮/灭各半 */
#define LED_DEFAULT_BLINK_PERIOD_MS     500U

/** @brief 默认呼吸周期 (ms) — 暗→亮→暗 完整周期 */
#define LED_DEFAULT_BREATH_PERIOD_MS    3000U

/** @brief 软件 PWM 分辨率 (步数/周期) */
#define LED_PWM_RESOLUTION              100U

/*-----------------------------------------type define------------------------------------------*/

/**
* @brief  LED 工作模式枚举
*/
typedef enum
{
    LED_MODE_OFF       = 0,          /**< 熄灭                       */
    LED_MODE_ON        = 1,          /**< 常亮                       */
    LED_MODE_BLINK     = 2,          /**< 闪烁（周期可配）           */
    LED_MODE_BREATHING = 3           /**< 呼吸灯（软件 PWM）         */
} led_mode_t;

/**
* @brief  LED 句柄结构体
* @note   每个 LED 实例需定义一个此结构体变量
*         呼吸灯使用软件 PWM，无需任何硬件定时器
*/
typedef struct
{
    /* ---- 硬件配置 ---- */
    GPIO_t         *port;              /**< GPIO 端口                  */
    uint32_t        pin;               /**< GPIO 引脚号                */

    /* ---- 模式参数 ---- */
    led_mode_t      mode;              /**< 当前工作模式                */
    uint32_t        blink_period_ms;   /**< 闪烁周期 (ms)              */
    uint32_t        breath_period_ms;  /**< 呼吸周期 (ms)              */

    /* ---- 内部状态 (用户无需关心) ---- */
    uint32_t        last_ms;           /**< 上次处理的时间戳 (ms)       */
    uint8_t         blink_state;       /**< 闪烁当前状态 (0=灭, 1=亮)  */
    uint16_t        soft_pwm_phase;    /**< 软件 PWM 相位 (0~PWM_RES-1) */
    uint16_t        breath_envelope;   /**< 呼吸当前亮度 (0~PWM_RES)    */
    uint16_t        breath_phase;      /**< 呼吸包络相位 (0~CYCLE-1)   */
    uint32_t        breath_tick;       /**< 呼吸/闪烁 预分频计数器       */
    int8_t          breath_dir;        /**< 呼吸方向 (1=增亮, -1=变暗)  */
} led_handle_t;

/*-------------------------------------------functions------------------------------------------*/

/**
* @brief  初始化 LED
* @param  led   LED 句柄指针
* @param  port  GPIO 端口 (e.g. GPIOA)
* @param  pin   GPIO 引脚 (e.g. GPIO_PIN_6)
* @note   使用前请确保 GPIO 端口时钟已使能、引脚已配置为推挽输出
*/
void led_init(led_handle_t *led, GPIO_t *port, uint32_t pin);

/**
* @brief  设置 LED 工作模式
* @param  led   LED 句柄指针
* @param  mode  目标模式
*               @arg LED_MODE_OFF       熄灭
*               @arg LED_MODE_ON        常亮
*               @arg LED_MODE_BLINK     闪烁
*               @arg LED_MODE_BREATHING 呼吸灯（软件 PWM）
*/
void led_set_mode(led_handle_t *led, led_mode_t mode);

/**
* @brief  设置闪烁周期
* @param  led        LED 句柄指针
* @param  period_ms  完整闪烁周期 (ms), 亮/灭各占一半
*/
void led_set_blink_period(led_handle_t *led, uint32_t period_ms);

/**
* @brief  设置呼吸周期
* @param  led        LED 句柄指针
* @param  period_ms  完整呼吸周期 (ms), 暗→亮→暗
*/
void led_set_breath_period(led_handle_t *led, uint32_t period_ms);

/**
* @brief  获取当前 LED 模式
* @param  led  LED 句柄指针
* @retval led_mode_t  当前模式
*/
led_mode_t led_get_mode(led_handle_t *led);

/**
* @brief  LED 状态机处理（需在主循环中高频调用以保证呼吸灯平滑）
* @param  led      LED 句柄指针
* @param  tick_ms  系统毫秒计数器当前值
* @note   调用频率: 闪烁模式 ≥ 10Hz, 呼吸模式 ≥ 1kHz (建议主循环中每次循环都调用)
*/
void led_process(led_handle_t *led, uint32_t tick_ms);

#ifdef __cplusplus
}
#endif

#endif /* __LED_BSP_H */
