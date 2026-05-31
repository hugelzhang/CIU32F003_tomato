/************************************************************************************************/
/**
* @file               adc_bsp.h
* @brief              ADC 电压采样驱动 (非阻塞)
*
* @note               ADC_IN0 → PB1, 12-bit, 外部需分压电阻 (0-5V → 0-2.5V)
**************************************************************************************************
*/

#ifndef __ADC_BSP_H
#define __ADC_BSP_H

#include "ciu32f003_std_adc.h"

#ifdef __cplusplus
extern "C" {
#endif

void adc_init(void);
uint16_t adc_read_raw(void);

/**
* @brief  读取 ADC 并换算为电压 (mV)
* @retval 电压值 (mV), 0~5000
* @note   外部需 2:1 分压 (如 10k+10k), Vref=3.3V
*/
uint16_t adc_read_mv(void);

#ifdef __cplusplus
}
#endif

#endif /* __ADC_BSP_H */
