/**
  ******************************************************************************
  * @file    bsp_tim1_capture.c
  * @author  HK32F030M_SDK
  * @brief   高级定时器 TIM1 PWM 输入捕获源码
  * @note    根据官方例程 "18 TIM——高级定时器-PWM输入捕获" 移植
  *          TIM1 CH2=PD2 输入捕获，从模式复位测量频率/占空比
  ******************************************************************************
  */

#include "bsp_tim1_capture.h"

/**
  * @brief  输入捕获 GPIO 初始化
  * @param  无
  * @retval 无
  */
static void ADVANCE_TIM_GPIO_Config(void)
{
  GPIO_InitTypeDef GPIO_InitStructure;

  /* 输出比较通道 GPIO 初始化 */
  RCC_AHBPeriphClockCmd(ADVANCE_TIM_CH1_GPIO_CLK, ENABLE);

  /* 配置 GPIO 的复用功能 */
  GPIO_PinAFConfig(ADVANCE_TIM_CH2_PORT, ADVANCE_TIM_CH2_PinSource, ADVANCE_TIM_CH2_GPIO_AF);

  GPIO_InitStructure.GPIO_Pin   = ADVANCE_TIM_CH2_PIN;
  GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF;
  GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_10MHz;
  GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_NOPULL;
  GPIO_InitStructure.GPIO_Schmit = GPIO_Schmit_Disable;
  /* 初始化 IO 配置 */
  GPIO_Init(ADVANCE_TIM_CH2_PORT, &GPIO_InitStructure);
}

/**
  * @brief  输入捕获模式配置
  * @param  无
  * @retval 无
  */
static void ADVANCE_TIM_Mode_Config(void)
{
  TIM_ICInitTypeDef TIM_ICInitStructure;
  NVIC_InitTypeDef NVIC_InitStructure;

  /* 开启定时器时钟，即内部时钟 CK_INT=32M */
  ADVANCE_TIM_APBxClock_FUN(ADVANCE_TIM_CLK, ENABLE);

  /* 配置 TIM1 CH2 */
  TIM_ICInitStructure.TIM_Channel = TIM_Channel_2;
  TIM_ICInitStructure.TIM_ICPolarity = TIM_ICPolarity_Rising;
  TIM_ICInitStructure.TIM_ICSelection = TIM_ICSelection_DirectTI;
  TIM_ICInitStructure.TIM_ICPrescaler = TIM_ICPSC_DIV1;
  TIM_ICInitStructure.TIM_ICFilter = 0x0;

  /* 使能 TIM1 捕获比较中断 */
  NVIC_InitStructure.NVIC_IRQChannel = TIM1_CC_IRQn;
  NVIC_InitStructure.NVIC_IRQChannelPriority = 0;
  NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
  NVIC_Init(&NVIC_InitStructure);

  TIM_PWMIConfig(TIM1, &TIM_ICInitStructure);

  /* 选择 TIM1 输入触发：TI2FP2 */
  TIM_SelectInputTrigger(TIM1, TIM_TS_TI2FP2);

  /* 从模式复位计数器 */
  TIM_SelectSlaveMode(TIM1, TIM_SlaveMode_Reset);

  /* 使能主从模式 */
  TIM_SelectMasterSlaveMode(TIM1, TIM_MasterSlaveMode_Enable);

  /* 使能 TIM1 */
  TIM_Cmd(TIM1, ENABLE);

  /* 使能 TIM1 捕获比较 2 中断 */
  TIM_ITConfig(TIM1, TIM_IT_CC2, ENABLE);
}

/**
  * @brief  高级定时器输入捕获初始化
  * @param  无
  * @retval 无
  */
void ADVANCE_TIM_Init(void)
{
  ADVANCE_TIM_GPIO_Config();
  ADVANCE_TIM_Mode_Config();
}

/*********************************************END OF FILE**********************/
