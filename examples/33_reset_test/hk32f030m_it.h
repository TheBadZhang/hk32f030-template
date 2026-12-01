/**
  ******************************************************************************
  * @file    hk32f030m_it.h
  * @brief   This file contains the headers of the interrupt handlers.
  * @note    例程 33：复位测试（软件复位）
  *          移植自原厂 "1 Reset Test / 1.2 Software Reset Test" 的
  *          inc/hk32f030m_it.h，仅声明本工程实现的 Cortex-M0 内核服务函数；
  *          未使用的外设中断由 startup_hk32f030m.s 的弱定义兜底（死循环）
  ******************************************************************************
  */
#ifndef __HK32F030M_IT_H
#define __HK32F030M_IT_H

#ifdef __cplusplus
 extern "C" {
#endif

#include "main.h"

/* Exported functions prototypes ---------------------------------------------*/
void NMI_Handler(void);
void HardFault_Handler(void);
void SVC_Handler(void);
void PendSV_Handler(void);
void SysTick_Handler(void);

#ifdef __cplusplus
}
#endif

#endif /* __HK32F030M_IT_H */

/************************ (C) COPYRIGHT HK32F030M_SDK *****END OF FILE****/
