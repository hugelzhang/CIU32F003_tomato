# CIU32F003F5U6 核心板 引脚分配图

> 来源: 野火华大 CIU32F003F5U6 核心板_原理图_V1.0
> 原理图路径: D:\嵌入式知识库\数据手册\华大\003\野火华大CIU32F003F5U6核心板_原理图_V1.0.pdf

---

## 芯片封装: TSSOP20

```
                    ┌──────────────────┐
   PC0/NRST  ──  1 │○                 │ 21  PAD_GND (底部焊盘)
   PC1/OSCIN ──  2 │                  │
   PB7/OSCOUT──  3 │   CIU32F003F5U6  │ 20  PA7/SPI_MOSI
   VSS(GND)  ──  4 │                  │ 19  PA6/SPI_NSS
   PB6/SWDIO ──  5 │                  │ 18  PA5/USART_CK
   VCC(3.3V) ──  6 │                  │ 17  PA4/USART_RX
   PB5/USART_RX── 7 │                  │ 16  PA3/USART_TX
   PB4/USART_TX── 8 │                  │ 15  PA2/SWCLK
   PB3/I2C_SCL──  9 │                  │ 14  PA1/SPI_MISO
   PB2/SPI_SCK── 10 │                  │ 13  PA0/SPI_MOSI
   PB1/USART_RTS─ 11 │                  │ 12  PB0/SPI_SCK
                    └──────────────────┘
```

## 引脚功能总表

| 引脚 | 名称 | 默认功能 | 板上用途 | 备注 |
|------|------|---------|---------|------|
| 1 | PC0 | NRST | 复位按键 | J4-SWD接口 Pin1 |
| 2 | PC1 | OSCIN | 晶振输入 | NC(未接) |
| 3 | PB7 | OSCOUT | 晶振输出 | NC(未接) |
| 4 | VSS | GND | 地 | — |
| 5 | PB6 | SWDIO | SWD数据 | J4-SWD接口 Pin3 |
| 6 | VCC | 3.3V | 电源 | — |
| 7 | PB5 | USART_RX | J3排针 | — |
| 8 | PB4 | USART_TX / TIM3_CH4 | J2排针 | — |
| 9 | PB3 | I2C_SCL | J2排针 | — |
| 10 | PB2 | SPI_SCK | J2排针 | — |
| 11 | PB1 | USART_RTS | J2排针 | — |
| 12 | PB0 | SPI_SCK | J2排针 | — |
| 13 | PA0 | SPI_MOSI | J3排针 | — |
| 14 | **PA1** | SPI_MISO | **LED2(蓝)** | R9 4.7K 限流, 低电平点亮 |
| 15 | PA2 | SWCLK | SWD时钟 | J4-SWD接口 Pin2 |
| 16 | **PA3** | USART_TX | **UART1 TX + KEY1** | J2排针 |
| 17 | **PA4** | USART_RX | **UART1 RX + LED4(蓝)** | J2排针, R6 4.7K 限流 |
| 18 | **PA5** | USART_CK / TIM3_CH1 | **LED3(蓝)** | J4 Pin5, R7 4.7K 限流 |
| 19 | **PA6** | SPI_NSS | **J2排针** | — |
| 20 | PA7 | SPI_MOSI | J2排针 | — |
| 21 | PAD_GND | — | 底部焊盘接地 | — |

## 板载设备

| 设备 | 连接引脚 | 驱动方式 | 说明 |
|------|---------|---------|------|
| **LED1** | 电源指示 | 5V→LDO→3.3V | 红色, 上电常亮 |
| **LED2** | PA1 | 低电平点亮 (4.7K) | 蓝色 LED0603 |
| **LED3** | PA5 | 低电平点亮 (4.7K) | 蓝色 LED0603 |
| **LED4** | PA4 | 低电平点亮 (4.7K) | 蓝色 LED0603 |
| **KEY1** | PA3 | 低电平有效 | SW_PB_ESW 轻触按键 |
| **KEY2** | PC0? | 低电平有效 | SW_PB_ESW (待确认) |
| **KEY3** | ? | 低电平有效 | SW_PB_ESW (待确认) |

> ⚠️ **LED 是低电平点亮** — GPIO 输出 LOW 时灯亮, HIGH 时灯灭
> 4.7K 限流电阻使亮度较低, 可外接 LED 到排针以获得更高亮度

## 调试接口 (J4 SWD)

| J4 Pin | 信号 | MCU引脚 |
|--------|------|---------|
| 1 | NRST | PC0 |
| 2 | SWCLK | PA2 |
| 3 | SWDIO | PB6 |
| 4 | PA1 | PA1 |
| 5 | PA5 | PA5 |

## 扩展排针

### J2 (HDR1X11, 左排)
| Pin | 信号 |
|-----|------|
| 1 | PA3 |
| 2 | PA4 |
| 3 | PA5 |
| 4 | PA6 |
| 5 | PA7 |
| 6 | PB0 |
| 7 | PB1 |
| 8 | PB2 |
| 9 | PB3 |
| 10 | PB4 |
| 11 | PB5 |

### J3 (HDR1X11, 右排)
| Pin | 信号 |
|-----|------|
| 1 | PB6 |
| 2 | PB7 |
| 3 | PC1 |
| 4 | PC0 |
| 5 | PA0 |
| 6 | PA1 |
| 7 | PA2 |
| 8 | — |
| 9 | — |
| 10 | — |
| 11 | — |

## 本项目 UART1_Interrupt 当前使用

| 外设 | 引脚 | GPIO配置 | 备注 |
|------|------|---------|------|
| UART1 TX | PA3 | AF5 (GPIO_AF5_UART1) | 推挽上拉 |
| UART1 RX | PA4 | AF5 (GPIO_AF5_UART1) | 推挽上拉 |
| ~~PIR~~ | ~~PA5~~ | ~~输入下拉~~ | ⚠️ 与 LED3 冲突 |
| ~~LED2~~ | ~~PA6~~ | ~~推挽输出~~ | ⚠️ 外部LED不亮, 极性可能反 |
| **LED2(板载)** | **PA1** | **推挽输出, 低电平点亮** | ✅ 推荐 |

## 引脚使用建议

```
已占用: PA3(UART TX), PA4(UART RX)
可用:   PA1(LED2), PA5(LED3), PA6, PA7, PA0, PB0-PB7, PC1
冲突:   使用 PA5 时注意 LED3 会同时亮
       使用 PA4 时注意 LED4 会同时亮
       使用 PA3 时注意 KEY1 按下会拉低
```

---

*文档生成时间: 2026-05-31*
*数据来源: 野火华大CIU32F003F5U6核心板_原理图_V1.0.pdf*
