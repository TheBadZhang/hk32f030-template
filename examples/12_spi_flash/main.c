/**
  ******************************************************************************
  * @file    main.c
  * @author  HK32F030M_SDK
  * @brief   例程 12：SPI 读写串行 FLASH
  * @note    移植自官方例程 "12 SPI——读写串行FLASH"
  *          读写 HK25Q40 串行 FLASH，写入并读出校验
  ******************************************************************************
  */

#include "main.h"
#include "bsp_led.h"
#include "bsp_usart.h"
#include "bsp_spi_flash.h"

typedef enum { FAILED = 0, PASSED = !FAILED } TestStatus;

/* 获取缓冲区的长度 */
#define countof(a)       (sizeof(a) / sizeof(*(a)))
#define BufferSize       (countof(Tx_Buffer) - 1)

#define FLASH_WriteAddress   0x00000
#define FLASH_ReadAddress    FLASH_WriteAddress
#define FLASH_SectorToErase  FLASH_WriteAddress

/* 发送缓冲区初始化 */
uint8_t Tx_Buffer[] = "感谢您使用HK32F030M开发板\r\n";
uint8_t Rx_Buffer[BufferSize];

__IO uint32_t DeviceID = 0;
__IO uint32_t FlashID = 0;
__IO TestStatus TransferStatus1 = FAILED;

/* 函数原型声明 */
void Delay(__IO uint32_t nCount);
TestStatus Buffercmp(uint8_t* pBuffer1, uint8_t* pBuffer2, uint16_t BufferLength);

/**
  * @brief  主函数
  * @param  无
  * @retval 无
  */
int main(void)
{
  LED_GPIO_Config();
  LED1_ON;

  /* 配置串口为：115200 8-N-1 */
  USART_Config();
  printf("\r\n 这是一个8Mbyte串行flash(HK25Q40)实验 \r\n");

  /* 8M 串行 flash W25Q64 初始化 */
  SPI_FLASH_Init();

  /* 获取 Flash Device ID */
  DeviceID = SPI_FLASH_ReadDeviceID();
  Delay(200);

  /* 获取 SPI Flash ID */
  FlashID = SPI_FLASH_ReadID();
  printf("\r\n FlashID is 0x%lX, Manufacturer Device ID is 0x%lX\r\n",
         (unsigned long)FlashID, (unsigned long)DeviceID);

  /* 检验 SPI Flash ID */
  if (FlashID == sFLASH_ID)
  {
    printf("\r\n 检测到串行flash HK25Q40 !\r\n");

    /* 擦除将要写入的 SPI FLASH 扇区，FLASH 写入前要先擦除 */
    /* 这里擦除 4K，即一个扇区，擦除的最小单位是扇区 */
    SPI_FLASH_SectorErase(FLASH_SectorToErase);

    /* 将发送缓冲区的数据写到 flash 中 */
    /* 这里写一页，一页的大小为 256 个字节 */
    SPI_FLASH_BufferWrite(Tx_Buffer, FLASH_WriteAddress, BufferSize);
    printf("\r\n 写入的数据为：%s \r\n", Tx_Buffer);

    /* 将刚刚写入的数据读出来放到接收缓冲区中 */
    SPI_FLASH_BufferRead(Rx_Buffer, FLASH_ReadAddress, BufferSize);
    printf("\r\n 读出的数据为：%s \r\n", Rx_Buffer);

    /* 检查写入的数据与读出的数据是否相等 */
    TransferStatus1 = Buffercmp(Tx_Buffer, Rx_Buffer, BufferSize);

    if (PASSED == TransferStatus1)
    {
      LED2_ON;
      printf("\r\n 512K字节串行flash(HK25Q40)测试成功!\n\r");
    }
    else
    {
      LED3_ON;
      printf("\r\n 512K字节串行flash(HK25Q40)测试失败!\n\r");
    }
  }
  else /* if (FlashID == sFLASH_ID) */
  {
    LED3_ON;
    printf("\r\n 获取不到 HK25Q40 ID!\n\r");
  }

  while (1);
}

/**
  * @brief  比较两个缓冲区中的数据是否相等
  * @param  pBuffer1：src 缓冲区指针
  * @param  pBuffer2：dst 缓冲区指针
  * @param  BufferLength：缓冲区长度
  * @retval PASSED：pBuffer1 等于 pBuffer2；FAILED：pBuffer1 不同于 pBuffer2
  */
TestStatus Buffercmp(uint8_t* pBuffer1, uint8_t* pBuffer2, uint16_t BufferLength)
{
  while (BufferLength--)
  {
    if (*pBuffer1 != *pBuffer2)
    {
      return FAILED;
    }

    pBuffer1++;
    pBuffer2++;
  }
  return PASSED;
}

void Delay(__IO uint32_t nCount)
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
