/**
  ******************************************************************************
  * @file    bsp_led.h
  * @author  HK32F030M_SDK
  * @brief   LED 板级支持包头文件
  * @note    根据官方例程 "02 GPIO输出-使用固件库点亮LED灯" 提炼
  *          HK32F030M 开发板 LED：
  *          LED1 - 红色   PD1
  *          LED2 - 绿色   PC7
  *          LED3 - 蓝色   PA2
  *          注意：LED 低电平点亮（ON=0，OFF=1）
  ******************************************************************************
  */
#ifndef __BSP_LED_H
#define __BSP_LED_H

#include "hk32f030m.h"

/* 定义 LED 连接的 GPIO 端口，用户只需修改下面代码即可更换引脚 */
/* R-红色 */
#define LED1_GPIO_PORT  GPIOD             /* GPIO 端口 */
#define LED1_GPIO_CLK   RCC_AHBPeriph_GPIOD /* GPIO 端口时钟 */
#define LED1_GPIO_PIN   GPIO_Pin_1        /* 引脚 */

/* G-绿色 */
#define LED2_GPIO_PORT  GPIOC             /* GPIO 端口 */
#define LED2_GPIO_CLK   RCC_AHBPeriph_GPIOC /* GPIO 端口时钟 */
#define LED2_GPIO_PIN   GPIO_Pin_7        /* 引脚 */

/* B-蓝色 */
#define LED3_GPIO_PORT  GPIOA             /* GPIO 端口 */
#define LED3_GPIO_CLK   RCC_AHBPeriph_GPIOA /* GPIO 端口时钟 */
#define LED3_GPIO_PIN   GPIO_Pin_2        /* 引脚 */

/* LED 亮灭电平定义（低电平点亮） */
#define LED_ON   0
#define LED_OFF  1

/* 兼容官方例程使用的 ON/OFF 宏（低电平点亮：0=亮，1=灭） */
#ifndef ON
#define ON  0
#endif
#ifndef OFF
#define OFF 1
#endif

/* 使用标准固件库控制 IO */
#define LED1(a) if (a)  GPIO_SetBits(LED1_GPIO_PORT, LED1_GPIO_PIN); \
                else    GPIO_ResetBits(LED1_GPIO_PORT, LED1_GPIO_PIN)
#define LED2(a) if (a)  GPIO_SetBits(LED2_GPIO_PORT, LED2_GPIO_PIN); \
                else    GPIO_ResetBits(LED2_GPIO_PORT, LED2_GPIO_PIN)
#define LED3(a) if (a)  GPIO_SetBits(LED3_GPIO_PORT, LED3_GPIO_PIN); \
                else    GPIO_ResetBits(LED3_GPIO_PORT, LED3_GPIO_PIN)

/* 直接操作寄存器控制 IO */
#define digitalHi(p, i)     (p)->BSRR = (i)      /* 输出高电平 */
#define digitalLo(p, i)     (p)->BRR  = (i)      /* 输出低电平 */
#define digitalToggle(p, i) (p)->ODR ^= (i)      /* 输出反转 */

/* LED 便捷宏 */
#define LED1_TOGGLE digitalToggle(LED1_GPIO_PORT, LED1_GPIO_PIN)
#define LED1_ON     digitalLo(LED1_GPIO_PORT, LED1_GPIO_PIN)
#define LED1_OFF    digitalHi(LED1_GPIO_PORT, LED1_GPIO_PIN)

#define LED2_TOGGLE digitalToggle(LED2_GPIO_PORT, LED2_GPIO_PIN)
#define LED2_ON     digitalLo(LED2_GPIO_PORT, LED2_GPIO_PIN)
#define LED2_OFF    digitalHi(LED2_GPIO_PORT, LED2_GPIO_PIN)

#define LED3_TOGGLE digitalToggle(LED3_GPIO_PORT, LED3_GPIO_PIN)
#define LED3_ON     digitalLo(LED3_GPIO_PORT, LED3_GPIO_PIN)
#define LED3_OFF    digitalHi(LED3_GPIO_PORT, LED3_GPIO_PIN)

/* 函数声明 */
void LED_GPIO_Config(void);

#endif /* __BSP_LED_H */
