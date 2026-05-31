/************************************************************************************************/
/**
* @file               seg2_pin_config.h
* @brief              数码管 v2 引脚配置 (独立头文件, main.c 和 seg_display2.c 均包含)
*
* @note               修改引脚只需编辑此文件, 重编译即可
*                     LED1~LED5 对应数码管的 5 个 Charlieplexing 引脚
**************************************************************************************************
*/

#ifndef __SEG2_PIN_CONFIG_H
#define __SEG2_PIN_CONFIG_H

/*===================================================================
 * 引脚定义 — 在此修改
 *===================================================================*/
#define SEG2_LED1_PORT   GPIOA
#define SEG2_LED1_PIN    GPIO_PIN_7   /* PA7 */

#define SEG2_LED2_PORT   GPIOB
#define SEG2_LED2_PIN    GPIO_PIN_5   /* PB5 */

#define SEG2_LED3_PORT   GPIOB
#define SEG2_LED3_PIN    GPIO_PIN_3   /* PB3 */

#define SEG2_LED4_PORT   GPIOC
#define SEG2_LED4_PIN    GPIO_PIN_1   /* PC1 */

#define SEG2_LED5_PORT   GPIOB
#define SEG2_LED5_PIN    GPIO_PIN_4   /* PB4 */

#endif /* __SEG2_PIN_CONFIG_H */
