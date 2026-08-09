/**
  ******************************************************************************
  * @file    bsp_exti.h
  * @author  HK32F030M_SDK
  * @brief   I/O 线中断应用 BSP 头文件（EXTI 按键中断）
  * @note    根据官方例程 "05 EXTI——外部中断" 提炼，供 05/21/22 例程共用
  *          KEY1 = PC4 / EXTI Line4 / EXTI4_IRQn
  *          KEY2 = PA1 / EXTI Line1 / EXTI1_IRQn
  ******************************************************************************
  */
#ifndef __BSP_EXTI_H
#define __BSP_EXTI_H

#include "hk32f030m.h"

/* 引脚定义 */
#define KEY1_INT_GPIO_PORT         GPIOC
#define KEY1_INT_GPIO_CLK          (RCC_AHBPeriph_GPIOC)
#define KEY1_INT_GPIO_PIN          GPIO_Pin_4
#define KEY1_INT_EXTI_PORTSOURCE   EXTI_PortSourceGPIOC
#define KEY1_INT_EXTI_PINSOURCE    GPIO_PinSource4
#define KEY1_INT_EXTI_LINE         EXTI_Line4
#define KEY1_INT_EXTI_IRQ          EXTI4_IRQn
#define KEY1_IRQHandler            EXTI4_IRQHandler

#define KEY2_INT_GPIO_PORT         GPIOA
#define KEY2_INT_GPIO_CLK          (RCC_AHBPeriph_GPIOA)
#define KEY2_INT_GPIO_PIN          GPIO_Pin_1
#define KEY2_INT_EXTI_PORTSOURCE   EXTI_PortSourceGPIOA
#define KEY2_INT_EXTI_PINSOURCE    GPIO_PinSource1
#define KEY2_INT_EXTI_LINE         EXTI_Line1
#define KEY2_INT_EXTI_IRQ          EXTI1_IRQn
#define KEY2_IRQHandler            EXTI1_IRQHandler

/* 函数声明 */
void EXTI_Key_Config(void);

#endif /* __BSP_EXTI_H */
