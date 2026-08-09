/**
  ******************************************************************************
  * @file    main.c
  * @author  HK32F030M_SDK
  * @brief   例程 06：SysTick 系统定时器
  * @note    移植自官方例程 "06 SysTick——系统定时器"
  *          配置 SysTick 为 10us 中断一次，中断中递减 TimingDelay 实现延时
  ******************************************************************************
  */

#include "main.h"
#include "bsp_led.h"
#include "bsp_systick.h"

/**
  * @brief  主函数
  * @param  无
  * @retval 无
  */
int main(void)
{
  /* LED 端口初始化 */
  LED_GPIO_Config();

  /* 配置 SysTick 为 10us 中断一次 */
  SysTick_Init();

  for (;;)
  {
    LED1(ON);
    Delay_us(100000);            /* 100000 * 10us = 1000ms */
    LED1(OFF);

    LED2(ON);
    Delay_us(100000);            /* 100000 * 10us = 1000ms */
    LED2(OFF);

    LED3(ON);
    Delay_us(100000);            /* 100000 * 10us = 1000ms */
    LED3(OFF);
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
