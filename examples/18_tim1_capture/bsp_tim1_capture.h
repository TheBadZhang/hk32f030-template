/**
  ******************************************************************************
  * @file    bsp_tim1_capture.h
  * @author  HK32F030M_SDK
  * @brief   高级定时器 TIM1 PWM 输入捕获头文件
  * @note    根据官方例程 "18 TIM——高级定时器-PWM输入捕获" 移植
  *          CH1=PD1/AF3、CH2=PD2/AF3（从模式复位测频率/占空比）
  ******************************************************************************
  */
#ifndef __BSP_ADVANCETIME_H
#define __BSP_ADVANCETIME_H

#include "hk32f030m.h"

/************高级定时器TIM参数定义，只限TIM1和TIM8************/
#define ADVANCE_TIM               TIM1
#define ADVANCE_TIM_APBxClock_FUN RCC_APB2PeriphClockCmd
#define ADVANCE_TIM_CLK           RCC_APB2Periph_TIM1

#define ADVANCE_TIM_IRQ        TIM1_UP_TRG_COM_IRQn
#define ADVANCE_TIM_IRQHandler TIM1_UP_TRG_COM_IRQHandler

/* TIM1 CH1 输入捕获通道 */
#define ADVANCE_TIM_CH1_GPIO_CLK  RCC_AHBPeriph_GPIOD
#define ADVANCE_TIM_CH1_PORT      GPIOD
#define ADVANCE_TIM_CH1_PIN       GPIO_Pin_1
#define ADVANCE_TIM_CH1_PinSource GPIO_PinSource1
#define ADVANCE_TIM_CH1_GPIO_AF   GPIO_AF_3

/* TIM1 CH2 输入捕获通道 */
#define ADVANCE_TIM_CH2_GPIO_CLK  RCC_AHBPeriph_GPIOD
#define ADVANCE_TIM_CH2_PORT      GPIOD
#define ADVANCE_TIM_CH2_PIN       GPIO_Pin_2
#define ADVANCE_TIM_CH2_PinSource GPIO_PinSource2
#define ADVANCE_TIM_CH2_GPIO_AF   GPIO_AF_3

/**************************函数声明********************************/
void ADVANCE_TIM_Init(void);

#endif /* __BSP_ADVANCETIME_H */
