/**
  ******************************************************************************
  * @file    hk32f030m_it.c
  * @brief   Interrupt Service Routines.
  * @note    例程 06：SysTick 中断中调用 TimingDelay_Decrement 实现延时
  ******************************************************************************
  */

#include "main.h"
#include "hk32f030m_it.h"
#include "bsp_systick.h"


/**
  * @brief  SysTick 中断服务函数
  */
void SysTick_Handler(void)
{
  TimingDelay_Decrement();
}

/************************ (C) COPYRIGHT HK32F030M_SDK *****END OF FILE****/
