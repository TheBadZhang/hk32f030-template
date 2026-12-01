/**
  ******************************************************************************
  * @file    hk32f030m_it.h
  * @brief   This file contains the headers of the interrupt handlers.
  * @note    例程 31：TIM1 更新（512kHz 调制）+ TIM6（8kHz 采样）+ ADC1 EOC
  ******************************************************************************
  */
#ifndef __HK32F030M_IT_H
#define __HK32F030M_IT_H

#ifdef __cplusplus
 extern "C" {
#endif

#include "main.h"

void TIM1_UP_TRG_COM_IRQHandler(void);
void TIM6_IRQHandler(void);
void ADC1_IRQHandler(void);

#ifdef __cplusplus
}
#endif

#endif /* __HK32F030M_IT_H */
