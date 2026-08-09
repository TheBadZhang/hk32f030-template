/**
  ******************************************************************************
  * @file    main.c
  * @author  HK32F030M_SDK
  * @brief   例程 10：硬件 I2C 读写 EEPROM(AT24C02)
  * @note    移植自官方例程 "10 硬件I2C读写EEPROM-AT24C02"
  *          写入 0~255 数据到 AT24C02，再读出校验，LED1 亮表示成功，LED2 亮表示失败
  ******************************************************************************
  */

#include "main.h"
#include "bsp_usart.h"
#include "bsp_led.h"
#include "bsp_i2c_ee.h"

#define EEP_Firstpage  0x00

uint8_t I2c_Buf_Write[256];
uint8_t I2c_Buf_Read[256];

uint8_t I2C_Test(void);

/**
  * @brief  主函数
  * @param  无
  * @retval 无
  */
int main(void)
{
  /* 初始化 LED */
  LED_GPIO_Config();

  /* 初始化 USART 配置模式为 115200 8-N-1 */
  USART_Config();

  printf("\r\n 这是一个I2C外设(AT24C02)读写测试例程 \r\n");

  /* I2C 外设(AT24C02)初始化 */
  sEE_Init();

  /* EEPROM 读写测试 */
  if (I2C_Test() == 1)
  {
    LED1_ON;
  }
  else
  {
    LED2_ON;
  }

  while (1)
  {
  }
}

/**
  * @brief  I2C(AT24C02)读写测试
  * @param  无
  * @retval 正常返回 1，异常返回 0
  */
uint8_t I2C_Test(void)
{
  uint32_t i;
  uint16_t NumToRead = 0;

  printf("写入的数据\n\r");

  for (i = 0; i <= 255; i++) /* 填充缓冲 */
  {
    I2c_Buf_Write[i] = i;

    printf("0x%02X ", I2c_Buf_Write[i]);
    if (i % 16 == 15)
      printf("\n\r");
  }

  /* 将 I2c_Buf_Write 中顺序递增的数据写入 EEPROM 中 */
  sEE_WriteBuffer(I2c_Buf_Write, EEP_Firstpage, 256);

  /* 读写之间要加入适当的延时，否则会失败 */
  i = 0xFFFF;
  while (i--);

  EEPROM_INFO("\n\r写成功\n\r");

  EEPROM_INFO("\n\r读出的数据\n\r");
  /* 将 EEPROM 读出数据顺序保持到 I2c_Buf_Read 中 */
  NumToRead = 256;
  sEE_ReadBuffer(I2c_Buf_Read, EEP_Firstpage, &NumToRead);

  /* 将 I2c_Buf_Read 中的数据通过串口打印 */
  for (i = 0; i < 256; i++)
  {
    if (I2c_Buf_Read[i] != I2c_Buf_Write[i])
    {
      EEPROM_ERROR("0x%02X ", I2c_Buf_Read[i]);
      EEPROM_ERROR("错误:I2C EEPROM写入与读出的数据不一致\n\r");
      return 0;
    }
    printf("0x%02X ", I2c_Buf_Read[i]);
    if (i % 16 == 15)
      printf("\n\r");
  }
  EEPROM_INFO("I2C(AT24C02)读写测试成功\n\r");

  return 1;
}

#ifdef  USE_FULL_ASSERT
void assert_failed(char* file, uint32_t line)
{
  while (1)
  {
  }
}
#endif /* USE_FULL_ASSERT */
