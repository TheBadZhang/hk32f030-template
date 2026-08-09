/**
  ******************************************************************************
  * @file    bsp_adc.c
  * @author  HK32F030M_SDK
  * @brief   ADC 多通道采样源码（3 通道，EOC + EOSEQ 中断）
  * @note    根据官方例程 "14 ADC——多通道（间断模式）" 移植
  ******************************************************************************
  */

#include "bsp_adc.h"

__IO uint16_t ADC_Channel1_ConvertedValue;
__IO uint16_t ADC_Channel3_ConvertedValue;
__IO uint16_t ADC_Channel4_ConvertedValue;

uint8_t ADC_SEQ_FLAG = RESET;

/**
  * @brief  ADC GPIO 初始化
  * @param  无
  * @retval 无
  */
static void ADCx_GPIO_Config(void)
{
  GPIO_InitTypeDef GPIO_InitStructure;

  /* 打开 ADC IO 端口时钟 */
  ADC_GPIO_AHBxClock_FUN(ADC_GPIO_CLK, ENABLE);

  /* 配置 ADC IO 引脚模式（必须为模拟输入） */
  GPIO_InitStructure.GPIO_Pin  = ADC_PIN_6 | ADC_PIN_3 | ADC_PIN_2;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AN;
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_10MHz;

  /* 初始化 ADC IO */
  GPIO_Init(ADC_PORT, &GPIO_InitStructure);
}

/**
  * @brief  配置 ADC 工作模式
  * @param  无
  * @retval 无
  */
static void ADCx_Mode_Config(void)
{
  ADC_InitTypeDef ADC_InitStructure;

  /* 打开 ADC 时钟 */
  ADC_APBxClock_FUN(ADC_CLK, ENABLE);

  ADC_DeInit(ADC1);

  /* ADC_StructInit 反初始化非常必要，不进行反初始化会导致 ADC 的配置参数出错 */
  ADC_StructInit(&ADC_InitStructure);

  /* ADC 模式配置：连续转换模式 */
  ADC_InitStructure.ADC_ContinuousConvMode = ENABLE;
  /* 不用外部触发转换，软件开启即可 */
  ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConvEdge_None;
  /* 转换结果数据右对齐方式 */
  ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;
  /* ADC 转换扫描方式向：从小到大 */
  ADC_InitStructure.ADC_ScanDirection = ADC_ScanDirection_Upward;
  /* 初始化 ADC */
  ADC_Init(ADCx, &ADC_InitStructure);

  /* 配置 ADC 通道转换时间 */
  ADC_ChannelConfig(ADCx, ADC_CHANNEL1 | ADC_CHANNEL3 | ADC_CHANNEL4, ADC_SampleTime_239_5Cycles);

  /* 对 ADC 进行校准 */
  ADC_GetCalibrationFactor(ADC1);

  /* ADC 转换结束产生中断，在中断服务程序中读取转换值 */
  ADC_ITConfig(ADCx, ADC_IT_EOC, ENABLE);

  /* ADC 序列转换完成中断 */
  ADC_ITConfig(ADCx, ADC_IT_EOSEQ, ENABLE);

  /* Enable ADC1 */
  ADC_Cmd(ADCx, ENABLE);

  while (!ADC_GetFlagStatus(ADCx, ADC_FLAG_ADRDY));

  /* 由于没有采用外部触发，所以使用软件触发 ADC 转换 */
  ADC_StartOfConversion(ADCx);
}

/**
  * @brief  ADC 中断优先级配置
  * @param  无
  * @retval 无
  */
static void ADC_NVIC_Config(void)
{
  NVIC_InitTypeDef NVIC_InitStructure;

  /* 配置中断优先级 */
  NVIC_InitStructure.NVIC_IRQChannel = ADC_IRQ;
  NVIC_InitStructure.NVIC_IRQChannelPriority = 1;
  NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
  NVIC_Init(&NVIC_InitStructure);
}

/**
  * @brief  ADC 初始化
  * @param  无
  * @retval 无
  */
void ADCx_Init(void)
{
  ADCx_GPIO_Config();
  ADCx_Mode_Config();
  ADC_NVIC_Config();
}

/*********************************************END OF FILE**********************/
