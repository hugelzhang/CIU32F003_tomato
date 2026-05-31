# CIU32F003_SDK — 番茄工作钟

> 基于华大电子 CIU32F003F5U6 (Cortex-M0+, 48MHz, 24KB Flash, 3KB SRAM)
> 野火核心板 v1.0

---

## 1. 功能概述

### 番茄工作钟

- **工作段**: 25 分钟 (1500秒) 倒计时 → 完成后闪烁提示
- **休息段**: 5 分钟 (300秒) 倒计时 → 完成后闪烁提示
- **循环**: 工作 → 完成 → (长按跳过) → 休息 → 完成 → (长按跳过) → 工作...
- **计时方式**: 主循环累加计数，非阻塞，约 100kHz tick

### 硬件联动

| 状态 | LED2 (PA1, 蓝) | LED3 (PA5, 蓝) | 继电器 (PA7) | 数码管 |
|------|:---:|:---:|:---:|------|
| **上电空闲** | 灭 | 常亮 | OFF | "60" |
| **工作中** | 闪烁 | 灭 | **ON** (台灯) | 倒计时 |
| **暂停** | 慢闪 | 灭 | OFF | 冻结 |
| **完成闪烁** | 快闪 | 快闪 | OFF | "00" 交替 |
| **休息中** | 灭 | 常亮 | OFF | 倒计时 |

### 操作方式

| 操作 | 功能 |
|------|------|
| KEY2 短按 | 开始 / 暂停 |
| KEY2 长按 (2s) | 跳过当前段 |
| 拍震动传感器 | 开始 / 暂停 (等效短按) |

### 串口日志 (COM6, 115200-8N1)

- **状态变化时**: 打印标题行 `IDLE WORK 01:00/01:00`
- **运行中每秒**: 打印剩余时间 `0:59 0:58 ...`
- **格式**: `<状态> <段> <剩余>/<总量>`

---

## 2. 完整引脚分配

| 引脚 | 功能 | 方向 | 备注 |
|------|------|:---:|------|
| **PA0** | KEY2 按键 | 输入上拉 | 低电平有效 |
| **PA1** | LED2 (蓝) | 推挽输出 | 低电平点亮, 4.7K 限流 |
| **PA2** | SWCLK | — | 调试接口, 勿占用 |
| **PA3** | UART1 TX | AF5 | 串口发送 |
| **PA4** | UART1 RX | AF5 | 串口接收 |
| **PA5** | LED3 (蓝) | 推挽输出 | 低电平点亮, 4.7K 限流 |
| **PA6** | ADC_IN3 | 模拟输入 | 0-3.3V 电压采样 (PIR 已屏蔽) |
| **PA7** | 继电器 | 推挽输出 | 高电平有效, 控制台灯 |
| **PB0** | 数码管 LED1 | 输出 | Charlieplexing 引脚1 |
| **PB1** | 数码管 LED2 | 输出 | Charlieplexing 引脚2 |
| **PB2** | 数码管 LED3 | 输出 | Charlieplexing 引脚3 |
| **PB3** | 数码管 LED4 | 输出 | Charlieplexing 引脚4 |
| **PB4** | 数码管 LED5 | 输出 | Charlieplexing 引脚5 |
| **PB5** | PWM DAC | AF3 | TIM3_CH3, RC滤波后0-3.3V |
| **PB6** | SWDIO | — | 调试接口, 勿占用 |
| **PB7** | 震动传感器 | 输入下拉 | 高电平有效 |
| **PC0** | NRST | — | 复位引脚 |
| **PC1** | 空闲 | — | 预留 |

### 调试接口 (J4 SWD)

| 引脚 | 信号 |
|------|------|
| 1 | NRST (PC0) |
| 2 | SWCLK (PA2) |
| 3 | SWDIO (PB6) |
| 4 | PA1 |
| 5 | PA5 |

---

## 3. 项目结构

```
CIU32F003_tomato/
├── Include/                   # 头文件
│   ├── common.h               # 系统初始化声明
│   ├── main.h                 # 聚合头文件
│   ├── tomato.h               # 番茄钟状态机
│   ├── seg_display.h          # 数码管驱动 v1 (同端口寄存器)
│   ├── seg_display2.h         # 数码管驱动 v2 (跨端口寄存器)
│   ├── seg2_pin_config.h      # v2 引脚配置
│   ├── led_bsp.h              # LED 驱动 (亮/灭/闪/呼吸)
│   ├── key_bsp.h              # 按键驱动 (短按/长按)
│   ├── vib_bsp.h              # 震动传感器驱动
│   ├── relay_bsp.h            # 继电器驱动 (周期/常开/常闭)
│   ├── uart_bsp.h             # UART BSP (环形缓冲区 + 中断)
│   ├── adc_bsp.h              # ADC 电压采样
│   ├── pwm_dac.h              # PWM DAC 三角波输出
│   └── pir_bsp.h              # PIR 传感器驱动 (屏蔽中)
│
├── Source/                    # 源文件
│   ├── main.c                 # 主程序 (番茄钟应用)
│   ├── common.c               # 系统/GPIO/UART/NVIC 初始化
│   ├── tomato.c               # 番茄钟状态机实现
│   ├── seg_display.c          # 数码管驱动 v1
│   ├── seg_display2.c         # 数码管驱动 v2
│   ├── led_bsp.c              # LED 驱动 (软件PWM)
│   ├── key_bsp.c              # 按键驱动 (去抖状态机)
│   ├── vib_bsp.c              # 震动驱动 (去抖 + 窗口检测)
│   ├── relay_bsp.c            # 继电器驱动
│   ├── uart_bsp.c             # UART 中断服务 + 环形缓冲
│   ├── adc_bsp.c              # ADC 驱动
│   ├── pwm_dac.c              # PWM DAC 驱动
│   └── pir_bsp.c              # PIR 驱动 (屏蔽中)
│
├── Drivers/                   # 厂商库 + CMSIS
│   ├── CIU32F003_Lib/         # 华大电子标准外设库
│   └── CMSIS/                 # ARM Cortex-M0+ CMSIS
│
├── MDK/                       # Keil MDK 工程
│   └── CIU32F003_SDK.uvprojx
│
├── pinmap.md                  # 引脚分配详图
└── README.md                  # 本文件
```

---

## 4. 驱动架构

全部驱动采用**句柄模式 (Handle Pattern)**：
- 每个外设一个句柄结构体
- `xxx_init(&handle, ...)` 初始化
- `xxx_process(&handle, tick)` 主循环中非阻塞调用
- 新增同类设备只需声明新句柄

### 驱动速查表

| 驱动 | API | 特点 |
|------|-----|------|
| `led_bsp` | `led_init/set_mode/process` | ON/OFF/BLINK/BREATHING, 软件PWM |
| `key_bsp` | `key_init/set_callback/process` | 短按/长按, 去抖, 回调 |
| `vib_bsp` | `vib_init/set_callback/process` | 上升沿检测, 去抖, 回调 |
| `relay_bsp` | `relay_init/set_mode/process` | CYCLE/ON/OFF, 周期可配 |
| `seg_display` | `seg_init/set_value/set_digits/scan` | Charlieplexed 5-Pin, 寄存器直写 |
| `seg_display2` | `seg2_init/set_digits/scan` | 同上, 引脚可跨端口 |
| `tomato` | `tomato_init/cmd/process` | 状态机: IDLE→RUN→PAUSE→DONE |
| `adc_bsp` | `adc_init/read_mv` | 12-bit, 0-3.3V |
| `pwm_dac` | `pwm_dac_init/sweep` | TIM3_CH3, 0-3.3V 三角波 |
| `uart_bsp` | `uart_send_byte/send_buffer` | 环形缓冲, TXE动态使能 |

---

## 5. 构建与烧录

- **IDE**: Keil MDK v5 (µVision)
- **编译器**: ARMCC V5.06 update 6
- **调试器**: J-Link V9 (SWD, 4000kHz)
- **目标**: CIU32F003_SDK

```
UV4.exe -b CIU32F003_SDK.uvprojx -t CIU32F003_SDK
UV4.exe -f CIU32F003_SDK.uvprojx -t CIU32F003_SDK
```

### 内存占用

```
Code: ~4.7 KB / 24 KB (20%)
RAM:  ~1.4 KB /  3 KB (47%)
```

---

## 6. 参数调整

番茄钟时长在 `Include/tomato.h` 中修改：

```c
#define TOMATO_WORK_SEC   1500U  /* 工作时长 (秒) */
#define TOMATO_BREAK_SEC  300U   /* 休息时长 (秒) */
#define TOMATO_TICK_1S    100000U /* 1秒对应主循环tick数 */
```

---

*项目版本: v1.0-pomodoro*
*MCU: CIU32F003F5U6 (华大电子)*
*核心板: 野火 CIU32F003F5U6 核心板 v1.0*
