/************************************************************************************************/
/**
* @file               seg_display2.c
* @brief              5-Pin Charlieplexed 数码管驱动 v2 — 引脚可跨端口, 直接寄存器操作
*
* @note               与 v1 同速, 但支持引脚分散在 GPIOA/B/C
*                     通过 SEG_LEDx_PORT / SEG_LEDx_PIN 宏配置
**************************************************************************************************
*/

#include "seg_display2.h"

/* ---- 引脚表 ---- */
static GPIO_t* const led_port[5] = {
    SEG2_LED1_PORT, SEG2_LED2_PORT, SEG2_LED3_PORT, SEG2_LED4_PORT, SEG2_LED5_PORT
};
static const uint32_t led_pin[5] = {
    SEG2_LED1_PIN, SEG2_LED2_PIN, SEG2_LED3_PIN, SEG2_LED4_PIN, SEG2_LED5_PIN
};

/* 每个引脚在端口内的位号 (0~7) 及 MODE 清除掩码 */
static uint8_t  pin_bit[5];
static uint32_t pin_mode_msk[5];   /* (3 << (bit*2)) 一位掩码       */
static uint32_t port_mode_clr[3];  /* 各端口 MODE 全清掩码          */
static uint32_t port_br_msk[3];    /* 各端口 BR 全清掩码            */
static GPIO_t  *port_ptr[3] = {GPIOA, GPIOB, GPIOC};

/* ---- 段码表 ---- */
static const uint8_t seg2_code[11] = {
    SEG2_A|SEG2_B|SEG2_C|SEG2_D|SEG2_E|SEG2_F,
    SEG2_B|SEG2_C,
    SEG2_A|SEG2_B|SEG2_D|SEG2_E|SEG2_G,
    SEG2_A|SEG2_B|SEG2_C|SEG2_D|SEG2_G,
    SEG2_B|SEG2_C|SEG2_F|SEG2_G,
    SEG2_A|SEG2_C|SEG2_D|SEG2_F|SEG2_G,
    SEG2_A|SEG2_C|SEG2_D|SEG2_E|SEG2_F|SEG2_G,
    SEG2_A|SEG2_B|SEG2_C,
    SEG2_A|SEG2_B|SEG2_C|SEG2_D|SEG2_E|SEG2_F|SEG2_G,
    SEG2_A|SEG2_B|SEG2_C|SEG2_D|SEG2_F|SEG2_G,
    SEG2_A|SEG2_D|SEG2_E|SEG2_F|SEG2_G,
};

/* ---- 扫描表 ---- */
static const uint8_t scan2_tab[SEG2_SCAN_STEPS][4] = {
    {3, 2, 0, SEG2_B},  {3, 1, 0, SEG2_C},
    {2, 1, 1, SEG2_A},  {1, 2, 1, SEG2_B},  {2, 3, 1, SEG2_C},
    {1, 3, 1, SEG2_D},  {1, 4, 1, SEG2_E},  {2, 4, 1, SEG2_F},
    {3, 4, 1, SEG2_G},
    {1, 0, 2, SEG2_A},  {0, 1, 2, SEG2_B},  {2, 0, 2, SEG2_C},
    {0, 2, 2, SEG2_D},  {3, 0, 2, SEG2_E},  {0, 3, 2, SEG2_F},
    {0, 4, 2, SEG2_G},
    {4, 2, 3, SEG2_A},  {4, 1, 3, SEG2_B},
};

/*===========================================================================*/

static uint8_t pin_pos(uint32_t pin)
{
    /* GPIO_PIN_x → bit position 0~7 */
    if      (pin & 0x0001U) return 0;
    else if (pin & 0x0002U) return 1;
    else if (pin & 0x0004U) return 2;
    else if (pin & 0x0008U) return 3;
    else if (pin & 0x0010U) return 4;
    else if (pin & 0x0020U) return 5;
    else if (pin & 0x0040U) return 6;
    else                    return 7;
}

static uint8_t port_idx(GPIO_t *p)
{
    if      (p == GPIOA) return 0;
    else if (p == GPIOB) return 1;
    else                 return 2;
}

void seg2_init(seg2_display_t *seg)
{
    uint8_t i, pi;
    if (seg == NULL) return;

    seg->scan_step      = 0;
    seg->last_scan_tick = 0;
    seg->digits[0] = seg->digits[1] = seg->digits[2] = seg->digits[3] = 0;

    /* 清零端口掩码 */
    port_mode_clr[0] = port_mode_clr[1] = port_mode_clr[2] = 0;
    port_br_msk[0]  = port_br_msk[1]  = port_br_msk[2]  = 0;

    for (i = 0; i < 5; i++)
    {
        pi = port_idx(led_port[i]);
        pin_bit[i]      = pin_pos(led_pin[i]);
        pin_mode_msk[i] = 3UL << (pin_bit[i] * 2U);               /* MODE 位掩码 */
        port_mode_clr[pi] |= pin_mode_msk[i];                     /* 端口累计 MODE 清 */
        port_br_msk[pi]   |= led_pin[i];                          /* 端口累计 BR 掩码 */

        /* 初始化引脚为输出 LOW */
        led_port[i]->MODE = (led_port[i]->MODE & ~pin_mode_msk[i])
                          | (1UL << (pin_bit[i] * 2U));            /* 输出模式 */
        led_port[i]->BR   = led_pin[i];                            /* LOW */
    }
}

void seg2_set_digits(seg2_display_t *seg, uint8_t d1, uint8_t d2, uint8_t d3, uint8_t k1k2)
{
    if (seg == NULL) return;
    seg->digits[0] = (d1 == 1U) ? (SEG2_B | SEG2_C) : 0U;
    seg->digits[1] = (d2 <= 9U) ? seg2_code[d2] : 0U;
    seg->digits[2] = (d3 <= 9U) ? seg2_code[d3] : 0U;
    {
        uint8_t k = 0U;
        if (k1k2 & 1U) k |= SEG2_A;
        if (k1k2 & 2U) k |= SEG2_B;
        seg->digits[3] = k;
    }
}

void seg2_set_value(seg2_display_t *seg, uint16_t value)
{
    uint8_t d1, d2, d3;
    if (seg == NULL) return;
    if (value > 100U) value = 0U;
    d1 = (uint8_t)(value / 100U);
    d2 = (uint8_t)((value / 10U) % 10U);
    d3 = (uint8_t)(value % 10U);
    seg2_set_digits(seg, d1, d2, d3, 0);
}

void seg2_all_off(seg2_display_t *seg)
{
    if (seg) seg->digits[0] = seg->digits[1] = seg->digits[2] = seg->digits[3] = 0U;
}

void seg2_scan(seg2_display_t *seg, uint32_t loop_tick)
{
    uint8_t lo, hi, dig, bit, p;

    if (seg == NULL) return;
    if ((loop_tick - seg->last_scan_tick) < SEG2_SCAN_INTERVAL) return;
    seg->last_scan_tick = loop_tick;

    lo  = scan2_tab[seg->scan_step][0];
    hi  = scan2_tab[seg->scan_step][1];
    dig = scan2_tab[seg->scan_step][2];
    bit = scan2_tab[seg->scan_step][3];

    /* ---- 步骤1: 全部引脚 → 输入 Hi-Z (按端口写入) ---- */
    for (p = 0; p < 3; p++)
        if (port_mode_clr[p])
            port_ptr[p]->MODE &= ~port_mode_clr[p];

    /* ---- 步骤2: 全部引脚 ODR → 0 (防鬼影) ---- */
    for (p = 0; p < 3; p++)
        if (port_br_msk[p])
            port_ptr[p]->BR = port_br_msk[p];

    /* ---- 步骤3: 该段点亮时 → lo=LOW, hi=HIGH ---- */
    if (seg->digits[dig] & bit)
    {
        /* 预置 hi 的 ODR=1 (输入模式不影响引脚电平) */
        led_port[hi]->BSR = led_pin[hi];

        /* lo + hi 切为输出 */
        led_port[lo]->MODE = (led_port[lo]->MODE & ~pin_mode_msk[lo])
                           | (1UL << (pin_bit[lo] * 2U));
        led_port[hi]->MODE = (led_port[hi]->MODE & ~pin_mode_msk[hi])
                           | (1UL << (pin_bit[hi] * 2U));
    }

    /* ---- 步骤4: 推进扫描步 ---- */
    if (++seg->scan_step >= SEG2_SCAN_STEPS)
        seg->scan_step = 0;
}
