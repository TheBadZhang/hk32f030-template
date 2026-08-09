/**
  ******************************************************************************
  * @file    main.c
  * @author  HK32F030M_SDK
  * @brief   例程 14：ADC 多通道采样（间断模式）
  * @note    移植自官方例程 "14 ADC——多通道（间断模式）"
  *          3 通道（PD6/PD3/PD2）连续采样，EOC 分通道存值，EOSEQ 置标志，
  *          main 轮询标志打印三路电压
  ******************************************************************************
  */

#include "main.h"
#include "bsp_usart.h"
#include "bsp_adc.h"

extern __IO uint16_t ADC_Channel1_ConvertedValue;
extern __IO uint16_t ADC_Channel3_ConvertedValue;
extern __IO uint16_t ADC_Channel4_ConvertedValue;
extern uint8_t ADC_SEQ_FLAG;

/* 局部变量，用于保存转换计算后的电压值 */
float ADC_ConvertedValueLocal[3];

/* 软件延时 */
void Delay(__IO uint32_t nCount)
{
  for (; nCount != 0; nCount--);
}

/**
  * @brief  主函数
  * @param  无
  * @retval 无
  */
int main(void)
{
  /* 配置串口为：115200 8-N-1 */
  USART_Config();

  ADCx_Init();

  printf("\r\n ---这是一个ADC多通道中断读取实验--- \r\n");

  while (1)
  {
    if (ADC_SEQ_FLAG == SET)
    {
      ADC_SEQ_FLAG = RESET;

      ADC_ConvertedValueLocal[0] = (float)ADC_Channel1_ConvertedValue / 4096 * 3.3;
      ADC_ConvertedValueLocal[1] = (float)ADC_Channel3_ConvertedValue / 4096 * 3.3;
      ADC_ConvertedValueLocal[2] = (float)ADC_Channel4_ConvertedValue / 4096 * 3.3;

      printf("\r\n CH1 value = %f V \r\n", ADC_ConvertedValueLocal[0]);
      printf("\r\n CH3 value = %f V \r\n", ADC_ConvertedValueLocal[1]);
      printf("\r\n CH4 value = %f V \r\n", ADC_ConvertedValueLocal[2]);
    }
    Delay(0xfffff);
  }
}

#ifdef  USE_FULL_ASSERT
void assert_failed(char* file, uint32_t line)
{
  while (1)
  {
  }
}
#endif /* USE_FULL_ASSERT */
