/************************************************************************************************/
/**
* @file               common.h
* @author             MCU Ecosystem Development Team
* @brief              COMMONͷ�ļ���
*                           
*
**************************************************************************************************
* @attention
* Copyright (c) CEC Huada Electronic Design Co.,Ltd. All rights reserved.
*
**************************************************************************************************
*/

/* ����ͷ�ļ��ظ����� */
#ifndef COMMON_H
#define COMMON_H

#ifdef __cplusplus
extern "C" {
#endif

/*------------------------------------------includes--------------------------------------------*/
#include "ciu32f003_std.h"

/*-------------------------------------------functions------------------------------------------*/
void system_clock_config(void);
void gpio_init(void);
void uart_init(void);
void nvic_init(void);
void systick_init(void);
uint32_t get_systick_ms(void);
    
#ifdef __cplusplus
}
#endif

#endif /* COMMON_H */

