/**
  ******************************************************************************
  * @file    bsp_adc.h
  * @author  HK32F030M_SDK
  * @brief   ADC 多通道采样头文件（间断模式）
  * @note    根据官方例程 "14 ADC——多通道（间断模式）" 移植
  *          ADC1：PD6=CH1、PD3=CH3、PD2=CH4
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

/* 转换通道数 */
#define NOFCHANNEL  3

#define ADC_PIN_6     GPIO_Pin_6
#define ADC_CHANNEL1  ADC_Channel_1

#define ADC_PIN_3     GPIO_Pin_3
#define ADC_CHANNEL3  ADC_Channel_3

#define ADC_PIN_2     GPIO_Pin_2
#define ADC_CHANNEL4  ADC_Channel_4

/* ADC 中断相关宏定义 */
#define ADC_IRQ         ADC1_IRQn
#define ADC_IRQHandler  ADC1_IRQHandler

/* 函数声明 */
void ADCx_Init(void);

#endif /* __ADC_H */
