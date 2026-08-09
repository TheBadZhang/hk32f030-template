/**
  ******************************************************************************
  * @file    main.c
  * @author  HK32F030M_SDK
  * @brief   例程 13：ADC 单通道采样（中断读取）
  * @note    移植自官方例程 "13 ADC——单通道（中断读取）"
  *          PD2(ADC_Channel_4) 连续采样，EOC 中断中更新转换值，串口打印电压
  ******************************************************************************
  */

#include "main.h"
#include "bsp_usart.h"
#include "bsp_adc.h"

extern __IO uint16_t ADC_ConvertedValue;

/* 局部变量，用于保存转换计算后的电压值 */
float ADC_ConvertedValueLocal;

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

  printf("\r\n ---这是一个ADC单通道中断读取实验--- \r\n");

  while (1)
  {
    ADC_ConvertedValueLocal = (float)ADC_ConvertedValue / 4096 * 3.3;

    printf("\r\n The current AD value = 0x%04X \r\n", ADC_ConvertedValue);
    printf("\r\n The current AD value = %f V \r\n", ADC_ConvertedValueLocal);
    printf("\r\n\r\n");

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
