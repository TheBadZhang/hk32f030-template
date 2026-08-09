/**
  ******************************************************************************
  * @file    main.c
  * @author  HK32F030M_SDK
  * @brief   例程 16：TIM1 高级定时器定时
  * @note    移植自官方例程 "16 TIM——高级定时器-定时"
  *          TIM1 每 1ms 产生一次更新中断，time++ 累计 1000 次（1s）翻转 LED1
  ******************************************************************************
  */

#include "main.h"
#include "bsp_led.h"
#include "bsp_tim1.h"

volatile uint32_t time = 0;  /* ms 计时变量 */

/**
  * @brief  主函数
  * @param  无
  * @retval 无
  */
int main(void)
{
  /* LED 端口初始化 */
  LED_GPIO_Config();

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

#ifdef  USE_FULL_ASSERT
void assert_failed(char* file, uint32_t line)
{
  while (1)
  {
  }
}
#endif /* USE_FULL_ASSERT */
