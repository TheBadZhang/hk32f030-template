/**
  ******************************************************************************
  * @file    hk32f030m_it.c
  * @brief   Interrupt Service Routines.
  * @note    例程 18：TIM1 捕获比较中断，计算 PWM 频率/占空比
  ******************************************************************************
  */

#include "main.h"
#include "hk32f030m_it.h"
#include "hk32f030m.h"

/* Private variables */
uint16_t IC2Value = 0;
uint16_t DutyCycle = 0;
uint32_t Frequency = 0;

/******************************************************************************/

/*                 HK32F030M Peripherals Interrupt Handlers                   */
/******************************************************************************/
/**
  * @brief  TIM1 捕获比较中断服务函数（计算频率与占空比）
  */
void TIM1_CC_IRQHandler(void)
{
  /* 清除捕获比较中断标志位 */
  TIM_ClearITPendingBit(TIM1, TIM_IT_CC2);

  /* 获取输入捕获值 */
  IC2Value = TIM_GetCapture2(TIM1);

  if (IC2Value != 0)
  {
    /* 占空比计算 */
    DutyCycle = (TIM_GetCapture1(TIM1) * 100) / IC2Value;

    /* 频率计算 */
    Frequency = SystemCoreClock / IC2Value;
  }
  else
  {
    DutyCycle = 0;
    Frequency = 0;
  }
}

/************************ (C) COPYRIGHT HK32F030M_SDK *****END OF FILE****/
