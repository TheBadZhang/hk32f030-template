/**
  ******************************************************************************
  * @file    main.c
  * @author  HK32F030M_SDK
  * @brief   例程 01：LED 流水灯（基于 SysTick 延时）
  * @note    移植自官方例程 "02 GPIO输出-使用固件库点亮LED灯"
  ******************************************************************************
  */

#include "main.h"
#include "bsp_led.h"
#include "bsp_delay.h"

/**
  * @brief  主函数
  * @param  无
  * @retval 无
  */
int main(void)
{
  /* LED 端口初始化 */
  LED_GPIO_Config();
  /* SysTick 延时初始化 */
  delay_init();

  while (1)
  {
    /* 红灯亮，其余灭 */
    LED1_ON;
    LED2_OFF;
    LED3_OFF;
    delay_ms(200);

    /* 绿灯亮，其余灭 */
    LED1_OFF;
    LED2_ON;
    LED3_OFF;
    delay_ms(200);

    /* 蓝灯亮，其余灭 */
    LED1_OFF;
    LED2_OFF;
    LED3_ON;
    delay_ms(200);

    /* 使用固件库函数控制 */
    LED1(LED_ON);
    delay_ms(200);
    LED1(LED_OFF);

    /* 使用寄存器直接控制 */
    digitalLo(LED2_GPIO_PORT, LED2_GPIO_PIN);
    delay_ms(200);
    digitalHi(LED2_GPIO_PORT, LED2_GPIO_PIN);
    delay_ms(200);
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
