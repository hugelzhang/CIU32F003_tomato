/************************************************************************************************/
/**
* @file               adc_bsp.c
* @brief              ADC 电压采样驱动 (ADC_IN0 → PB1)
*
* @note               12-bit SAR ADC, Vref=3.3V, 单次转换模式
*                     外部需 2:1 分压: 5V → R1(10k) → PB1 → R2(10k) → GND
*                     电压换算: Vin = ADC_val * 3300 / 4095 * 2 (mV)
**************************************************************************************************
*/

#include "adc_bsp.h"

void adc_init(void)
{
    /* 使能 ADC 时钟 */
    std_rcc_apb2_clk_enable(RCC_PERIPH_CLK_ADC);

    /* ADC 校准 */
    std_adc_enable();
    std_adc_calibration_enable();
    while (std_adc_get_flag(ADC_FLAG_EOCAL) == 0U) { }

    /* 配置: 单次转换, 软件触发, 12-bit */
    std_adc_conversion_mode_config(ADC_SINGLE_CONVER_MODE);
    std_adc_trig_sw();
    std_adc_clock_config(ADC_CK_DIV16);          /* ADC时钟 = 48M/16 = 3MHz */
    std_adc_sampt_time_config(ADC_SAMPTIME_39CYCLES);  /* 采样时间 */

    /* 使能 ADC_IN3 (PA6) */
    std_adc_fix_sequence_channel_enable(ADC_CHANNEL_3);
}

uint16_t adc_read_raw(void)
{
    uint16_t val;

    std_adc_start_conversion();
    while (std_adc_get_flag(ADC_FLAG_EOC) == 0U) { }
    val = std_adc_get_conversion_value();
    std_adc_clear_flag(ADC_FLAG_EOC);

    return val;
}

uint16_t adc_read_mv(void)
{
    uint32_t mv;
    uint16_t raw;

    raw = adc_read_raw();
    /* Vref = 3.3V, 12-bit, 直连无分压 */
    mv = ((uint32_t)raw * 3300UL) / 4095UL;

    return (uint16_t)mv;
}
