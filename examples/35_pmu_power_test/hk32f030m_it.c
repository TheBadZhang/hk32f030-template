/**
  ******************************************************************************
  * @file    hk32f030m_it.c
  * @brief   Interrupt Service Routines.
  * @note    例程 35：PMU 低功耗测试（Sleep 模式 + SysTick 唤醒）
  *          移植自原厂 "1_SleepMode_WakeupBySystemTicker / src/hk32f030m_it.c"，
  *          保留 5 个 Cortex-M0 内核异常/中断服务函数。
  *          与原厂差异：原厂 SysTick_Handler 为空函数，main.c 中定义的
  *          sysTickIntFlag 没有被任何代码使用；本移植在 SysTick_Handler 中置位
  *          该标志，供主循环判断"已从 Sleep 唤醒"（详见 NOTES.md）。
  ******************************************************************************
  */

#include "main.h"
#include "hk32f030m_it.h"

/* 主循环中的 SysTick 唤醒标志（在 main.c 中定义） */
extern volatile uint8_t sysTickIntFlag;

/******************************************************************************/
/*           Cortex-M0 Processor Interruption and Exception Handlers          */
/******************************************************************************/

/**
  * @brief  NMI 不可屏蔽中断服务函数
  * @note   本应用不使用 NMI；保留原厂空实现
  */
void NMI_Handler(void)
{
}

/**
  * @brief  HardFault 硬件错误中断服务函数
  * @note   进入死循环，便于调试器定位；保留原厂行为
  */
void HardFault_Handler(void)
{
  while (1)
  {
  }
}

/**
  * @brief  SVC 系统服务调用中断服务函数
  * @note   本应用不使用 SVC；保留原厂空实现
  */
void SVC_Handler(void)
{
}

/**
  * @brief  PendSV 可挂起系统服务中断服务函数
  * @note   本应用不使用 PendSV；保留原厂空实现
  */
void PendSV_Handler(void)
{
}

/**
  * @brief  SysTick 系统滴答中断服务函数
  * @note   原厂为空函数；本移植置位唤醒标志，使主循环每 100ms 被唤醒一次
  */
void SysTick_Handler(void)
{
  sysTickIntFlag = 1;
}

/************************ (C) COPYRIGHT HK32F030M_SDK *****END OF FILE****/
