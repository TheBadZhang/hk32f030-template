/**
  ******************************************************************************
  * @file    bsp_key.h
  * @author  HK32F030M_SDK
  * @brief   按键板级支持包头文件（扫描模式）
  * @note    根据官方例程 "03 GPIO输入——按键检测" 提炼
  *          KEY1 - PC4
  *          KEY2 - PA1
  *          按键按下为低电平
  ******************************************************************************
  */
#ifndef __BSP_KEY_H
#define __BSP_KEY_H

#include "hk32f030m.h"

/* 按键引脚定义 */
#define KEY1_GPIO_CLK   RCC_AHBPeriph_GPIOC
#define KEY1_GPIO_PORT  GPIOC
#define KEY1_GPIO_PIN   GPIO_Pin_4

#define KEY2_GPIO_CLK   RCC_AHBPeriph_GPIOA
#define KEY2_GPIO_PORT  GPIOA
#define KEY2_GPIO_PIN   GPIO_Pin_1

/**
  * @brief 按键按下标志宏
  *        按键按下为低电平，设置 KEY_ON=0，KEY_OFF=1
  *        若按键按下为高电平，把宏设置成 KEY_ON=1，KEY_OFF=0 即可
  */
#define KEY_ON   0
#define KEY_OFF  1

/* 函数声明 */
void    Key_GPIO_Config(void);
uint8_t Key_Scan(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin);

#endif /* __BSP_KEY_H */
