/**
  ******************************************************************************
  * @file    main.c
  * @author  HK32F030M_SDK
  * @brief   例程 24：RAM 调试——流水灯
  * @note    移植自官方例程 "24 RAM调试——流水灯"
  *          本程序为标准 FLASH 布局（与官方例程一致，IROM=0x08000000），
  *          实现三色 LED 流水灯。RAM 调试方法：
  *          使用 J-Link/ST-Link 等调试器时，可选择将程序加载到 RAM 运行
  *          （调试器加载 .hex 到 0x20000000 起始的 SRAM 并执行），
  *          避免反复擦写 FLASH，加快调试速度。
  ******************************************************************************
  */

#include "main.h"
#include "bsp_led.h"

#define SOFT_DELAY  Delay(0x0FFFFF);

void Delay(__IO uint32_t nCount);

/**
  * @brief  主函数
  * @param  无
  * @retval 无
  */
int main(void)
{
  /* LED 端口初始化 */
  LED_GPIO_Config();

  while (1)
  {
    /* 定义控制 IO 的宏 */
    LED1_ON;               /* 亮 */
    SOFT_DELAY;
    LED1_OFF;              /* 灭 */

    LED2_ON;               /* 亮 */
    SOFT_DELAY;
    LED2_OFF;              /* 灭 */

    LED3_ON;               /* 亮 */
    SOFT_DELAY;
    LED3_OFF;              /* 灭 */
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
