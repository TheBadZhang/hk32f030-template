/**
  ******************************************************************************
  * @file    hk32f030m_it.c
  * @brief   Interrupt Service Routines.
  * @note    例程 22：KEY 中断唤醒（LED3_ON + 串口提示）
  *          USART1_IRQHandler 由 SDK 的 bsp_usart.c 提供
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
  * @brief  KEY1 中断服务函数（唤醒）
  */
void KEY1_IRQHandler(void)
{
  /* 确保是否产生了 EXTI Line 中断 */
  if (EXTI_GetITStatus(KEY1_INT_EXTI_LINE) != RESET)
  {
    LED3_ON;
    printf("\r\n KEY1按键中断唤醒 \r\n");
    EXTI_ClearITPendingBit(KEY1_INT_EXTI_LINE);
  }
}

/**
  * @brief  KEY2 中断服务函数（唤醒）
  */
void KEY2_IRQHandler(void)
{
  /* 确保是否产生了 EXTI Line 中断 */
  if (EXTI_GetITStatus(KEY2_INT_EXTI_LINE) != RESET)
  {
    LED3_ON;
    printf("\r\n KEY2按键中断唤醒 \r\n");
    EXTI_ClearITPendingBit(KEY2_INT_EXTI_LINE);
  }
}

/************************ (C) COPYRIGHT HK32F030M_SDK *****END OF FILE****/
