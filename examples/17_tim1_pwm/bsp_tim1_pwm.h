/**
  ******************************************************************************
  * @file    bsp_tim1_pwm.h
  * @author  HK32F030M_SDK
  * @brief   高级定时器 TIM1 PWM 互补输出带死区时间 头文件
  * @note    根据官方例程 "17 TIM——高级定时器-PWM互补输出带死区时间" 移植
  *          CH1=PD1/AF3、CH1N=PA1/AF3、BKIN=PB5/AF3
  *          PERIOD=7、PSC=31、PULSE=4 → 32M/32/8=125kHz，占空比 4/8
  ******************************************************************************
  */
#ifndef __BSP_ADVANCETIME_H
#define __BSP_ADVANCETIME_H

#include "hk32f030m.h"

/************高级定时器TIM参数定义，只限TIM1和TIM8************/
#define ADVANCE_TIM               TIM1
#define ADVANCE_TIM_APBxClock_FUN RCC_APB2PeriphClockCmd
#define ADVANCE_TIM_CLK           RCC_APB2Periph_TIM1

/* PWM 信号的频率 F = TIM_CLK / {(ARR+1)*(PSC+1)} */
#define ADVANCE_TIM_PERIOD  (8 - 1)
#define ADVANCE_TIM_PSC     (32 - 1)
#define ADVANCE_TIM_PULSE   4

#define ADVANCE_TIM_IRQ        TIM1_UP_TRG_COM_IRQn
#define ADVANCE_TIM_IRQHandler TIM1_UP_TRG_COM_IRQHandler

/* TIM1 输出比较通道 */
#define ADVANCE_TIM_CH1_GPIO_CLK  RCC_AHBPeriph_GPIOD
#define ADVANCE_TIM_CH1_PORT      GPIOD
#define ADVANCE_TIM_CH1_PIN       GPIO_Pin_1
#define ADVANCE_TIM_CH1_PinSource GPIO_PinSource1
#define ADVANCE_TIM_CH1_GPIO_AF   GPIO_AF_3

/* TIM1 输出比较通道的互补通道 */
#define ADVANCE_TIM_CH1N_GPIO_CLK  RCC_AHBPeriph_GPIOA
#define ADVANCE_TIM_CH1N_PORT      GPIOA
#define ADVANCE_TIM_CH1N_PIN       GPIO_Pin_1
#define ADVANCE_TIM_CH1N_PinSource GPIO_PinSource1
#define ADVANCE_TIM_CH1N_GPIO_AF   GPIO_AF_3

/* TIM1 输出比较通道的刹车通道 */
#define ADVANCE_TIM_BKIN_GPIO_CLK  RCC_AHBPeriph_GPIOB
#define ADVANCE_TIM_BKIN_PORT      GPIOB
#define ADVANCE_TIM_BKIN_PIN       GPIO_Pin_5
#define ADVANCE_TIM_BKIN_PinSource GPIO_PinSource5
#define ADVANCE_TIM_BKIN_GPIO_AF   GPIO_AF_3

/**************************函数声明********************************/
void ADVANCE_TIM_Init(void);

#endif /* __BSP_ADVANCETIME_H */
