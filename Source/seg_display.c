/************************************************************************************************/
/**
* @file               seg_display.c
* @brief              5-Pin Charlieplexed 数码管驱动实现
*
* @note               原理:
*                     5 个 GPIO 通过三态切换 (LOW/HIGH/Hi-Z) 驱动 18 个 LED 段
*                     每个段跨接在两个引脚之间, 电流方向决定点亮的段
*                     扫描周期 18 步, 每步驱动一个段
*
*                     引脚映射 (GPIOB):
*                       LED1 → PB0, LED2 → PB1, LED3 → PB2, LED4 → PB3, LED5 → PB4
*
*                     位数序:
*                       ram[0]=DIG1(仅B,C段) ram[1]=DIG2(全段)
*                       ram[2]=DIG3(全段)     ram[3]=DIG4(仅A,B段)
**************************************************************************************************
*/

#include "seg_display.h"

/* ---- 段码表 (共阳: 位=1 该段点亮) ---- */
#define SEG_A  0x01
#define SEG_B  0x02
#define SEG_C  0x04
#define SEG_D  0x08
#define SEG_E  0x10
#define SEG_F  0x20
#define SEG_G  0x40

static const uint8_t seg_code[11] = {
    SEG_A|SEG_B|SEG_C|SEG_D|SEG_E|SEG_F,            /* 0 */
    SEG_B|SEG_C,                                      /* 1 */
    SEG_A|SEG_B|SEG_D|SEG_E|SEG_G,                    /* 2 */
    SEG_A|SEG_B|SEG_C|SEG_D|SEG_G,                    /* 3 */
    SEG_B|SEG_C|SEG_F|SEG_G,                          /* 4 */
    SEG_A|SEG_C|SEG_D|SEG_F|SEG_G,                    /* 5 */
    SEG_A|SEG_C|SEG_D|SEG_E|SEG_F|SEG_G,              /* 6 */
    SEG_A|SEG_B|SEG_C,                                /* 7 */
    SEG_A|SEG_B|SEG_C|SEG_D|SEG_E|SEG_F|SEG_G,        /* 8 */
    SEG_A|SEG_B|SEG_C|SEG_D|SEG_F|SEG_G,              /* 9 */
    SEG_A|SEG_D|SEG_E|SEG_F|SEG_G,                    /* E (错误/空) */
};

/* ---- 扫描表: {low_pin(0-4), high_pin(0-4), ram_index(0-3), seg_bit} ---- */
static const uint8_t scan_tab[SEG_SCAN_STEPS][4] = {
    {3, 2, 0, SEG_B},  /* DIG1-B: LED4→LED3 */
    {3, 1, 0, SEG_C},  /* DIG1-C: LED4→LED2 */
    {2, 1, 1, SEG_A},  /* DIG2-A: LED3→LED2 */
    {1, 2, 1, SEG_B},  /* DIG2-B: LED2→LED3 */
    {2, 3, 1, SEG_C},  /* DIG2-C: LED3→LED4 */
    {1, 3, 1, SEG_D},  /* DIG2-D: LED2→LED4 */
    {1, 4, 1, SEG_E},  /* DIG2-E: LED2→LED5 */
    {2, 4, 1, SEG_F},  /* DIG2-F: LED3→LED5 */
    {3, 4, 1, SEG_G},  /* DIG2-G: LED4→LED5 */
    {1, 0, 2, SEG_A},  /* DIG3-A: LED2→LED1 */
    {0, 1, 2, SEG_B},  /* DIG3-B: LED1→LED2 */
    {2, 0, 2, SEG_C},  /* DIG3-C: LED3→LED1 */
    {0, 2, 2, SEG_D},  /* DIG3-D: LED1→LED3 */
    {3, 0, 2, SEG_E},  /* DIG3-E: LED4→LED1 */
    {0, 3, 2, SEG_F},  /* DIG3-F: LED1→LED4 */
    {0, 4, 2, SEG_G},  /* DIG3-G: LED1→LED5 */
    {4, 2, 3, SEG_A},  /* DIG4-A: LED5→LED3 (K1) */
    {4, 1, 3, SEG_B},  /* DIG4-B: LED5→LED2 (K2) */
};

/* GPIOB pin bit positions */
#define PB0  0
#define PB1  1
#define PB2  2
#define PB3  3
#define PB4  4

/* Clear MODE bits for PB0-PB4 (2 bits each = 10 bits, mask 0x3FF) */
#define MODE_CLR_MASK  ((uint32_t)~(0x3FFUL))

/*===========================================================================*/

void seg_init(seg_display_t *seg, GPIO_t *ports[], uint32_t pins[])
{
    uint8_t i;
    if (seg == NULL) return;

    for (i = 0; i < 5; i++)
    {
        seg->cfg.port[i] = ports[i];
        seg->cfg.pin[i]  = pins[i];
    }

    seg->value          = 0;
    seg->scan_step      = 0;
    seg->last_scan_tick = 0;

    /* 初始: digits 全灭 */
    seg->digits[0] = 0;
    seg->digits[1] = 0;
    seg->digits[2] = 0;
    seg->digits[3] = 0;

    /* 所有引脚初始化为输出推挽 LOW (熄灭) */
    for (i = 0; i < 5; i++)
    {
        std_gpio_set_pin_mode(ports[i], pins[i], GPIO_MODE_OUTPUT);
        std_gpio_reset_pin(ports[i], pins[i]);
    }
}

void seg_set_value(seg_display_t *seg, uint16_t value)
{
    uint8_t d1, d2, d3;  /* 百位、十位、个位 */

    if (seg == NULL) return;

    if (value > 100U) value = 0U;
    seg->value = value;

    d1 = (uint8_t)(value / 100U);           /* 百位 */
    d2 = (uint8_t)((value / 10U) % 10U);    /* 十位 */
    d3 = (uint8_t)(value % 10U);            /* 个位 */

    /*
     * 位数分配:
     *   DIG1 (ram[0]): 仅 B/C 段 — 百位的 "1" (d1=1 时点亮 B,C)
     *   DIG2 (ram[1]): 全段 — 十位 (value<100 显示十位, value=100 显示 0)
     *   DIG3 (ram[2]): 全段 — 个位
     *   DIG4 (ram[3]): 仅 A/B 段 — 不使用 (灭)
     */
    seg->digits[0] = (d1 == 1U) ? (SEG_B | SEG_C) : 0U;  /* 1 或 空 */
    seg->digits[1] = seg_code[d2];
    seg->digits[2] = seg_code[d3];
    seg->digits[3] = 0U;  /* DIG4 不使用 */
}

void seg_set_digits(seg_display_t *seg, uint8_t d1, uint8_t d2, uint8_t d3, uint8_t k1k2)
{
    if (seg == NULL) return;

    /* DIG1 (百位): 仅 B/C 段, 只有 1 可显示 */
    if (d1 == 1U)
        seg->digits[0] = SEG_B | SEG_C;
    else
        seg->digits[0] = 0U;

    /* DIG2 (十位): 全段 */
    if (d2 <= 9U)
        seg->digits[1] = seg_code[d2];
    else
        seg->digits[1] = 0U;  /* 灭 */

    /* DIG3 (个位): 全段 */
    if (d3 <= 9U)
        seg->digits[2] = seg_code[d3];
    else
        seg->digits[2] = 0U;

    /* DIG4 (K1/K2): A/B 段 */
    {
        uint8_t k_seg = 0U;
        if (k1k2 & 0x01U) k_seg |= SEG_A;   /* K1 */
        if (k1k2 & 0x02U) k_seg |= SEG_B;   /* K2 */
        seg->digits[3] = k_seg;
    }
}

void seg_all_off(seg_display_t *seg)
{
    if (seg == NULL) return;
    seg->digits[0] = 0U;
    seg->digits[1] = 0U;
    seg->digits[2] = 0U;
    seg->digits[3] = 0U;
}

void seg_scan(seg_display_t *seg, uint32_t loop_tick)
{
    uint8_t  lo, hi, dig, bit;
    uint32_t mode_val;

    if (seg == NULL) return;

    /* 扫描间隔控制 */
    if ((loop_tick - seg->last_scan_tick) < SEG_SCAN_INTERVAL)
        return;
    seg->last_scan_tick = loop_tick;

    lo  = scan_tab[seg->scan_step][0];
    hi  = scan_tab[seg->scan_step][1];
    dig = scan_tab[seg->scan_step][2];
    bit = scan_tab[seg->scan_step][3];

    /* 步骤 1: 所有引脚设为输入 (Hi-Z) */
    GPIOB->MODE &= MODE_CLR_MASK;

    /* 步骤 2: 清零所有引脚 ODR (防止切换输出时残留电平鬼影) */
    GPIOB->BR = 0x1FUL;

    /* 步骤 3: 该段需要点亮 → 预置 ODR 再切输出 */
    if (seg->digits[dig] & bit)
    {
        /* 预置 hi 的 ODR=1, lo 的 ODR=0 (步骤2已清零), 均在输入模式下操作 */
        GPIOB->BSR = (1UL << hi);

        /* 同时将 lo 和 hi 切为输出 (单次寄存器写入, 避免中间态) */
        mode_val  = GPIOB->MODE;
        mode_val &= ~((3UL << (lo * 2U)) | (3UL << (hi * 2U)));
        mode_val |=  ((1UL << (lo * 2U)) | (1UL << (hi * 2U)));
        GPIOB->MODE = mode_val;
    }

    /* 步骤 3: 推进扫描步 */
    if (++seg->scan_step >= SEG_SCAN_STEPS)
        seg->scan_step = 0;
}
