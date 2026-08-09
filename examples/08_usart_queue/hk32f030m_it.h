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

/* 与 sdk/bsp/bsp_usart.h 中的弱回调声明保持一致（uint8_t 参数） */
void USART1_RxCpltCallback(uint8_t byte);

#ifdef __cplusplus
}
#endif

#endif /* __HK32F030M_IT_H */
