/**
  ******************************************************************************
  * @file    hk32f030m_it.c
  * @brief   Interrupt Service Routines.
  * @note    例程 13：ADC EOC 中断读取转换值
  ******************************************************************************
  */

#include "main.h"
#include "hk32f030m_it.h"
#include "bsp_usart.h"
#include "bsp_adc.h"

extern __IO uint16_t ADC_ConvertedValue;

/******************************************************************************/

/*                 HK32F030M Peripherals Interrupt Handlers                   */
/******************************************************************************/
/**
  * @brief  ADC 中断服务函数（读取转换值）
  */
void ADC_IRQHandler(void)
{
  if (ADC_GetITStatus(ADCx, ADC_IT_EOC) == SET)
  {
    /* 读取 ADC 的转换值 */
    ADC_ConvertedValue = ADC_GetConversionValue(ADCx);
  }
  ADC_ClearITPendingBit(ADCx, ADC_IT_EOC);
}

/************************ (C) COPYRIGHT HK32F030M_SDK *****END OF FILE****/
