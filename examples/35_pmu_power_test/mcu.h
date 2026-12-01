/**
  ******************************************************************************
  * @file    mcu.h
  * @brief   MCU 级初始化（SysTick、MCO）头文件
  * @note    例程 35：PMU 低功耗测试
  *          移植自原厂 "3 PMU and PowerConsumption Test / LowPowerMode /
  *          1_SleepMode_WakeupBySystemTicker / inc/mcu.h"。
  *          SYSCLK_FREQ 适配说明见下。
  ******************************************************************************
  */
#ifndef __MCU_H
#define __MCU_H

#ifdef __cplusplus
extern "C" {
#endif

#include "hk32f030m.h"

/**
  * @brief  系统时钟频率（Hz）
  * @note   原厂值为 48000000ul（注释 "for HK32F0301M"，即 HK32F0301M 的 HSI 48MHz）。
  *         本 SDK 的 SystemInit() 固定按 HSI 32MHz 配置系统时钟
  *         （sdk/cmsis/device/source/system_hk32f030m.c，SYSCLK_SOURCE 默认
  *         SYSCLK_SRC_HSI32M），且 HK32F030M 最高主频为 32MHz，
  *         故改为 32000000ul；SysTick 周期与 MCO 分频输出频率随之变化。
  */
#define SYSCLK_FREQ   32000000ul

void Systick_Init(void);
void MCO_Configurature(void);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* __MCU_H */

/************************ (C) COPYRIGHT HK32F030M_SDK *****END OF FILE****/
