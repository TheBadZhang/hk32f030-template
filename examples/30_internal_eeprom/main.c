/**
  ******************************************************************************
  * @file    main.c
  * @author  HK32F030M_SDK
  * @brief   例程 30：内部 EEPROM 读写 + 64 位 UID 读取
  * @note    依据《HK32F030M 用户手册 V1.5》第 3.4 / 22 章
  *          1. 内部 448B EEPROM（0x0C000000）擦除/编程/回读校验
  *          2. 打印 64 位唯一设备 ID
  *          ⚠️ EEPROM 擦除后为随机值；编程前必须先擦除；编程 30us、擦除 4ms/字节
  ******************************************************************************
  */

#include "main.h"
#include "bsp_usart.h"
#include "bsp_led.h"
#include "bsp_internal_eeprom.h"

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
  printf("例程 30：内部 EEPROM 读写 + UID 读取实验\r\n");

  printf("\r\n===== 1. 内部 EEPROM（448 字节 @ 0x0C000000）读写测试 =====\r\n");
  if (InternalEEPROM_Test() == PASSED)
  {
    LED2_ON;
    printf(">>> 内部 EEPROM 读写测试成功\r\n");
  }
  else
  {
    printf(">>> 内部 EEPROM 读写测试失败\r\n");
    LED3_ON;
  }

  printf("\r\n===== 2. 64 位唯一设备 ID 读取 =====\r\n");
  if (InternalUID_Test() == PASSED)
  {
    LED2_ON;
    printf(">>> UID 读取成功\r\n");
  }
  else
  {
    printf(">>> UID 读取失败\r\n");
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
