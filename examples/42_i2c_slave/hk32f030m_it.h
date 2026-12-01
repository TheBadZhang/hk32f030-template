/**
  ******************************************************************************
  * @file    hk32f030m_it.h
  * @brief   This file contains the headers of the interrupt handlers.
  * @note    移植自原厂 20_I2Cslave 工程 inc/hk32f030m_it.h，仅声明本工程实际
  *          使用的中断；未使用的中断由 startup_hk32f030m.s 的弱定义兜底。
  ******************************************************************************
  */
#ifndef __HK32F030M_IT_H
#define __HK32F030M_IT_H

#ifdef __cplusplus
 extern "C" {
#endif

#include "main.h"

void I2C1_IRQHandler(void);

#ifdef __cplusplus
}
#endif

#endif /* __HK32F030M_IT_H */
