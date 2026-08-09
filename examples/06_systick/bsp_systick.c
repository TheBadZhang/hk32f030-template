/**
  ******************************************************************************
  * @file    bsp_systick.c
  * @author  HK32F030M_SDK
  * @brief   基于 SysTick 中断的系统定时器源码
  * @note    根据官方例程 "06 SysTick——系统定时器" 移植
  *          SysTick_Config 配置后，SysTick_Handler 中调用 TimingDelay_Decrement
  ******************************************************************************
  */

#include "bsp_systick.h"

static __IO uint32_t TimingDelay;

/**
  * @brief  启动系统滴答定时器 SysTick
  * @param  无
  * @retval 无
  */
void SysTick_Init(void)
{
  /* SystemFrequency / 1000    1ms 中断一次
   * SystemFrequency / 100000  10us 中断一次
   * SystemFrequency / 1000000 1us 中断一次
   */
  if (SysTick_Config(SystemCoreClock / 100000))
  {
    /* Capture error */
    while (1);
  }
}

/**
  * @brief   us 延时程序，10us 为一个单位
  * @param  nTime：Delay_us(1) 则实现的延时为 1 * 10us = 10us
  * @retval 无
  */
void Delay_us(__IO uint32_t nTime)
{
  TimingDelay = nTime;

  /* 使能滴答定时器 */
  SysTick->CTRL |= SysTick_CTRL_ENABLE_Msk;

  while (TimingDelay != 0);
}

/**
  * @brief  获取节拍程序
  * @param  无
  * @retval 无
  * @attention 在 SysTick 中断函数 SysTick_Handler() 调用
  */
void TimingDelay_Decrement(void)
{
  if (TimingDelay != 0x00)
  {
    TimingDelay--;
  }
}

/**
  * @brief  查询方式的 us 延时
  * @param  us：延时微秒数
  * @retval 无
  */
void SysTick_Delay_Us(__IO uint32_t us)
{
  uint32_t i;
  SysTick_Config(SystemCoreClock / 1000000);

  for (i = 0; i < us; i++)
  {
    /* 当计数器的值减小到 0 的时候，CTRL 寄存器的位 16 会置 1 */
    while (!((SysTick->CTRL) & (1 << 16)));
  }
  /* 关闭 SysTick 定时器 */
  SysTick->CTRL &= ~SysTick_CTRL_ENABLE_Msk;
}

/**
  * @brief  查询方式的 ms 延时
  * @param  ms：延时毫秒数
  * @retval 无
  */
void SysTick_Delay_Ms(__IO uint32_t ms)
{
  uint32_t i;
  SysTick_Config(SystemCoreClock / 1000);

  for (i = 0; i < ms; i++)
  {
    /* 当计数器的值减小到 0 的时候，CTRL 寄存器的位 16 会置 1 */
    while (!((SysTick->CTRL) & (1 << 16)));
  }
  /* 关闭 SysTick 定时器 */
  SysTick->CTRL &= ~SysTick_CTRL_ENABLE_Msk;
}
