/**
  ******************************************************************************
  * @file    hk32f030m_it.c
  * @brief   Interrupt Service Routines.
  * @note    例程 14：ADC EOC 分通道存值 + EOSEQ 置序列完成标志
  ******************************************************************************
  */

#include "main.h"
#include "hk32f030m_it.h"
#include "bsp_usart.h"
#include "bsp_adc.h"

extern __IO uint16_t ADC_Channel1_ConvertedValue;
extern __IO uint16_t ADC_Channel3_ConvertedValue;
extern __IO uint16_t ADC_Channel4_ConvertedValue;
extern uint8_t ADC_SEQ_FLAG;

/******************************************************************************/

/*                 HK32F030M Peripherals Interrupt Handlers                   */
/******************************************************************************/
/**
  * @brief  ADC 中断服务函数
  */
void ADC_IRQHandler(void)
{
  static uint8_t count = 0;

  if (ADC_GetITStatus(ADCx, ADC_IT_EOC) == SET)
  {
    ADC_ClearITPendingBit(ADCx, ADC_IT_EOC);
    /* 读取 ADC 的转换值 */
    if (count == 0)
    {
      ADC_Channel1_ConvertedValue = ADC_GetConversionValue(ADCx);
    }

    if (count == 1)
    {
      ADC_Channel3_ConvertedValue = ADC_GetConversionValue(ADCx);
    }

    if (count == 2)
    {
      ADC_Channel4_ConvertedValue = ADC_GetConversionValue(ADCx);
    }

    count++;
  }

  if (ADC_GetITStatus(ADCx, ADC_IT_EOSEQ) == SET)
  {
    ADC_ClearITPendingBit(ADCx, ADC_IT_EOSEQ);
    ADC_SEQ_FLAG = SET;
    count = 0;
  }
}

/************************ (C) COPYRIGHT HK32F030M_SDK *****END OF FILE****/
