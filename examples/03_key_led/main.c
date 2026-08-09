/**
  ******************************************************************************
  * @file    main.c
  * @author  HK32F030M_SDK
  * @brief   例程 03：按键控制 LED（GPIO 输入）
  * @note    移植自官方例程 "03 GPIO输入——按键检测"
  *          KEY1(PC4) 按下切换 LED1 状态
  *          KEY2(PA1) 按下切换 LED2 状态
  ******************************************************************************
  */

#include "main.h"
#include "bsp_led.h"
#include "bsp_key.h"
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
  /* 按键 GPIO 初始化 */
  Key_GPIO_Config();
  delay_init();

  while (1)
  {
    /* 检测 KEY1（PC4）：按下则翻转 LED1 */
    if (Key_Scan(KEY1_GPIO_PORT, KEY1_GPIO_PIN) == KEY_ON)
    {
      LED1_TOGGLE;
    }

    /* 检测 KEY2（PA1）：按下则翻转 LED2 */
    if (Key_Scan(KEY2_GPIO_PORT, KEY2_GPIO_PIN) == KEY_ON)
    {
      LED2_TOGGLE;
    }

    delay_ms(10);   /* 简单防抖间隔（Key_Scan 内部已等待释放） */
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
