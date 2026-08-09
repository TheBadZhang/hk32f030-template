/**
  ******************************************************************************
  * @file    hk32f030m_it.c
  * @brief   Interrupt Service Routines.
  * @note    例程 17：TIM1 更新中断 time++
  ******************************************************************************
  */

#include "main.h"
#include "hk32f030m_it.h"
#include "hk32f030m_tim.h"
#include "bsp_tim1_pwm.h"

extern volatile uint32_t time;

/******************************************************************************/

/*                 HK32F030M Peripherals Interrupt Handlers                   */
/******************************************************************************/
/**
  * @brief  TIM1 更新中断服务函数
  */
void ADVANCE_TIM_IRQHandler(void)
{
  if (TIM_GetITStatus(ADVANCE_TIM, TIM_IT_Update) != RESET)
  {
    time++;
    TIM_ClearITPendingBit(ADVANCE_TIM, TIM_FLAG_Update);
  }
}

/************************ (C) COPYRIGHT HK32F030M_SDK *****END OF FILE****/
