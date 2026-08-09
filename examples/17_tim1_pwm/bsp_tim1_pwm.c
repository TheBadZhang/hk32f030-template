/**
  ******************************************************************************
  * @file    bsp_tim1_pwm.c
  * @author  HK32F030M_SDK
  * @brief   高级定时器 TIM1 PWM 互补输出带死区时间 源码
  * @note    根据官方例程 "17 TIM——高级定时器-PWM互补输出带死区时间" 移植
  ******************************************************************************
  */

#include "bsp_tim1_pwm.h"

/**
  * @brief  PWM 输出 GPIO 初始化
  * @param  无
  * @retval 无
  */
static void ADVANCE_TIM_GPIO_Config(void)
{
  GPIO_InitTypeDef GPIO_InitStructure;

  /* 输出比较通道 GPIO 初始化 */
  RCC_AHBPeriphClockCmd(ADVANCE_TIM_CH1_GPIO_CLK, ENABLE);
  GPIO_PinAFConfig(ADVANCE_TIM_CH1_PORT, ADVANCE_TIM_CH1_PinSource, ADVANCE_TIM_CH1_GPIO_AF);

  GPIO_InitStructure.GPIO_Pin   = ADVANCE_TIM_CH1_PIN;
  GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF;
  GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_10MHz;
  GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_NOPULL;
  GPIO_InitStructure.GPIO_Schmit = GPIO_Schmit_Disable;
  GPIO_Init(ADVANCE_TIM_CH1_PORT, &GPIO_InitStructure);

  /* 输出比较互补通道 GPIO 初始化 */
  RCC_AHBPeriphClockCmd(ADVANCE_TIM_CH1N_GPIO_CLK, ENABLE);
  GPIO_PinAFConfig(ADVANCE_TIM_CH1N_PORT, ADVANCE_TIM_CH1N_PinSource, ADVANCE_TIM_CH1N_GPIO_AF);

  GPIO_InitStructure.GPIO_Pin = ADVANCE_TIM_CH1N_PIN;
  GPIO_Init(ADVANCE_TIM_CH1N_PORT, &GPIO_InitStructure);

  /* 输出比较通道刹车通道 GPIO 初始化 */
  RCC_AHBPeriphClockCmd(ADVANCE_TIM_BKIN_GPIO_CLK, ENABLE);
  GPIO_PinAFConfig(ADVANCE_TIM_BKIN_PORT, ADVANCE_TIM_BKIN_PinSource, ADVANCE_TIM_BKIN_GPIO_AF);
  GPIO_InitStructure.GPIO_Pin = ADVANCE_TIM_CH1N_PIN;
  /* BKIN 引脚由于下拉，默认是低电平 */
  GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_DOWN;
  GPIO_Init(ADVANCE_TIM_BKIN_PORT, &GPIO_InitStructure);
}

/**
  * @brief  PWM 模式配置
  * @param  无
  * @retval 无
  */
static void ADVANCE_TIM_Mode_Config(void)
{
  /* 开启定时器时钟，即内部时钟 CK_INT=32M */
  ADVANCE_TIM_APBxClock_FUN(ADVANCE_TIM_CLK, ENABLE);

  /*--------------------时基结构体初始化-------------------------*/
  TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
  /* 自动重装载寄存器的值 */
  TIM_TimeBaseStructure.TIM_Period = ADVANCE_TIM_PERIOD;
  /* 驱动 CNT 计数器的时钟 = Fck_int/(psc+1) */
  TIM_TimeBaseStructure.TIM_Prescaler = ADVANCE_TIM_PSC;
  /* 时钟分频因子，配置死区时间时需要用到 */
  TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
  /* 计数器计数模式，设置为向上计数 */
  TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
  /* 重复计数器的值 */
  TIM_TimeBaseStructure.TIM_RepetitionCounter = 0;
  /* 初始化定时器 */
  TIM_TimeBaseInit(ADVANCE_TIM, &TIM_TimeBaseStructure);

  /*--------------------输出比较结构体初始化-------------------*/
  TIM_OCInitTypeDef TIM_OCInitStructure;
  /* 配置为 PWM 模式 1 */
  TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1;
  /* 输出使能 */
  TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;
  /* 互补输出使能 */
  TIM_OCInitStructure.TIM_OutputNState = TIM_OutputNState_Enable;
  /* 设置占空比大小 */
  TIM_OCInitStructure.TIM_Pulse = ADVANCE_TIM_PULSE;
  /* 输出通道电平极性配置 */
  TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High;
  /* 互补输出通道电平极性配置 */
  TIM_OCInitStructure.TIM_OCNPolarity = TIM_OCNPolarity_High;
  /* 输出通道空闲电平极性配置 */
  TIM_OCInitStructure.TIM_OCIdleState = TIM_OCIdleState_Set;
  /* 互补输出通道空闲电平极性配置 */
  TIM_OCInitStructure.TIM_OCNIdleState = TIM_OCNIdleState_Reset;
  TIM_OC1Init(ADVANCE_TIM, &TIM_OCInitStructure);
  TIM_OC1PreloadConfig(ADVANCE_TIM, TIM_OCPreload_Enable);

  /*-------------------刹车和死区结构体初始化-------------------*/
  TIM_BDTRInitTypeDef TIM_BDTRInitStructure;
  TIM_BDTRInitStructure.TIM_OSSRState = TIM_OSSRState_Enable;
  TIM_BDTRInitStructure.TIM_OSSIState = TIM_OSSIState_Enable;
  TIM_BDTRInitStructure.TIM_LOCKLevel = TIM_LOCKLevel_1;
  /* 输出比较信号死区时间配置，这里配置的死区时间为 152ns */
  TIM_BDTRInitStructure.TIM_DeadTime = 11;
  TIM_BDTRInitStructure.TIM_Break = TIM_Break_Enable;
  /* 当 BKIN 引脚检测到高电平的时候，输出比较信号被禁止 */
  TIM_BDTRInitStructure.TIM_BreakPolarity = TIM_BreakPolarity_High;
  TIM_BDTRInitStructure.TIM_AutomaticOutput = TIM_AutomaticOutput_Enable;
  TIM_BDTRConfig(ADVANCE_TIM, &TIM_BDTRInitStructure);

  /* 使能计数器 */
  TIM_Cmd(ADVANCE_TIM, ENABLE);
  /* 主输出使能，当使用的是通用定时器时，这句不需要 */
  TIM_CtrlPWMOutputs(ADVANCE_TIM, ENABLE);
}

/**
  * @brief  高级定时器 PWM 初始化
  * @param  无
  * @retval 无
  */
void ADVANCE_TIM_Init(void)
{
  ADVANCE_TIM_GPIO_Config();
  ADVANCE_TIM_Mode_Config();
}

/*********************************************END OF FILE**********************/
