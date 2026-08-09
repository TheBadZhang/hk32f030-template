/**
  ******************************************************************************
  * @file    main.c
  * @author  HK32F030M_SDK
  * @brief   例程 19：IWDG 独立看门狗
  * @note    移植自官方例程 "19 IWDG——独立看门狗"
  *          1s 超时溢出，按时按 KEY1 喂狗 LED3 常亮；不喂狗则系统复位 LED1 闪烁
  ******************************************************************************
  */

#include "main.h"
#include "bsp_led.h"
#include "bsp_key.h"
#include "bsp_iwdg.h"

static void Delay(__IO uint32_t nCount);

/**
  * @brief  主函数
  * @param  无
  * @retval 无
  */
int main(void)
{
  /* LED 端口初始化 */
  LED_GPIO_Config();

  Delay(0xFFFFF);

  /*-----------------------------------------------------------------------*/
  /* 检查是否为独立看门狗复位 */
  if (RCC_GetFlagStatus(RCC_FLAG_IWDGRST) != RESET)
  {
    /* 独立看门狗复位 */
    LED1_ON;

    /* 清除标志 */
    RCC_ClearFlag();

    /* 如果一直不喂狗，会一直复位，加上前面的延时，会看到 LED1 灯闪烁。
       在 1s 时间内喂狗的话，则会持续亮 LED2 */
  }
  else
  {
    /* 不是独立看门狗复位（可能为上电复位或者手动按键复位之类的） */
    LED2_ON;
  }
  /*-----------------------------------------------------------------------*/

  /* 按键端口初始化 */
  Key_GPIO_Config();

  /* IWDG 1s 超时溢出 */
  IWDG_Config(IWDG_Prescaler_128, 890);

  while (1)
  {
    /* 这里添加需要被监控的代码，如果有就去掉按键模拟喂狗，把按键扫描程序去掉 */
    if (Key_Scan(KEY1_GPIO_PORT, KEY1_GPIO_PIN) == KEY_ON)
    {
      /* 喂狗，如果不喂狗，系统则会复位，LED1 则会灭一次，如果在 1s 时间内准时喂狗的话，
         则 LED2 会常亮 */
      IWDG_Feed();
      /* 喂狗后，LED3 亮 */
      LED3_ON;
    }
  }
}

static void Delay(__IO uint32_t nCount)  /* 简单的延时函数 */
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
