/************************************************************************************************/
/**
* @file               main.c
* @brief              番茄工作钟 25min工作 + 5min休息
*                     KEY2短按=启动, 长按=跳过, 震动=启动暂停
*                     LED2=工作指示, LED3=休息指示, 继电器=台灯
**************************************************************************************************
*/
#include "main.h"
#include "common.h"
#include "seg_display.h"
#include "key_bsp.h"
#include "led_bsp.h"
#include "relay_bsp.h"
#include "vib_bsp.h"
#include "uart_bsp.h"
#include "tomato.h"

static seg_display_t  g_seg;
static key_handle_t   g_key;
static led_handle_t   g_led2, g_led3;
static relay_handle_t g_relay;
static vib_handle_t   g_vib;
static tomato_t       g_tomato;
static volatile uint32_t g_tick = 0;

static void uart_puts(const char *s) { while (*s) uart_send_byte((uint8_t)*s++); }
static void uart_put_dec(uint16_t n) {
    if (n>=100U) uart_send_byte('0'+(uint8_t)(n/100U));
    if (n>=10U)  uart_send_byte('0'+(uint8_t)((n/10U)%10U));
    uart_send_byte('0'+(uint8_t)(n%10U));
}

/* ---- 回调 ---- */
static void key_cb(key_event_t e)
{
    if (e == KEY_EVENT_LONG_PRESS)
        tomato_cmd(&g_tomato, TOMATO_CMD_SKIP);
    else if (e == KEY_EVENT_SHORT_PRESS)
        tomato_cmd(&g_tomato, TOMATO_CMD_START);
}

static void vib_cb(void)
{
    tomato_cmd(&g_tomato, TOMATO_CMD_START);
}

int main(void)
{
    uint8_t pr = 0xFF, ps = 0xFF;

    system_clock_config();
    gpio_init();
    uart_init();
    nvic_init();

    /* 数码管 */
    { GPIO_t *sp[5]={GPIOB,GPIOB,GPIOB,GPIOB,GPIOB};
      uint32_t si[5]={GPIO_PIN_0,GPIO_PIN_1,GPIO_PIN_2,GPIO_PIN_3,GPIO_PIN_4};
      seg_init(&g_seg, sp, si); seg_set_value(&g_seg, 25); }

    /* LED */
    led_init(&g_led2, GPIOA, GPIO_PIN_1); led_set_mode(&g_led2, LED_MODE_OFF);
    led_init(&g_led3, GPIOA, GPIO_PIN_5); led_set_mode(&g_led3, LED_MODE_OFF);

    /* 继电器 */
    relay_init(&g_relay, GPIOA, GPIO_PIN_7, 1);
    relay_set_mode(&g_relay, RELAY_MODE_OFF);

    /* 按键 */
    key_init(&g_key, GPIOA, GPIO_PIN_0, 0);
    key_set_callback(&g_key, key_cb);

    /* 震动 */
    vib_init(&g_vib, GPIOB, GPIO_PIN_7);
    vib_set_callback(&g_vib, vib_cb);

    /* 番茄钟 */
    tomato_init(&g_tomato);

    while (1)
    {
        g_tick++;

        key_process(&g_key, g_tick);
        vib_process(&g_vib, g_tick);
        tomato_process(&g_tomato, g_tick);

        /* 每秒串口打印剩余时间 */
        {
            static uint16_t last_sec = 0xFFFF;
            if (g_tomato.run == TOMATO_RUNNING && g_tomato.remain_sec != last_sec)
            {
                last_sec = g_tomato.remain_sec;
                uart_put_dec((uint16_t)(g_tomato.remain_sec / 60U));
                uart_send_byte(':');
                uart_put_dec((uint16_t)(g_tomato.remain_sec % 60U));
                uart_send_byte(' ');
            }
        }

        /* 状态变化 → 控制外设 + 串口 */
        if (g_tomato.run != pr || g_tomato.seg != ps)
        {
            pr = g_tomato.run; ps = g_tomato.seg;

            /* 串口日志 */
            {
                const char *run_s, *seg_s;
                uint16_t tot;

                if (g_tomato.run == TOMATO_RUNNING) run_s = "START ";
                else if (g_tomato.run == TOMATO_PAUSED) run_s = "PAUSE ";
                else if (g_tomato.run == TOMATO_DONE)   run_s = "DONE  ";
                else                                    run_s = "IDLE  ";

                seg_s = (g_tomato.seg == TOMATO_SEG_WORK) ? "WORK " : "BREAK";
                tot   = (g_tomato.seg == TOMATO_SEG_WORK) ? TOMATO_WORK_SEC : TOMATO_BREAK_SEC;

                uart_puts(run_s); uart_puts(seg_s);
                uart_put_dec((uint16_t)(g_tomato.remain_sec / 60U)); uart_send_byte(':');
                uart_put_dec((uint16_t)(g_tomato.remain_sec % 60U)); uart_send_byte('/');
                uart_put_dec((uint16_t)(tot / 60U)); uart_send_byte(':');
                uart_put_dec((uint16_t)(tot % 60U));
                uart_send_byte('\r'); uart_send_byte('\n');
            }

            /* LED + 继电器 */
            switch (g_tomato.run)
            {
            case TOMATO_RUNNING:
                if (g_tomato.seg == TOMATO_SEG_WORK)
                {
                    led_set_mode(&g_led2, LED_MODE_BLINK); led_set_blink_period(&g_led2, 50000U);
                    led_set_mode(&g_led3, LED_MODE_OFF);
                    relay_set_mode(&g_relay, RELAY_MODE_ON);
                }
                else
                {
                    led_set_mode(&g_led2, LED_MODE_OFF);
                    led_set_mode(&g_led3, LED_MODE_ON);
                    relay_set_mode(&g_relay, RELAY_MODE_OFF);
                }
                break;

            case TOMATO_PAUSED:
                led_set_mode(&g_led2, LED_MODE_BLINK); led_set_blink_period(&g_led2, 100000U);
                led_set_mode(&g_led3, LED_MODE_OFF);
                relay_set_mode(&g_relay, RELAY_MODE_OFF);
                break;

            case TOMATO_DONE:
                led_set_mode(&g_led2, LED_MODE_BLINK); led_set_blink_period(&g_led2, 50000U);
                led_set_mode(&g_led3, LED_MODE_BLINK); led_set_blink_period(&g_led3, 50000U);
                relay_set_mode(&g_relay, RELAY_MODE_OFF);
                break;

            default: /* IDLE */
                led_set_mode(&g_led2, LED_MODE_OFF);
                led_set_mode(&g_led3, LED_MODE_ON);
                relay_set_mode(&g_relay, RELAY_MODE_OFF);
                break;
            }
        }

        /* 数码管刷新 */
        {
            static uint32_t ld = 0;
            if ((g_tick - ld) >= 2000U)
            {
                ld = g_tick;
                uint16_t sec = tomato_remain_sec(&g_tomato);
                if (g_tomato.run == TOMATO_DONE && g_tomato.flash_phase)
                    seg_set_value(&g_seg, 0);  /* 闪 00 */
                else if (sec >= 60U)
                    seg_set_value(&g_seg, sec / 60U);
                else
                    seg_set_value(&g_seg, sec);
            }
        }

        led_process(&g_led2, g_tick);
        led_process(&g_led3, g_tick);
        relay_process(&g_relay, g_tick);
        seg_scan(&g_seg, g_tick);
    }
}
