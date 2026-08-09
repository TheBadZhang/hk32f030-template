/**
  ******************************************************************************
  * @file    main.c
  * @author  HK32F030M_SDK
  * @brief   例程 25：读写内部 FLASH
  * @note    移植自官方例程 "25 读写内部FLASH"
  *          按字节/半字写入测试区（0x08002000 起），读出校验
  ******************************************************************************
  */

#include "main.h"
#include "bsp_usart.h"
#include "bsp_led.h"
#include "bsp_internal_flash.h"

/**
  * @brief  主函数
  * @param  无
  * @retval 无
  */
int main(void)
{
  /* 初始化 USART 配置模式为 115200 8-N-1, 中断接收 */
  USART_Config();

  LED_GPIO_Config();

  LED1_ON;
  printf("\r\n欢迎使用航顺 HK32F030M 开发板 \r\n");
  printf("正在进行读写内部FLASH实验，请耐心等待 \r\n");

  printf("按字节写测试：\r\n");
  if (InternalFlash_Test1() == PASSED)
  {
    LED2_ON;
    printf("读写内部FLASH测试成功\r\n");
  }
  else
  {
    printf("读写内部FLASH测试失败\r\n");
    LED3_ON;
  }

  printf("按半字写测试：\r\n");
  if (InternalFlash_Test2() == PASSED)
  {
    LED2_ON;
    printf("读写内部FLASH测试成功\r\n");
  }
  else
  {
    printf("读写内部FLASH测试失败\r\n");
    LED3_ON;
  }

  /* Infinite loop */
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
