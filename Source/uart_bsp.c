/************************************************************************************************/
/**
* @file               uart_bsp.c
* @author             MCU Ecosystem Development Team
* @brief              UART BSP������ʵ��UART�жϷ�������
*
*
**************************************************************************************************
* @attention
* Copyright (c) CEC Huada Electronic Design Co.,Ltd. All rights reserved.
*
**************************************************************************************************
*/

#include "ciu32f003_std_uart.h"
#include "uart_bsp.h"

/* 接收环形缓冲区 */
UART_RingBuffer g_uart_rx_buffer = {0};

/* 发送缓冲区 */
static uint8_t g_tx_buffer[UART_BUFFER_SIZE] = {0};
static volatile uint16_t g_tx_head = 0;
static volatile uint16_t g_tx_tail = 0;

/**
  * @brief  UART1中断服务函数
  * @note   分离接收和发送处理，避免阻塞
  */
void UART1_IRQHandler(void)
{
    uint8_t data;
    
    /* ========== 接收中断处理 ========== */
    if ((std_uart_get_cr1_interrupt_enable(UART1, UART_CR1_INTERRUPT_RXNE) != 0) &&
        (std_uart_get_flag(UART1, UART_FLAG_RXNE) != 0))
    {
        /* 读取接收到的数据 */
        data = std_uart_rx_read_data(UART1);
        
        /* 存入环形缓冲区 */
        if (g_uart_rx_buffer.count < UART_BUFFER_SIZE)
        {
            g_uart_rx_buffer.buffer[g_uart_rx_buffer.head] = data;
            
            /* 移动写入指针 */
            if (++g_uart_rx_buffer.head >= UART_BUFFER_SIZE)
            {
                g_uart_rx_buffer.head = 0;
            }
            
            g_uart_rx_buffer.count++;
            g_uart_rx_buffer.rx_complete = 1;  /* 设置接收完成标记 */
        }
        
        /* 清除中断标志 */
        std_uart_clear_flag(UART1, UART_FLAG_RXNE);
    }
    
    /* ========== 发送完成中断处理 ========== */
    if ((std_uart_get_cr1_interrupt_enable(UART1, UART_CR1_INTERRUPT_TXE) != 0) &&
        (std_uart_get_flag(UART1, UART_FLAG_TXE) != 0))
    {
        if (g_tx_head != g_tx_tail)  /* 还有数据要发送 */
        {
            data = g_tx_buffer[g_tx_head];

            /* 移动发送指针 */
            if (++g_tx_head >= UART_BUFFER_SIZE)
            {
                g_tx_head = 0;
            }

            /* 发送一个字节 */
            std_uart_tx_write_data(UART1, data);
        }
        else  /* 发送完成，禁用发送中断 */
        {
            std_uart_cr1_interrupt_disable(UART1, UART_CR1_INTERRUPT_TXE);
        }

        /* 清除中断标志 */
        std_uart_clear_flag(UART1, UART_FLAG_TXE);
    }
    
    /* ========== 错误中断处理 ========== */
    if ((std_uart_get_cr3_interrupt_err_enable(UART1) != 0) &&
        (std_uart_get_flag(UART1, UART_FLAG_ORE) != 0 ||
         std_uart_get_flag(UART1, UART_FLAG_NOISE) != 0 ||
         std_uart_get_flag(UART1, UART_FLAG_FE) != 0))
    {
        /* 清除错误标志（注意：清除操作应使用 UART_CLEAR_* 宏） */
        std_uart_clear_flag(UART1, UART_CLEAR_ORE);
        std_uart_clear_flag(UART1, UART_CLEAR_NOISE);
        std_uart_clear_flag(UART1, UART_CLEAR_FE);

        /* 读取数据寄存器清除错误状态 */
        (void)std_uart_rx_read_data(UART1);
    }
}

/**
  * @brief  获取接收缓冲区数据数量
  * @retval 数据数量
  */
uint16_t uart_get_rx_count(void)
{
    return g_uart_rx_buffer.count;
}

/**
  * @brief  从接收缓冲区读取一个字节
  * @retval 读取的字节（无数据时返回0）
  */
uint8_t uart_read_byte(void)
{
    uint8_t data = 0;
    
    if (g_uart_rx_buffer.count > 0)
    {
        data = g_uart_rx_buffer.buffer[g_uart_rx_buffer.tail];
        
        /* 移动读取指针 */
        if (++g_uart_rx_buffer.tail >= UART_BUFFER_SIZE)
        {
            g_uart_rx_buffer.tail = 0;
        }
        
        g_uart_rx_buffer.count--;
        
        /* 如果缓冲区为空，清除接收完成标记 */
        if (g_uart_rx_buffer.count == 0)
        {
            g_uart_rx_buffer.rx_complete = 0;
        }
    }
    
    return data;
}

/**
  * @brief  发送一个字节（非阻塞，带超时保护）
  * @param  data: 要发送的数据
  */
void uart_send_byte(uint8_t data)
{
    uint32_t timeout = 0xFFFFUL;  /* 超时计数器，防止死锁 */

    /* 等待发送缓冲区有空间（环形缓冲区非满） */
    while (((g_tx_tail + 1) % UART_BUFFER_SIZE) == g_tx_head)
    {
        if (--timeout == 0)
        {
            return;  /* 超时，丢弃该字节 */
        }
    }

    /* 存入发送缓冲区 */
    g_tx_buffer[g_tx_tail] = data;

    /* 移动写入指针 */
    if (++g_tx_tail >= UART_BUFFER_SIZE)
    {
        g_tx_tail = 0;
    }

    /* 启用发送中断 */
    std_uart_cr1_interrupt_enable(UART1, UART_CR1_INTERRUPT_TXE);
}

/**
  * @brief  发送缓冲区数据（非阻塞）
  * @param  buf: 数据指针
  * @param  len: 数据长度
  */
void uart_send_buffer(const uint8_t *buf, uint16_t len)
{
    uint16_t i;
    
    for (i = 0; i < len; i++)
    {
        uart_send_byte(buf[i]);
    }
}

/**
  * @brief  清空接收缓冲区
  */
void uart_clear_buffer(void)
{
    g_uart_rx_buffer.head = 0;
    g_uart_rx_buffer.tail = 0;
    g_uart_rx_buffer.count = 0;
    g_uart_rx_buffer.rx_complete = 0;
}
