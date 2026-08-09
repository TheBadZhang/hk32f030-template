/**
  ******************************************************************************
  * @file    main.c
  * @author  HK32F030M_SDK
  * @brief   例程 29：ADC 单次轮询多通道采样
  * @note    移植自 hk32f030m-template-main 的 Examples/ADC/ADC_Single
  *          与 SDK 的 14_adc_multi（中断间断模式）不同：
  *          本例程使用单次转换 + 软件轮询 EOC，逐通道切换采样
  *          通道：PC4(AIN2)、PD3(AIN3)、PD2(AIN4)
  ******************************************************************************
  */

#include "main.h"
#include "bsp_usart.h"
#include "bsp_delay.h"

static void ADCx_GPIO_Config(void)
{
  GPIO_InitTypeDef GPIO_InitStructure;

  RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOC | RCC_AHBPeriph_GPIOD, ENABLE);
  /* PC4 (AIN2)，模拟输入 */
  GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_2;
  GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AN;
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_10MHz;
  GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_NOPULL;
  GPIO_Init(GPIOC, &GPIO_InitStructure);
  /* PD3 (AIN3) */
  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_3;
  GPIO_Init(GPIOD, &GPIO_InitStructure);
  /* PD2 (AIN4) */
  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2;
  GPIO_Init(GPIOD, &GPIO_InitStructure);
}

static void ADCx_Mode_Config(void)
{
  ADC_InitTypeDef ADC_InitStructure;

  RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC, ENABLE);
  ADC_DeInit(ADC1);

  /* 注意：该赋值必须显式给出（不反初始化会导致配置出错） */
  ADC_InitStructure.ADC_ExternalTrigConvEdge = ADC_ExternalTrigConvEdge_None;
  /* 单次转换模式（与 14_adc_multi 的连续模式不同） */
  ADC_InitStructure.ADC_ContinuousConvMode = DISABLE;
  /* 右对齐 */
  ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;
  /* 扫描方向 */
  ADC_InitStructure.ADC_ScanDirection = ADC_ScanDirection_Upward;
  ADC_Init(ADC1, &ADC_InitStructure);

  /* 校准 */
  ADC_GetCalibrationFactor(ADC1);

  /* 使能 ADC1 */
  ADC_Cmd(ADC1, ENABLE);
  while (!ADC_GetFlagStatus(ADC1, ADC_FLAG_ADRDY));
}

/**
  * @brief  按通道进行单次转换（软件轮询 EOC）
  * @param  ADC_Channel：ADC 通道
  * @retval 转换结果
  */
static uint16_t ADC_ConvertByChannel(uint32_t ADC_Channel)
{
  ADC_StopOfConversion(ADC1);
  ADC_ChannelConfig(ADC1, ADC_Channel, ADC_SampleTime_239_5Cycles);
  ADC_StartOfConversion(ADC1);
  /* 等待转换结束 */
  while (ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC) == RESET);
  return ADC_GetConversionValue(ADC1);
}

/**
  * @brief  主函数
  * @param  无
  * @retval 无
  */
int main(void)
{
  uint16_t ret;

  /* 串口 + SysTick 延时初始化 */
  USART_Config();
  delay_init();

  ADCx_GPIO_Config();
  ADCx_Mode_Config();

  printf("\r\n --- ADC 单次轮询多通道采样实验 --- \r\n");

  while (1)
  {
    ret = ADC_ConvertByChannel(ADC_Channel_2);
    printf("ADC CH2: %04X\r\n", ret);

    ret = ADC_ConvertByChannel(ADC_Channel_3);
    printf("ADC CH3: %04X\r\n", ret);

    ret = ADC_ConvertByChannel(ADC_Channel_4);
    printf("ADC CH4: %04X\r\n\r\n", ret);

    delay_ms(500);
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
