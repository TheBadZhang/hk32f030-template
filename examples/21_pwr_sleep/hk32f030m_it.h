/**
  ******************************************************************************
  * @file    hk32f030m_it.h
  * @brief   This file contains the headers of the interrupt handlers.
  * @note    仅声明本工程实际使用的中断回调；
  *          未使用的中断由 startup_hk32f030m.s 的弱定义兜底（死循环）
  ******************************************************************************
  */
#ifndef __HK32F030M_IT_H
#define __HK32F030M_IT_H

#ifdef __cplusplus
 extern "C" {
#endif

#include "main.h"

void KEY1_IRQHandler(void);
void KEY2_IRQHandler(void);

#ifdef __cplusplus
}
#endif

#endif /* __HK32F030M_IT_H */
