/************************************************************************************************/
/**
* @file               pwm_dac.c
* @brief              PWM DAC 实现
*
* @note               TIM3 PSC=0, ARR=4095 → PWM = 48M/4096 ≈ 11.7kHz
*                     外接 RC 低通: PB5 → 1kΩ → (PA6) → 10μF → GND
*                     截止频率 = 1/(2π×1k×10μ) ≈ 16Hz, 平滑 11.7kHz PWM
**************************************************************************************************
*/

#include "pwm_dac.h"

static uint16_t g_pwm_val = 0;
static int8_t  g_pwm_dir = 1;       /* 1=递增, -1=递减 */
static uint32_t g_pwm_last = 0;

void pwm_dac_init(void)
{
    std_tim_basic_init_t         base = {0};
    std_tim_output_compare_init_t oc   = {0};

    /* TIM3 时钟使能 */
    std_rcc_apb1_clk_enable(RCC_PERIPH_CLK_TIM3);

    /* TIM3 基础: PSC=0, ARR=4095, 向上计数 → ~11.7kHz */
    base.prescaler     = 0U;
    base.counter_mode  = TIM_COUNTER_MODE_UP;
    base.period        = PWM_DAC_ARR;
    base.clock_div     = TIM_CLOCK_DTS_DIV1;
    base.repeat_counter = 0U;
    std_tim_init(TIM3, &base);

    /* CH3 PWM1 模式, 初始 duty=0 */
    oc.output_compare_mode   = TIM_OUTPUT_MODE_PWM1;
    oc.output_state          = TIM_OUTPUT_ENABLE;
    oc.output_negtive_state  = TIM_OUTPUT_NEGTIVE_DISABLE;
    oc.pulse                 = 0U;
    oc.output_pol            = TIM_OUTPUT_POL_HIGH;
    oc.output_negtive_pol    = TIM_OUTPUT_NEGTIVE_POL_HIGH;
    oc.output_idle_state     = TIM_OUTPUT_IDLE_RESET;
    oc.output_negtive_idle_state = TIM_OUTPUT_NEGTIVE_IDLE_RESET;
    std_tim_output_compare_init(TIM3, &oc, TIM_CHANNEL_3);

    std_tim_arrpreload_enable(TIM3);
    std_tim_enable(TIM3);
}

void pwm_dac_set(uint16_t duty)
{
    if (duty > PWM_DAC_ARR) duty = PWM_DAC_ARR;
    g_pwm_val = duty;
    std_tim_set_ccx_value(TIM3, TIM_CHANNEL_3, duty);
}

void pwm_dac_sweep(uint32_t loop_tick)
{
    if ((loop_tick - g_pwm_last) < PWM_DAC_STEP_INTERVAL)
        return;
    g_pwm_last = loop_tick;

    if (g_pwm_dir > 0)
    {
        g_pwm_val += 41;  /* 4095 / 100步 ≈ 41, ~100步=1s扫描 */
        if (g_pwm_val >= PWM_DAC_ARR)
        {
            g_pwm_val = PWM_DAC_ARR;
            g_pwm_dir = -1;
        }
    }
    else
    {
        if (g_pwm_val <= 41)
        {
            g_pwm_val = 0;
            g_pwm_dir = 1;
        }
        else
        {
            g_pwm_val -= 41;
        }
    }
    std_tim_set_ccx_value(TIM3, TIM_CHANNEL_3, g_pwm_val);
}
