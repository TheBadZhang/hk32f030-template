/**
  ******************************************************************************
  * @file    main.c
  * @author  HK32F030M_SDK
  * @brief   例程 17：TIM1 PWM 互补输出带死区时间
  * @note    移植自官方例程 "17 TIM——高级定时器-PWM互补输出带死区时间"
  ******************************************************************************
  */

#include "main.h"
#include "bsp_led.h"
#include "bsp_tim1_pwm.h"

volatile uint32_t time = 0;  /* ms 计时变量 */

#define SOFT_DELAY  Delay(0x0FFFFF);

void Delay(__IO uint32_t nCount);

/**
  * @brief  主函数
  * @param  无
  * @retval 无
  */
int main(void)
{
  SOFT_DELAY  /* 由于 BKIN 复用在 PB5 引脚，而 PB 上电默认功能为 SWD 的 SWCLK 功能，
                 为了防止下次烧录无法烧录，特此在这里加入一段延时 */

  /* 高级定时器初始化 */
  ADVANCE_TIM_Init();

  while (1)
  {
    if (time == 1000)  /* 1000 * 1ms = 1s 时间到 */
    {
      time = 0;
      /* LED1 取反 */
      LED1_TOGGLE;
    }
  }
}

void Delay(__IO uint32_t nCount)  /* 简单的延时函数 */
{
  for (; nCount != 0; nCount--);
}

#ifdef  USE_FULL_ASSERT
void assert_failed(char* file, uint32_t line)
{
  while (1)
  {
  }
}
#endif /* USE_FULL_ASSERT */
