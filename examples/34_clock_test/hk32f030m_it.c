/**
  ******************************************************************************
  * @file    hk32f030m_it.c
  * @brief   Interrupt Service Routines.
  * @note    例程 34：时钟测试（LSI RC 振荡器）
  *          移植自原厂 "2 Clock Test / 2 LSI 114Khz RC oscillator test" 的
  *          src/hk32f030m_it.c，保留 5 个 Cortex-M0 内核异常/中断服务函数。
  *          与原厂差异：SysTick_Handler 中调用 bsp_delay.c 的 hal_tick_inc()，
  *          为 delay_ms() 提供 1ms 时基（原厂为空函数，无延时时基需求；
  *          bsp_delay.c 中的 SysTick_Handler 是弱定义，被本文件强定义覆盖，
  *          所以必须在这里自行调用 hal_tick_inc()）。
  ******************************************************************************
  */

#include "main.h"
#include "hk32f030m_it.h"
#include "bsp_delay.h"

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
  * @note   为 bsp_delay.c 的延时功能累加毫秒计数
  */
void SysTick_Handler(void)
{
  hal_tick_inc();
}

/************************ (C) COPYRIGHT HK32F030M_SDK *****END OF FILE****/
