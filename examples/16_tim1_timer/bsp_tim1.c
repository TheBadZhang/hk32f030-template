/**
  ******************************************************************************
  * @file    bsp_tim1.c
  * @author  HK32F030M_SDK
  * @brief   高级定时器 TIM1 定时源码
  * @note    根据官方例程 "16 TIM——高级定时器-定时" 移植
  ******************************************************************************
  */

#include "bsp_tim1.h"

/**
  * @brief  中断优先级配置
  * @param  无
  * @retval 无
  */
static void ADVANCE_TIM_NVIC_Config(void)
{
  NVIC_InitTypeDef NVIC_InitStructure;

  /* 设置中断来源 */
  NVIC_InitStructure.NVIC_IRQChannel = ADVANCE_TIM_IRQ;
  /* 设置优先级为 3 */
  NVIC_InitStructure.NVIC_IRQChannelPriority = 3;
  NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
  NVIC_Init(&NVIC_InitStructure);
}

/**
  * @brief  定时器模式配置
  * @param  无
  * @retval 无
  */
static void ADVANCE_TIM_Mode_Config(void)
{
  TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;

  /* 开启定时器时钟，即内部时钟 CK_INT=32M */
  ADVANCE_TIM_APBxClock_FUN(ADVANCE_TIM_CLK, ENABLE);
  /* 自动重装载寄存器的值，累计 TIM_Period+1 个频率后产生一个更新或者中断 */
  TIM_TimeBaseStructure.TIM_Period = ADVANCE_TIM_Period;
  /* 时钟预分频数 */
  TIM_TimeBaseStructure.TIM_Prescaler = ADVANCE_TIM_Prescaler;
  /* 时钟分频因子 */
  TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
  /* 计数器计数模式，设置为向上计数 */
  TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
  /* 重复计数器的值 */
  TIM_TimeBaseStructure.TIM_RepetitionCounter = 0;
  /* 初始化定时器 */
  TIM_TimeBaseInit(ADVANCE_TIM, &TIM_TimeBaseStructure);

  /* 清除计数器中断标志位 */
  TIM_ClearFlag(ADVANCE_TIM, TIM_FLAG_Update);

  /* 开启计数器中断 */
  TIM_ITConfig(ADVANCE_TIM, TIM_IT_Update, ENABLE);

  /* 使能计数器 */
  TIM_Cmd(ADVANCE_TIM, ENABLE);
}

/**
  * @brief  高级定时器初始化
  * @param  无
  * @retval 无
  */
void ADVANCE_TIM_Init(void)
{
  ADVANCE_TIM_NVIC_Config();
  ADVANCE_TIM_Mode_Config();
}

/*********************************************END OF FILE**********************/
