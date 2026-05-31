/************************************************************************************************/
/**
* @file               seg_display.h
* @brief              5-Pin Charlieplexed 数码管驱动 (非阻塞扫描)
*
* @note               适用 YXAB18121-6BW24 / KH1209 等 5 引脚 LED 数码屏
*                     原理: 5 个 GPIO 三态 (LOW/HIGH/Hi-Z), 18 步扫描
*                          最多驱动 5×4=20 个独立 LED 段
*
*                     显示位数: 4 位 (DIG1仅B/C段, DIG2/3全段, DIG4仅A/B段)
*                     段码表: 共阳极 (LOW=亮, 两引脚间电位差驱动)
**************************************************************************************************
*/

#ifndef __SEG_DISPLAY_H
#define __SEG_DISPLAY_H

#include "ciu32f003_std_gpio.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---- 扫描步数 ---- */
#define SEG_SCAN_STEPS      18U

/* ---- 扫描间隔 (loop ticks, ~2ms) ---- */
#define SEG_SCAN_INTERVAL   40U    /* 40 ticks/步, 18步 ≈ 7ms, ~140Hz */

/* ---- 每个引脚对应的 GPIO 端口/引脚 ---- */
typedef struct {
    GPIO_t  *port[5];    /* LED1~LED5 对应的 GPIO 端口 */
    uint32_t pin[5];     /* LED1~LED5 对应的 GPIO 引脚 */
} seg_pin_config_t;

/* ---- 句柄 ---- */
typedef struct {
    seg_pin_config_t cfg;           /* 引脚配置                    */
    uint16_t         value;         /* 当前显示值 (0~100)           */
    uint8_t          digits[4];     /* 4 位段码缓存                 */
    uint8_t          scan_step;     /* 当前扫描步 (0~17)            */
    uint32_t         last_scan_tick;/* 上次扫描时刻                  */
} seg_display_t;

/* ---- API ---- */

/**
* @brief  初始化数码管
* @param  seg    句柄
* @param  ports  5 个 GPIO 端口数组 (对应 LED1~LED5)
* @param  pins   5 个 GPIO 引脚数组 (对应 LED1~LED5)
* @note   调用前确保 GPIO 时钟已使能, 引脚配置由内部自动管理
*/
void seg_init(seg_display_t *seg, GPIO_t *ports[], uint32_t pins[]);

/**
* @brief  设置显示值 (0~100, 自动分解百十个位)
* @param  seg    句柄
* @param  value  0~100
*/
void seg_set_value(seg_display_t *seg, uint16_t value);

/**
* @brief  直接设置 4 位段码 (原始控制)
* @param  seg  句柄
* @param  d1   百位字符 (0~9) 或 0xFF=灭, DIG1 仅 B/C 段有效
* @param  d2   十位字符 (0~9) 或 0xFF=灭, DIG2 全段
* @param  d3   个位字符 (0~9) 或 0xFF=灭, DIG3 全段
* @param  k1k2 bit0=K1(SEG_A), bit1=K2(SEG_B), 用于 DIG4
*/
void seg_set_digits(seg_display_t *seg, uint8_t d1, uint8_t d2, uint8_t d3, uint8_t k1k2);
void seg_all_off(seg_display_t *seg);

/**
* @brief  扫描驱动 (需在主循环中高频调用)
* @param  seg      句柄
* @param  loop_tick 主循环计数器
*/
void seg_scan(seg_display_t *seg, uint32_t loop_tick);

#ifdef __cplusplus
}
#endif

#endif /* __SEG_DISPLAY_H */
