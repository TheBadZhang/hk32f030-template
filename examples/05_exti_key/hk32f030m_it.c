/**
  ******************************************************************************
  * @file    hk32f030m_it.c
  * @brief   Interrupt Service Routines.
  * @note    例程 05：EXTI 按键中断处理（反转 LED）
  ******************************************************************************
  */

#include "main.h"
#include "hk32f030m_it.h"
#include "bsp_led.h"
#include "bsp_exti.h"

/******************************************************************************/

/*                 HK32F030M Peripherals Interrupt Handlers                   */
/******************************************************************************/
/**
  * @brief  KEY1(EXTI Line4) 中断处理
  */
void KEY1_IRQHandler(void)
{
  /* 确保是否产生了 EXTI Line 中断 */
  if (EXTI_GetITStatus(KEY1_INT_EXTI_LINE) != RESET)
  {
    /* LED1 取反 */
    LED1_TOGGLE;
    /* 清除中断标志位 */
    EXTI_ClearITPendingBit(KEY1_INT_EXTI_LINE);
  }
}

/**
  * @brief  KEY2(EXTI Line1) 中断处理
  */
void KEY2_IRQHandler(void)
{
  /* 确保是否产生了 EXTI Line 中断 */
  if (EXTI_GetITStatus(KEY2_INT_EXTI_LINE) != RESET)
  {
    /* LED2 取反 */
    LED2_TOGGLE;
    /* 清除中断标志位 */
    EXTI_ClearITPendingBit(KEY2_INT_EXTI_LINE);
  }
}

/************************ (C) COPYRIGHT HK32F030M_SDK *****END OF FILE****/
