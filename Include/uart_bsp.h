/************************************************************************************************/
/**
* @file               uart_bsp.h
* @author             MCU Ecosystem Development Team
* @brief              UART BSPͷ�ļ���
*                           
*
**************************************************************************************************
* @attention
* Copyright (c) CEC Huada Electronic Design Co.,Ltd. All rights reserved.
*
**************************************************************************************************
*/

#ifndef __UART_BSP_H
#define __UART_BSP_H

#include "ciu32f003_std_uart.h"

/* 环形缓冲区大小 */
#define UART_BUFFER_SIZE 64

/* 数据包大小（每次批量处理的字节数） */
#define UART_PACKET_SIZE   8

/* 接收缓冲区结构 */
typedef struct {
    uint8_t buffer[UART_BUFFER_SIZE];
    volatile uint16_t head;      /* 写入指针 */
    volatile uint16_t tail;      /* 读取指针 */
    volatile uint16_t count;     /* 有效数据数量 */
    volatile uint8_t rx_complete; /* 接收到新数据标记（ISR 置位，主循环消费后清零） */
} UART_RingBuffer;

/* 全局变量声明 */
extern UART_RingBuffer g_uart_rx_buffer;

/* 函数声明 */
void UART1_IRQHandler(void);
uint16_t uart_get_rx_count(void);
uint8_t uart_read_byte(void);
void uart_send_byte(uint8_t data);
void uart_send_buffer(const uint8_t *buf, uint16_t len);
void uart_clear_buffer(void);

#endif /* __UART_BSP_H */
