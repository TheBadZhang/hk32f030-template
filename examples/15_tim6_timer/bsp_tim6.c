/**
  ******************************************************************************
  * @file    bsp_tim6.c
  * @author  HK32F030M_SDK
  * @brief   基本定时器 TIM6 定时源码
  * @note    根据官方例程 "15 TIM——基本定时器-定时" 移植
  *          注意：TIM_TimeBaseInitTypeDef 有 5 个成员，TIM6 只有
  *          TIM_Prescaler 和 TIM_Period 有效，其余 3 个成员不用管
  ******************************************************************************
  */

#include "bsp_tim6.h"

/**
  * @brief  中断优先级配置
  * @param  无
  * @retval 无
  */
static void BASIC_TIM_NVIC_Config(void)
{
  NVIC_InitTypeDef NVIC_InitStructure;

  /* 设置中断来源 */
  NVIC_InitStructure.NVIC_IRQChannel = BASIC_TIM_IRQ;
  /* 设置优先级为 */
  NVIC_InitStructure.NVIC_IRQChannelPriority = 1;
  NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
  NVIC_Init(&NVIC_InitStructure);
}

/**
  * @brief  定时器模式配置
  * @param  无
  * @retval 无
  */
static void BASIC_TIM_Mode_Config(void)
{
  TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;

  /* 开启定时器时钟，即内部时钟 CK_INT=32M */
  BASIC_TIM_APBxClock_FUN(BASIC_TIM_CLK, ENABLE);

  /* 自动重装载寄存器的值，累计 TIM_Period+1 个频率后产生一个更新或者中断 */
  TIM_TimeBaseStructure.TIM_Period = BASIC_TIM_Period;

  /* 时钟预分频数 */
  TIM_TimeBaseStructure.TIM_Prescaler = BASIC_TIM_Prescaler;

  /* 初始化定时器 */
  TIM_TimeBaseInit(BASIC_TIM, &TIM_TimeBaseStructure);

  /* 清除计数器中断标志位 */
  TIM_ClearFlag(BASIC_TIM, TIM_FLAG_Update);

  /* 开启计数器中断 */
  TIM_ITConfig(BASIC_TIM, TIM_IT_Update, ENABLE);

  /* 使能计数器 */
  TIM_Cmd(BASIC_TIM, ENABLE);
}

/**
  * @brief  基本定时器初始化
  * @param  无
  * @retval 无
  */
void BASIC_TIM_Init(void)
{
  BASIC_TIM_NVIC_Config();
  BASIC_TIM_Mode_Config();
}

/*********************************************END OF FILE**********************/
