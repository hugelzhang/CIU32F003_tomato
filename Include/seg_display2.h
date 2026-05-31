/************************************************************************************************/
/**
* @file               seg_display2.h
* @brief              5-Pin Charlieplexed 数码管驱动 v2 — 引脚可跨端口
*
* @note               与 seg_display.h 的区别:
*                     - v1: 5 引脚必须同端口, 直接写寄存器 (高速)
*                     - v2: 5 引脚可任意分布在 GPIOA/B/C, 用 STD 库函数 (灵活)
*
*                     使用前定义以下 5 组宏 (每组含 PORT 和 PIN):
*                       #define SEG_LED1_PORT  GPIOB
*                       #define SEG_LED1_PIN   GPIO_PIN_0
*                       #define SEG_LED2_PORT  GPIOB
*                       #define SEG_LED2_PIN   GPIO_PIN_1
*                       ...
*                       #define SEG_LED5_PORT  GPIOB
*                       #define SEG_LED5_PIN   GPIO_PIN_4
*
*                     通过 #define USE_SEG_DISPLAY_V2 选择此版本
**************************************************************************************************
*/

#ifndef __SEG_DISPLAY2_H
#define __SEG_DISPLAY2_H

#include "ciu32f003_std_gpio.h"

#ifdef __cplusplus
extern "C" {
#endif

/*===========================================================================
 * 引脚配置 — 见 seg2_pin_config.h
 *===========================================================================*/
#include "seg2_pin_config.h"

/*===========================================================================
 * 驱动参数
 *===========================================================================*/
#define SEG2_SCAN_STEPS     18U
#define SEG2_SCAN_INTERVAL  10U    /* 100us @ 100kHz */

/* ---- 段码 ---- */
#define SEG2_A  0x01
#define SEG2_B  0x02
#define SEG2_C  0x04
#define SEG2_D  0x08
#define SEG2_E  0x10
#define SEG2_F  0x20
#define SEG2_G  0x40

/* ---- 句柄 ---- */
typedef struct {
    uint8_t  digits[4];
    uint8_t  scan_step;
    uint32_t last_scan_tick;
} seg2_display_t;

/* ---- API ---- */
void seg2_init(seg2_display_t *seg);
void seg2_set_digits(seg2_display_t *seg, uint8_t d1, uint8_t d2, uint8_t d3, uint8_t k1k2);
void seg2_set_value(seg2_display_t *seg, uint16_t value);
void seg2_all_off(seg2_display_t *seg);
void seg2_scan(seg2_display_t *seg, uint32_t loop_tick);

#ifdef __cplusplus
}
#endif

#endif /* __SEG_DISPLAY2_H */
