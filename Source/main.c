/************************************************************************************************/
/**
* @file               main.c
* @author             MCU Ecosystem Development Team
* @brief              本示例展示了UART中断方式收发数据的功能。
*                     
*
**************************************************************************************************
* @attention
* Copyright (c) CEC Huada Electronic Design Co.,Ltd. All rights reserved.
*
**************************************************************************************************
*/
#include "ciu32f003_std_uart.h"
#include "main.h"
#include "common.h"
#include "uart_bsp.h"

int main(void)
{
    uint8_t recv_data;

    /* 系统时钟配置 */
    system_clock_config();

    /* GPIO初始化 */
    gpio_init();

    /* UART初始化 */
    uart_init();

    /* NVIC初始化 */
    nvic_init();

    /* 启用UART接收中断 */
    std_uart_cr1_interrupt_enable(UART1, UART_CR1_INTERRUPT_RXNE);

    while (1)
    {
        /* 有数据就立即回显，不做固定字节数等待，避免变长数据错位 */
        while (uart_get_rx_count() > 0)
        {
            recv_data = uart_read_byte();

            /* 回显接收到的数据 */
            uart_send_byte(recv_data);
        }

        /* 其他任务... */
    }
}








