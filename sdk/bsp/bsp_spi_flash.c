/**
  ******************************************************************************
  * @file    bsp_spi_flash.c
  * @author  HK32F030M_SDK
  * @brief   SPI Flash 读写驱动（独立于 PWM，暂未接入 Σ-Δ 数据流）
  * @note    基于例程 12 的驱动移植，引脚改为用户接线：
  *          SCK=PA2、CS=PA3、MISO=PC7、MOSI=PD4（AF2）
  ******************************************************************************
  */

#include "bsp_spi_flash.h"

static uint32_t SPITimeout = SPIT_LONG_TIMEOUT;

/**
  * @brief  SPI Flash 初始化（GPIO + SPI1 主模式）
  */
void SPI_FLASH_Init(void)
{
  SPI_InitTypeDef SPI_InitStructure;
  GPIO_InitTypeDef GPIO_InitStructure;

  /* 使能 SPI1 时钟 */
  RCC_APB2PeriphClockCmd(FLASH_SPI_CLK, ENABLE);

  /* 使能 GPIO 时钟（PA2/PA3、PC7、PD4） */
  RCC_AHBPeriphClockCmd(FLASH_SPI_CS_CLK | FLASH_SPI_SCK_CLK |
                        FLASH_SPI_MISO_CLK | FLASH_SPI_MOSI_CLK, ENABLE);

  /* 配置 SPI 复用功能引脚 */
  GPIO_PinAFConfig(FLASH_SPI_SCK_PORT,  FLASH_SPI_SCK_PinSource,  FLASH_SPI_SCK_AF);
  GPIO_PinAFConfig(FLASH_SPI_MISO_PORT, FLASH_SPI_MISO_PinSource, FLASH_SPI_MISO_AF);
  GPIO_PinAFConfig(FLASH_SPI_MOSI_PORT, FLASH_SPI_MOSI_PinSource, FLASH_SPI_MOSI_AF);

  /* CS：普通推挽输出 */
  GPIO_InitStructure.GPIO_Pin   = FLASH_SPI_CS_PIN;
  GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_OUT;
  GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
  GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_NOPULL;
  GPIO_InitStructure.GPIO_Schmit = GPIO_Schmit_Disable;
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_10MHz;
  GPIO_Init(FLASH_SPI_CS_PORT, &GPIO_InitStructure);

  /* SCK / MISO / MOSI：复用功能 */
  GPIO_InitStructure.GPIO_Pin  = FLASH_SPI_SCK_PIN;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
  GPIO_Init(FLASH_SPI_SCK_PORT, &GPIO_InitStructure);

  GPIO_InitStructure.GPIO_Pin  = FLASH_SPI_MISO_PIN;
  GPIO_Init(FLASH_SPI_MISO_PORT, &GPIO_InitStructure);

  GPIO_InitStructure.GPIO_Pin  = FLASH_SPI_MOSI_PIN;
  GPIO_Init(FLASH_SPI_MOSI_PORT, &GPIO_InitStructure);

  /* 片选默认高电平（禁止选中） */
  SPI_FLASH_CS_HIGH();

  /* SPI1 主模式配置：8bit、CPOL=1/CPHA=2Edge、软 NSS、PCLK/4 = 8MHz */
  SPI_InitStructure.SPI_Direction = SPI_Direction_2Lines_FullDuplex;
  SPI_InitStructure.SPI_Mode = SPI_Mode_Master;
  SPI_InitStructure.SPI_DataSize = SPI_DataSize_8b;
  SPI_InitStructure.SPI_CPOL = SPI_CPOL_High;
  SPI_InitStructure.SPI_CPHA = SPI_CPHA_2Edge;
  SPI_InitStructure.SPI_NSS = SPI_NSS_Soft;
  SPI_InitStructure.SPI_BaudRatePrescaler = SPI_BaudRatePrescaler_4;
  SPI_InitStructure.SPI_FirstBit = SPI_FirstBit_MSB;
  SPI_InitStructure.SPI_CRCPolynomial = 7;
  SPI_Init(FLASH_SPIx, &SPI_InitStructure);

  /* FIFO 阈值 8bit */
  SPI_RxFIFOThresholdConfig(FLASH_SPIx, SPI_RxFIFOThreshold_QF);

  /* 使能 SPI1 */
  SPI_Cmd(FLASH_SPIx, ENABLE);
}

/**
  * @brief  底层收发一个字节（全双工）
  * @param  byte：要发送的数据
  * @retval 接收到的数据
  */
uint8_t SPI_FLASH_SendByte(uint8_t byte)
{
  SPITimeout = SPIT_FLAG_TIMEOUT;
  /* 等 TXE */
  while (SPI_I2S_GetFlagStatus(SPI1, SPI_I2S_FLAG_TXE) == RESET)
  {
    if ((SPITimeout--) == 0) return 0;
  }
  SPI_SendData8(SPI1, byte);

  SPITimeout = SPIT_FLAG_TIMEOUT;
  /* 等 RXNE */
  while (SPI_I2S_GetFlagStatus(SPI1, SPI_I2S_FLAG_RXNE) == RESET)
  {
    if ((SPITimeout--) == 0) return 0;
  }
  return SPI_ReceiveData8(SPI1);
}

/**
  * @brief  读 JEDEC ID
  * @retval 3 字节 ID（如 0x1C3113 = HK25Q40）
  */
uint32_t SPI_FLASH_ReadID(void)
{
  uint32_t Temp = 0;

  SPI_FLASH_CS_LOW();
  SPI_FLASH_SendByte(W25X_JedecDeviceID);
  Temp  = (uint32_t)SPI_FLASH_SendByte(Dummy_Byte) << 16;
  Temp |= (uint32_t)SPI_FLASH_SendByte(Dummy_Byte) << 8;
  Temp |= (uint32_t)SPI_FLASH_SendByte(Dummy_Byte);
  SPI_FLASH_CS_HIGH();

  return Temp;
}

/**
  * @brief  写使能
  */
static void SPI_FLASH_WriteEnable(void)
{
  SPI_FLASH_CS_LOW();
  SPI_FLASH_SendByte(W25X_WriteEnable);
  SPI_FLASH_CS_HIGH();
}

/**
  * @brief  等待内部写操作完成（轮询 WIP）
  */
static void SPI_FLASH_WaitForWriteEnd(void)
{
  uint8_t FLASH_Status = 0;

  SPI_FLASH_CS_LOW();
  SPI_FLASH_SendByte(W25X_ReadStatusReg);
  do
  {
    FLASH_Status = SPI_FLASH_SendByte(Dummy_Byte);
  } while ((FLASH_Status & WIP_Flag) == SET);
  SPI_FLASH_CS_HIGH();
}

/**
  * @brief  页写入（一页最多 256 字节，且不能跨页）
  */
void SPI_FLASH_PageWrite(uint8_t* pBuffer, uint32_t WriteAddr, uint16_t NumByteToWrite)
{
  SPI_FLASH_WriteEnable();
  SPI_FLASH_WaitForWriteEnd();

  SPI_FLASH_CS_LOW();
  SPI_FLASH_SendByte(W25X_PageProgram);
  SPI_FLASH_SendByte((WriteAddr & 0xFF0000) >> 16);
  SPI_FLASH_SendByte((WriteAddr & 0xFF00) >> 8);
  SPI_FLASH_SendByte(WriteAddr & 0xFF);

  while (NumByteToWrite--)
  {
    SPI_FLASH_SendByte(*pBuffer);
    pBuffer++;
  }
  SPI_FLASH_CS_HIGH();

  SPI_FLASH_WaitForWriteEnd();
}

/**
  * @brief  任意长度写（自动处理跨页）
  */
void SPI_FLASH_BufferWrite(uint8_t* pBuffer, uint32_t WriteAddr, uint16_t NumByteToWrite)
{
  uint8_t NumOfPage = 0, NumOfSingle = 0, Addr = 0, count = 0, temp = 0;

  Addr = WriteAddr % SPI_FLASH_PageSize;
  count = SPI_FLASH_PageSize - Addr;
  NumOfPage = NumByteToWrite / SPI_FLASH_PageSize;
  NumOfSingle = NumByteToWrite % SPI_FLASH_PageSize;

  if (Addr == 0)
  {
    if (NumOfPage == 0)
    {
      SPI_FLASH_PageWrite(pBuffer, WriteAddr, NumByteToWrite);
    }
    else
    {
      while (NumOfPage--)
      {
        SPI_FLASH_PageWrite(pBuffer, WriteAddr, SPI_FLASH_PageSize);
        WriteAddr += SPI_FLASH_PageSize;
        pBuffer += SPI_FLASH_PageSize;
      }
      SPI_FLASH_PageWrite(pBuffer, WriteAddr, NumOfSingle);
    }
  }
  else
  {
    if (NumOfPage == 0)
    {
      if (NumOfSingle > count)
      {
        temp = NumOfSingle - count;
        SPI_FLASH_PageWrite(pBuffer, WriteAddr, count);
        WriteAddr += count;
        pBuffer += count;
        SPI_FLASH_PageWrite(pBuffer, WriteAddr, temp);
      }
      else
      {
        SPI_FLASH_PageWrite(pBuffer, WriteAddr, NumByteToWrite);
      }
    }
    else
    {
      NumByteToWrite -= count;
      NumOfPage = NumByteToWrite / SPI_FLASH_PageSize;
      NumOfSingle = NumByteToWrite % SPI_FLASH_PageSize;

      SPI_FLASH_PageWrite(pBuffer, WriteAddr, count);
      WriteAddr += count;
      pBuffer += count;

      while (NumOfPage--)
      {
        SPI_FLASH_PageWrite(pBuffer, WriteAddr, SPI_FLASH_PageSize);
        WriteAddr += SPI_FLASH_PageSize;
        pBuffer += SPI_FLASH_PageSize;
      }
      if (NumOfSingle != 0)
      {
        SPI_FLASH_PageWrite(pBuffer, WriteAddr, NumOfSingle);
      }
    }
  }
}

/**
  * @brief  读任意长度数据
  */
void SPI_FLASH_BufferRead(uint8_t* pBuffer, uint32_t ReadAddr, uint16_t NumByteToRead)
{
  SPI_FLASH_CS_LOW();
  SPI_FLASH_SendByte(W25X_ReadData);
  SPI_FLASH_SendByte((ReadAddr & 0xFF0000) >> 16);
  SPI_FLASH_SendByte((ReadAddr & 0xFF00) >> 8);
  SPI_FLASH_SendByte(ReadAddr & 0xFF);

  while (NumByteToRead--)
  {
    *pBuffer = SPI_FLASH_SendByte(Dummy_Byte);
    pBuffer++;
  }
  SPI_FLASH_CS_HIGH();
}

/**
  * @brief  开启连续突发读会话（CS 拉低 + 0x03 命令 + 3 字节起始地址）
  * @note   之后调用 SPI_FLASH_BurstReadBytes 连续读数据，地址由芯片自动递增，
  *         无需重复发命令+地址；读完后必须调用 SPI_FLASH_BurstReadStop 结束会话。
  *         适合流式顺序读（如音频播放），可显著减少 SPI 命令开销。
  * @param  ReadAddr：起始地址（24-bit）
  * @retval 无
  */
void SPI_FLASH_BurstReadStart(uint32_t ReadAddr)
{
  SPI_FLASH_CS_LOW();
  SPI_FLASH_SendByte(W25X_ReadData);
  SPI_FLASH_SendByte((ReadAddr & 0xFF0000) >> 16);
  SPI_FLASH_SendByte((ReadAddr & 0xFF00) >> 8);
  SPI_FLASH_SendByte(ReadAddr & 0xFF);
}

/**
  * @brief  连续读 n 字节（CS 保持拉低，地址自动递增）
  * @note   必须在 SPI_FLASH_BurstReadStart 之后、SPI_FLASH_BurstReadStop 之前调用
  * @param  pBuffer：数据缓冲
  * @param  NumByteToRead：读取字节数
  * @retval 无
  */
void SPI_FLASH_BurstReadBytes(uint8_t* pBuffer, uint16_t NumByteToRead)
{
  while (NumByteToRead--)
  {
    *pBuffer = SPI_FLASH_SendByte(Dummy_Byte);
    pBuffer++;
  }
}

/**
  * @brief  结束连续突发读会话（CS 拉高）
  * @note   必须调用，否则 CS 长期拉低会干扰其他 SPI 操作（写/擦除）
  * @retval 无
  */
void SPI_FLASH_BurstReadStop(void)
{
  SPI_FLASH_CS_HIGH();
}

/**
  * @brief  擦除 4KB 扇区
  */
void SPI_FLASH_SectorErase(uint32_t SectorAddr)
{
  SPI_FLASH_WriteEnable();
  SPI_FLASH_WaitForWriteEnd();

  SPI_FLASH_CS_LOW();
  SPI_FLASH_SendByte(W25X_SectorErase);
  SPI_FLASH_SendByte((SectorAddr & 0xFF0000) >> 16);
  SPI_FLASH_SendByte((SectorAddr & 0xFF00) >> 8);
  SPI_FLASH_SendByte(SectorAddr & 0xFF);
  SPI_FLASH_CS_HIGH();

  SPI_FLASH_WaitForWriteEnd();
}

/**
  * @brief  整片擦除
  */
void SPI_FLASH_BulkErase(void)
{
  SPI_FLASH_WriteEnable();

  SPI_FLASH_CS_LOW();
  SPI_FLASH_SendByte(W25X_ChipErase);
  SPI_FLASH_CS_HIGH();

  SPI_FLASH_WaitForWriteEnd();
}

/*********************************************END OF FILE**********************/
