/**
  ******************************************************************************
  * @file    main.c
  * @author  HK32F030M_SDK
  * @brief   例程 20：WWDG 窗口看门狗
  * @note    移植自官方例程 "20 WWDG——窗口看门狗"
  *          计数器在窗口值与 0x40 之间喂狗，提前唤醒中断点亮 LED2
  ******************************************************************************
  */

#include "main.h"
#include "bsp_led.h"
#include "bsp_key.h"
#include "bsp_wwdg.h"

static void Delay(__IO uint32_t nCount);

/**
  * @brief  主函数
  * @param  无
  * @retval 无
  */
int main(void)
{
  uint8_t wwdg_tr, wwdg_wr;

  /* LED 端口初始化 */
  LED_GPIO_Config();

  LED1_ON;
  Delay(0xFFFFF);

  /* 初始化 WWDG：配置计数器初始值，配置上窗口值，启动 WWDG，提前唤醒中断 */
  WWDG_Config(0x7F, 0x5F, WWDG_Prescaler_8);

  /* 窗口值我们在初始化的时候设置成 0x5F，这个值不会改变 */
  wwdg_wr = WWDG->CFR & 0x7F;

  while (1)
  {
    LED1_OFF;
    /*-------------------------------------------------------*/
    /* 这部分应该写需要被 WWDG 监控的程序，这段程序运行的时间
       决定了窗口值应该设置成多大。                          */
    /*-------------------------------------------------------*/

    /* 计时器值，初始化成最大 0x7F，当开启 WWDG 时候，这个值会不断减少
       当计数器的值大于窗口值时喂狗的话，会复位；当计数器减少到 0x40
       还没有喂狗的话就非常危险了，计数器再减少一次到了 0x3F 时就会复位
       所以要当计数器的值在窗口和 0x40 之间的时候喂狗，其中 0x40 是固定的 */
    wwdg_tr = WWDG->CR & 0x7F;

    if (wwdg_tr < wwdg_wr)
    {
      /* 喂狗，重新设置计数器的值为最大 0x7F */
      WWDG_Feed();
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
