/**
  ******************************************************************************
  * @file    bsp_systick.h
  * @author  HK32F030M_SDK
  * @brief   基于 SysTick 中断的系统定时器头文件
  ******************************************************************************
  */
#ifndef __SYSTICK_H
#define __SYSTICK_H

#include "hk32f030m.h"

void SysTick_Init(void);
void Delay_us(__IO uint32_t nTime);
#define Delay_ms(x)  Delay_us(100 * (x))   /* 单位 ms */

void SysTick_Delay_Us(__IO uint32_t us);
void SysTick_Delay_Ms(__IO uint32_t ms);
void TimingDelay_Decrement(void);

#endif /* __SYSTICK_H */
