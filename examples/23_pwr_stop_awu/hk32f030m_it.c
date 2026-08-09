/**
  ******************************************************************************
  * @file    hk32f030m_it.c
  * @brief   Interrupt Service Routines.
  * @note    例程 23：AWU EXTI11 中断唤醒
  *          USART1_IRQHandler 由 SDK 的 bsp_usart.c 提供
  ******************************************************************************
  */

#include "main.h"
#include "hk32f030m_it.h"
#include "bsp_led.h"

/******************************************************************************/

/*                 HK32F030M Peripherals Interrupt Handlers                   */
/******************************************************************************/
/**
  * @brief  EXTI11 中断服务函数（AWU 唤醒）
  */
void EXTI11_IRQHandler(void)
{
  uint8_t t = 100;

  /* 确保是否产生了 EXTI Line 中断 */
  if (EXTI_GetITStatus(EXTI_Line11) != RESET)
  {
    LED3_ON;

    while (t--);  /* 加点延时，确保串口时钟已恢复正常 */

    printf("\r\n AWU中断唤醒 \r\n");
    EXTI_ClearITPendingBit(EXTI_Line11);
  }
}

/************************ (C) COPYRIGHT HK32F030M_SDK *****END OF FILE****/
