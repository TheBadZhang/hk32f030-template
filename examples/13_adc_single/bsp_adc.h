/**
  ******************************************************************************
  * @file    bsp_adc.h
  * @author  HK32F030M_SDK
  * @brief   ADC 单通道采样头文件
  * @note    根据官方例程 "13 ADC——单通道（中断读取）" 移植
  *          ADC1：PD2 = ADC_Channel_4
  ******************************************************************************
  */
#ifndef __ADC_H
#define __ADC_H

#include "hk32f030m.h"

/* ADC 编号选择 */
#define ADC_APBxClock_FUN   RCC_APB2PeriphClockCmd
#define ADCx                ADC1
#define ADC_CLK             RCC_APB2Periph_ADC

/* ADC GPIO 宏定义 */
#define ADC_GPIO_AHBxClock_FUN  RCC_AHBPeriphClockCmd
#define ADC_GPIO_CLK            RCC_AHBPeriph_GPIOD
#define ADC_PORT                GPIOD
#define ADC_PIN                 GPIO_Pin_2

/* ADC 通道宏定义 */
#define ADC_CHANNEL             ADC_Channel_4

/* ADC 中断相关宏定义 */
#define ADC_IRQ                 ADC1_IRQn
#define ADC_IRQHandler          ADC1_IRQHandler

/* 函数声明 */
void ADCx_Init(void);

#endif /* __ADC_H */
