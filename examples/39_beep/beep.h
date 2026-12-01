/**
  ******************************************************************************
  * @file    beep.h
  * @brief   HK32F030M 蜂鸣器（BEEP）板级接口
  * @note    移植自原厂例程：
  *          reference/app_hk32-master/app_hk32f030m/project/13 BEEP/inc/beep.h
  *          原文件包含的 <stdio.h> 已删除（本 SDK 为 -nostdlib，printf 走
  *          mpaland printf.h），函数原型保持原样。
  ******************************************************************************
  */
#ifndef __BEEP_H
#define __BEEP_H

#ifdef __cplusplus
extern "C" {
#endif

#include "hk32f030m.h"

void HKBEEP_Init(void);
void SetPrescaler(uint8_t BEEP_Prescaler);

#ifdef __cplusplus
}
#endif

#endif /* __BEEP_H */
