/**
  ******************************************************************************
  * @file    bsp_delay.c
  * @author  HK32F030M_SDK
  * @brief   基于 SysTick 的精确延时源码
  * @note    SYSTICK 的时钟固定为 HCLK 时钟的 1/8
  ******************************************************************************
  */

#include "bsp_delay.h"

static uint32_t fac_us = 0;   /* us 延时倍乘数 */
static uint32_t fac_ms = 0;   /* ms 延时倍乘数 */

static volatile uint32_t s_tick_ms = 0;   /* 系统毫秒计数（SysTick 中断累加） */

/**
  * @brief  延时函数初始化（兼容旧接口，等价于 hal_tick_init）
  * @note   需在系统时钟配置完成后调用（默认 32MHz）
  * @param  无
  * @retval 无
  */
void delay_init(void)
{
  hal_tick_init();
}

/**
  * @brief  配置 SysTick 为 1ms 周期中断（HAL 风格毫秒时基）
  * @note   delay_us/delay_ms 与 tick 共用 SysTick，互不冲突：
  *         - delay_ms 基于 hal_get_tick() 差值（HAL_Delay 风格）
  *         - delay_us 基于 SysTick->VAL 忙等待（us 级精度）
  *         本模块提供 weak 版 SysTick_Handler 自动调用 hal_tick_inc()
  * @param  无
  * @retval 无
  */
void hal_tick_init(void)
{
  SysTick_CLKSourceConfig(SysTick_CLKSource_HCLK_Div8);
  fac_us = SystemCoreClock / 8000000;
  fac_ms = (uint16_t)fac_us * 1000;

  /* SysTick 时钟 = HCLK/8 = 4MHz，LOAD=4000-1 即 1ms 周期自动重载 */
  SysTick->LOAD = fac_ms - 1;
  SysTick->VAL  = 0x00;
  /* 使能 SysTick 中断 + 计数器（自由运行自动重载） */
  SysTick->CTRL |= SysTick_CTRL_TICKINT_Msk | SysTick_CTRL_ENABLE_Msk;
}

/**
  * @brief  获取系统毫秒计数（对应 STM32 HAL 的 HAL_GetTick）
  * @param  无
  * @retval 毫秒数（32 位，约 49.7 天回绕）
  */
uint32_t hal_get_tick(void)
{
  return s_tick_ms;
}

/**
  * @brief  累加毫秒计数（对应 STM32 HAL 的 HAL_IncTick）
  * @param  无
  * @retval 无
  */
void hal_tick_inc(void)
{
  s_tick_ms++;
}

/**
  * @brief  SysTick 中断服务函数（weak，由本模块提供）
  * @note   应用若自定义 SysTick_Handler（强符号），本弱定义被覆盖，
  *         需在自定义处理中调用 hal_tick_inc() 保证 tick 计数
  *         配合 startup_hk32f030m.s（已删除汇编 weak 死循环版本）使用
  * @param  无
  * @retval 无
  */
__attribute__((weak))
void SysTick_Handler(void)
{
  hal_tick_inc();
}

/**
  * @brief  us 级延时
  * @param  nus：延时微秒数（注意 SysTick->LOAD 为 24 位寄存器）
  * @retval 无
  */
void delay_us(uint32_t nus)
{
  uint32_t ticks, reload, told, tnow, tcnt = 0;

  if (nus == 0)
  {
    return;
  }

  /* SysTick 时钟 = HCLK/8 = 4MHz，fac_us = 每 us 的计数（@32MHz 为 4） */
  ticks  = nus * fac_us;
  /* 一个重载周期的计数（LOAD+1 = 4000，即 1ms），用于回绕补偿 */
  reload = SysTick->LOAD + 1;

  told = SysTick->VAL;
  while (1)
  {
    tnow = SysTick->VAL;
    if (tnow != told)
    {
      if (tnow < told)
      {
        tcnt += told - tnow;             /* 未跨越重载点 */
      }
      else
      {
        tcnt += reload - tnow + told;    /* 跨越重载点（回绕） */
      }
      told = tnow;
      if (tcnt >= ticks)
      {
        break;
      }
    }
  }
}

/**
  * @brief  ms 级延时（HAL_Delay 风格：基于 hal_get_tick 差值，非阻塞）
  * @note   依赖 tick 计数（需先调用 delay_init/hal_tick_init）
  * @param  nms：延时毫秒数
  * @retval 无
  */
void delay_ms(uint32_t nms)
{
  uint32_t start = hal_get_tick();
  while ((hal_get_tick() - start) < nms)
  {
  }
}

/*********************************************END OF FILE**********************/
