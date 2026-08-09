/**
  ******************************************************************************
  * @file    main.c
  * @author  HK32F030M_SDK
  * @brief   例程 26：设置 FLASH 的读写保护与解除
  * @note    移植自官方例程 "26 设置FLASH的读写保护与解除"
  *          KEY1 切换写保护（自动复位生效），KEY2 切换读保护（重新上电生效）
  ******************************************************************************
  */

#include "main.h"
#include "bsp_usart.h"
#include "bsp_key.h"
#include "bsp_led.h"
#include "bsp_readWriteProtect.h"

/* 【！！】注意事项：
   1. 当芯片处于读写保护状态时，均无法下载新的程序，需要先解除保护状态后再下载。
   2. 若自己修改程序导致使芯片处于读写保护状态而无法下载，且 FLASH 程序自身又
      不包含自解除状态的程序，可以擦除芯片（添加选项字擦除算法）后重新下载。 */

/**
  * @brief  主函数
  * @param  无
  * @retval 无
  */
int main(void)
{
  /* 初始化 USART，配置模式为 115200 8-N-1 */
  USART_Config();
  LED_GPIO_Config();
  Key_GPIO_Config();

  LED3_ON;

  printf("\r\n欢迎使用航顺HK32F030M开发板。\r\n");
  printf("这是读写保护测试实验\r\n");

  /* 获取写保护寄存器的值进行判断，寄存器位为 0 表示有保护，为 1 表示无保护 */
  /* 若不等于 0xFFFFFFFF，则说明有部分页被写保护了 */
  if (FLASH_OB_GetWRP() != 0xFFFFFFFF)
  {
    printf("\r\n目前芯片处于[写保护]状态，按Key1键解除保护\r\n");
    printf("写保护寄存器的值：WRPR=0x%lx\r\n", (unsigned long)FLASH_OB_GetWRP());
  }
  else /* 无写保护 */
  {
    printf("\r\n目前芯片[无写保护]，按 Key1 键可设置成 写 保护\r\n");
    printf("写保护寄存器的值：WRPR=0x%lx\r\n", (unsigned long)FLASH_OB_GetWRP());
  }

  /* 若等于 SET，说明处于读保护状态 */
  if (FLASH_OB_GetRDP() == SET)
  {
    printf("\r\n目前芯片处于[读保护]状态，按Key2键解除保护\r\n");
    printf("读保护寄存器的值：RDP=0x%lx\r\n", (unsigned long)FLASH->OBR);
  }
  else
  {
    printf("\r\n目前芯片[无读保护]，按 Key2 键可设置成 读 保护\r\n");
    printf("读保护寄存器的值：RDP=0x%lx\r\n", (unsigned long)FLASH->OBR);
  }

  while (1)
  {
    if (Key_Scan(KEY1_GPIO_PORT, KEY1_GPIO_PIN) == KEY_ON)
    {
      LED1_TOGGLE;
      WriteProtect_Toggle();
    }

    if (Key_Scan(KEY2_GPIO_PORT, KEY2_GPIO_PIN) == KEY_ON)
    {
      LED2_TOGGLE;
      ReadProtect_Toggle();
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
