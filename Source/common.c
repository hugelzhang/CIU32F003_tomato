/************************************************************************************************/
/**
* @file               common.c
* @author             MCU Ecosystem Development Team
* @brief              ͨ�ú�����������ص�����ʵ�ֺ�����
*
*
**************************************************************************************************
* @attention
* Copyright (c) CEC Huada Electronic Design Co.,Ltd. All rights reserved.
*
**************************************************************************************************
*/

/*------------------------------------------includes--------------------------------------------*/
#include "common.h"

/*------------------------------------------variables-------------------------------------------*/

/** @brief 系统毫秒计数器，由 SysTick_Handler 递增 */
static volatile uint32_t g_systick_ms = 0;

/*------------------------------------------functions-------------------------------------------*/
/**
* @brief  ϵͳʱ������
* @retval ��
*/
void system_clock_config(void)
{
    /* ����Flash�����ʵȴ�ʱ�� */
    std_flash_set_latency(FLASH_LATENCY_1CLK);

    /* ʹ��RCH */
    std_rcc_rch_enable();
    while(std_rcc_get_rch_ready() != RCC_CSR1_RCHRDY);
  
    /* ����ϵͳʱ��ԴΪRCH */
    std_rcc_set_sysclk_source(RCC_SYSCLK_SRC_RCH);
    while(std_rcc_get_sysclk_source() != RCC_SYSCLK_SRC_STATUS_RCH);

    /* ����AHB��Ƶ���� */
    std_rcc_set_ahbdiv(RCC_HCLK_DIV1);
    /* ����APB��Ƶ���� */
    std_rcc_set_apbdiv(RCC_PCLK_DIV1);
    /* ����ϵͳʱ��ȫ�ֱ��� */
    SystemCoreClock = RCH_VALUE;
}

/**
* @brief  GPIO��ʼ��
* @retval ��
*/
void gpio_init(void)
{
    std_gpio_init_t gpio_config = {0} ;

    /* ʹ��UART��Ӧ��GPIOʱ�� */
    std_rcc_gpio_clk_enable(RCC_PERIPH_CLK_GPIOA);

    /* GPIO��������
        PA3    ------> TX
        PA4    ------> RX
    */
    gpio_config.pin = GPIO_PIN_3|GPIO_PIN_4;
    gpio_config.mode = GPIO_MODE_ALTERNATE;
    gpio_config.pull = GPIO_PULLUP;
    gpio_config.output_type = GPIO_OUTPUT_PUSHPULL;
    gpio_config.alternate = GPIO_AF1_UART1;
    std_gpio_init(GPIOA,&gpio_config);

    /* 使能 GPIOB/GPIOC 时钟 (扩展用) */
    std_rcc_gpio_clk_enable(RCC_PERIPH_CLK_GPIOB);
    std_rcc_gpio_clk_enable(RCC_PERIPH_CLK_GPIOC);

    /* KEY2: PA0 输入，上拉 (按键到GND, 低电平有效) */
    gpio_config.pin = GPIO_PIN_0;
    gpio_config.mode = GPIO_MODE_INPUT;
    gpio_config.pull = GPIO_PULLUP;
    gpio_config.output_type = GPIO_OUTPUT_PUSHPULL;
    gpio_config.alternate = 0U;
    std_gpio_init(GPIOA, &gpio_config);

    /* PWM DAC: PB5 复用输出 (TIM3_CH3, AF3) */
    gpio_config.pin = GPIO_PIN_5;
    gpio_config.mode = GPIO_MODE_ALTERNATE;
    gpio_config.pull = GPIO_NOPULL;
    gpio_config.output_type = GPIO_OUTPUT_PUSHPULL;
    gpio_config.alternate = GPIO_AF3_TIM3;
    std_gpio_init(GPIOB, &gpio_config);

    /* ADC 采样: PA6 模拟输入 (ADC_IN3) */
    gpio_config.pin = GPIO_PIN_6;
    gpio_config.mode = GPIO_MODE_ANALOG;
    gpio_config.pull = GPIO_NOPULL;
    gpio_config.output_type = GPIO_OUTPUT_PUSHPULL;
    gpio_config.alternate = 0U;
    std_gpio_init(GPIOA, &gpio_config);

    /* LED2(板载蓝色): PA1 推挽输出 (低电平点亮) */
    gpio_config.pin = GPIO_PIN_1;
    gpio_config.mode = GPIO_MODE_OUTPUT;
    gpio_config.pull = GPIO_NOPULL;
    gpio_config.output_type = GPIO_OUTPUT_PUSHPULL;
    gpio_config.alternate = 0U;
    std_gpio_init(GPIOA, &gpio_config);

    /* LED3(板载蓝色): PA5 推挽输出 (低电平点亮) */
    gpio_config.pin = GPIO_PIN_5;
    gpio_config.mode = GPIO_MODE_OUTPUT;
    gpio_config.pull = GPIO_NOPULL;
    gpio_config.output_type = GPIO_OUTPUT_PUSHPULL;
    gpio_config.alternate = 0U;
    std_gpio_init(GPIOA, &gpio_config);

    /* 继电器: PA7 推挽输出 (高电平有效) */
    gpio_config.pin = GPIO_PIN_7;
    gpio_config.mode = GPIO_MODE_OUTPUT;
    gpio_config.pull = GPIO_NOPULL;
    gpio_config.output_type = GPIO_OUTPUT_PUSHPULL;
    gpio_config.alternate = 0U;
    std_gpio_init(GPIOA, &gpio_config);

    /* 震动传感器: PB7 输入，下拉 (低电平常态) */
    gpio_config.pin = GPIO_PIN_7;
    gpio_config.mode = GPIO_MODE_INPUT;
    gpio_config.pull = GPIO_PULLDOWN;
    gpio_config.output_type = GPIO_OUTPUT_PUSHPULL;
    gpio_config.alternate = 0U;
    std_gpio_init(GPIOB, &gpio_config);

    /* 数码管 Charlieplexing 引脚 (GPIOB PB0~PB4) */
    /* 初始化为推挽输出 LOW, seg_init 会动态切换输入/输出 */
    gpio_config.pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3 | GPIO_PIN_4;
    gpio_config.mode = GPIO_MODE_OUTPUT;
    gpio_config.pull = GPIO_NOPULL;
    gpio_config.output_type = GPIO_OUTPUT_PUSHPULL;
    gpio_config.alternate = 0U;
    std_gpio_init(GPIOB, &gpio_config);
}

/**
* @brief  UART ��ʼ��
* @retval ��
*/
void uart_init(void)
{
    std_uart_init_t uart_confg = {0};
    /* UART ʱ��ʹ�� */
    std_rcc_apb2_clk_enable(RCC_PERIPH_CLK_UART1);
        
    /* UART ��ʼ�� */
    uart_confg.baudrate = 115200;
    uart_confg.direction = UART_DIRECTION_SEND_RECEIVE;
    uart_confg.wordlength = UART_WORDLENGTH_8BITS;
    uart_confg.stopbits = UART_STOPBITS_1;
    uart_confg.parity = UART_PARITY_NONE;
    std_uart_init(UART1,&uart_confg);

    /* ʹ��UART */
    std_uart_enable(UART1);
}

/**
* @brief  NVIC ��ʼ��
* @retval ��
*/
void nvic_init(void)
{
    /* ����UART1�ж����ȼ��Լ�ʹ��UART1��NVIC�ж� */
    NVIC_SetPriority(UART1_IRQn,NVIC_PRIO_1);
    NVIC_EnableIRQ(UART1_IRQn);
}

/**
* @brief  SysTick 初始化 (1ms 定时)
* @note   SysTick 是 Cortex-M0+ 内核定时器
*         时钟源 = HCLK = 48 MHz
*         1ms = 48000 个时钟周期
*/
void systick_init(void)
{
    /* SysTick_Config 返回 0 表示成功 */
    if (SysTick_Config(SystemCoreClock / 1000U) != 0U)
    {
        /* 配置失败: 陷阱 (实际不太可能发生, 因为参数都合法) */
        while (1) { }
    }

    /* 设置 SysTick 最低优先级 */
    NVIC_SetPriority(SysTick_IRQn, NVIC_PRIO_3);
}

/**
* @brief  获取系统毫秒计数器值
* @retval 当前系统运行毫秒数
*/
uint32_t get_systick_ms(void)
{
    return g_systick_ms;
}

/**
* @brief  SysTick 中断服务函数
* @note   每 1ms 触发一次，递增全局毫秒计数器
*/
void SysTick_Handler(void)
{
    g_systick_ms++;
}
