/************************************************************************************************/
/**
* @file               pwm_dac.h
* @brief              PWM DAC 驱动 — 硬件 PWM + RC 滤波 → 模拟电压
*
* @note               PB5 → TIM3_CH3, PWM 频率 1kHz, 12-bit 分辨率
*                     外接 RC: PB5 → R(1k) → ADC_IN → C(10uF) → GND
**************************************************************************************************
*/

#ifndef __PWM_DAC_H
#define __PWM_DAC_H

#include "ciu32f003_std_gpio.h"
#include "ciu32f003_std_tim.h"

#ifdef __cplusplus
extern "C" {
#endif

#define PWM_DAC_ARR      4095U    /* 12-bit 分辨率, 匹配 ADC */
#define PWM_DAC_STEP_MS  10U      /* 每步间隔 (loop ticks) */
#define PWM_DAC_STEP_INTERVAL 1000U  /* ~10ms @ 100kHz */

void pwm_dac_init(void);
void pwm_dac_set(uint16_t duty);   /* 0~4095 */
void pwm_dac_sweep(uint32_t loop_tick);  /* 自动三角波扫描 */

#ifdef __cplusplus
}
#endif

#endif /* __PWM_DAC_H */
