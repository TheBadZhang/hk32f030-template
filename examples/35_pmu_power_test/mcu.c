/**
  ******************************************************************************
  * @file    mcu.c
  * @brief   MCU 级初始化（SysTick、MCO）
  * @note    例程 35：PMU 低功耗测试
  *          移植自原厂 "3 PMU and PowerConsumption Test / LowPowerMode /
  *          1_SleepMode_WakeupBySystemTicker / src/mcu.c"。
  *          原厂 mcu.c 中的 SysTick_Config()/NVIC_EnableIRQ()/RCC_MCOConfig()/
  *          GPIO_Init() 等 API 在 SDK hklib 中同名且语义一致，直接沿用；
  *          仅 SYSCLK_FREQ 由 48000000ul 改为 32000000ul（原因见 mcu.h）。
  ******************************************************************************
  */

#include "mcu.h"

/**
  * @brief  配置 SysTick 为 10Hz 中断（每 100ms 触发一次）并使能中断
  * @note   原厂实现保持不变：SysTick_Config(SYSCLK_FREQ/10) + NVIC_EnableIRQ
  */
void Systick_Init(void)
{
  SysTick_Config(SYSCLK_FREQ / 10U);
  NVIC_EnableIRQ(SysTick_IRQn);
}

/**
  * @brief  配置 PC3 为 MCO 输出（SYSCLK/2）
  * @note   原厂实现保持不变：PC3 复用 AF5（MCO），MCO 源为 SYSCLK、2 分频
  */
void MCO_Configurature(void)
{
  GPIO_InitTypeDef m_gpio;

  RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOC, ENABLE);

  m_gpio.GPIO_Mode  = GPIO_Mode_AF;
  m_gpio.GPIO_OType = GPIO_OType_PP;
  m_gpio.GPIO_Pin   = GPIO_Pin_3;
  m_gpio.GPIO_PuPd  = GPIO_PuPd_NOPULL;
  m_gpio.GPIO_Speed = GPIO_Speed_10MHz;
  GPIO_Init(GPIOC, &m_gpio);
  GPIO_PinAFConfig(GPIOC, GPIO_PinSource3, GPIO_AF_5);

  RCC_MCOConfig(RCC_MCOSource_SYSCLK, RCC_MCOPrescaler_2);
}

/************************ (C) COPYRIGHT HK32F030M_SDK *****END OF FILE****/
