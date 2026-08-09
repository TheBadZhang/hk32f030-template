/**
  ******************************************************************************
  * @file    main.c
  * @author  HK32F030M_SDK
  * @brief   例程 05：EXTI 外部中断（按键中断）
  * @note    移植自官方例程 "05 EXTI——外部中断"
  *          按下 KEY1(PC4)/KEY2(PA1) 触发下降沿中断，
  *          中断服务函数中反转 LED1/LED2
  ******************************************************************************
  */

#include "main.h"
#include "bsp_led.h"
#include "bsp_exti.h"

/**
  * @brief  主函数
  * @param  无
  * @retval 无
  */
int main(void)
{
  /* LED 端口初始化 */
  LED_GPIO_Config();

  /* 初始化 EXTI 中断，按下按键会触发中断，进入 EXTI4/EXTI1 中断服务函数 */
  EXTI_Key_Config();

  /* 等待中断，由于使用中断方式，CPU 不用轮询按键 */
  while (1)
  {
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
