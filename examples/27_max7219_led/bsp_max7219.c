/**
  ******************************************************************************
  * @file    bsp_max7219.c
  * @author  HK32F030M_SDK
  * @brief   MAX7219 8x8 LED 点阵驱动源码（基于 SPI1）
  * @note    移植自 hk32f030m-template-main 的 Examples/SPI/MAX7219_8x8LED
  *          SPI1：SCK=PD3、MOSI=PD4、MISO=PB4、CS=PD7（复用功能 AF2）
  ******************************************************************************
  */

#include "bsp_max7219.h"

#define SPIT_FLAG_TIMEOUT  ((uint32_t)0x1000)
#define SPIT_LONG_TIMEOUT  ((uint32_t)(10 * SPIT_FLAG_TIMEOUT))

static __IO uint32_t SPITimeout = SPIT_LONG_TIMEOUT;

static uint16_t Timeout_Callback(uint8_t errorCode)
{
  printf("SPI timeout errorCode = %d", errorCode);
  return 0;
}

/**
  * @brief  SPI GPIO 配置
  * @param  无
  * @retval 无
  */
void SPIx_GPIO_Config(void)
{
  GPIO_InitTypeDef GPIO_InitStructure;

  RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOB | RCC_AHBPeriph_GPIOD, ENABLE);
  /* PD3 SCK, PD4 MOSI, PB4 MISO */
  GPIO_PinAFConfig(GPIOD, GPIO_PinSource3, GPIO_AF_2);
  GPIO_PinAFConfig(GPIOD, GPIO_PinSource4, GPIO_AF_2);
  GPIO_PinAFConfig(GPIOB, GPIO_PinSource4, GPIO_AF_2);

  /* PD7 CS（片选） */
  GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_7;
  GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_OUT;
  GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
  GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_NOPULL;
  GPIO_InitStructure.GPIO_Schmit = GPIO_Schmit_Disable;
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_10MHz;
  GPIO_Init(GPIOD, &GPIO_InitStructure);
  /* PD3 SCK */
  GPIO_InitStructure.GPIO_Pin  = GPIO_Pin_3;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
  GPIO_Init(GPIOD, &GPIO_InitStructure);
  /* PD4 MOSI */
  GPIO_InitStructure.GPIO_Pin  = GPIO_Pin_4;
  GPIO_Init(GPIOD, &GPIO_InitStructure);
  /* PB4 MISO */
  GPIO_InitStructure.GPIO_Pin  = GPIO_Pin_4;
  GPIO_Init(GPIOB, &GPIO_InitStructure);
}

/**
  * @brief  SPI1 主模式配置
  * @param  无
  * @retval 无
  */
void SPIx_Config(void)
{
  SPI_InitTypeDef SPI_InitStructure;

  RCC_APB2PeriphClockCmd(RCC_APB2Periph_SPI1, ENABLE);
  /* 停止 SPI（片选拉高） */
  GPIO_SetBits(GPIOD, GPIO_Pin_7);

  SPI_InitStructure.SPI_Direction = SPI_Direction_2Lines_FullDuplex;
  SPI_InitStructure.SPI_Mode = SPI_Mode_Master;
  SPI_InitStructure.SPI_DataSize = SPI_DataSize_8b;
  SPI_InitStructure.SPI_CPOL = SPI_CPOL_High;
  SPI_InitStructure.SPI_CPHA = SPI_CPHA_2Edge;
  SPI_InitStructure.SPI_NSS = SPI_NSS_Soft;
  SPI_InitStructure.SPI_BaudRatePrescaler = SPI_BaudRatePrescaler_4;
  SPI_InitStructure.SPI_FirstBit = SPI_FirstBit_MSB;
  SPI_InitStructure.SPI_CRCPolynomial = 7;
  SPI_Init(SPI1, &SPI_InitStructure);
  /* 初始化 FIFO 阈值 */
  SPI_RxFIFOThresholdConfig(SPI1, SPI_RxFIFOThreshold_QF);
  SPI_Cmd(SPI1, ENABLE);
}

/**
  * @brief  SPI 收发一个字节
  * @param  byte：待发送数据
  * @retval 接收到的数据
  */
static uint8_t SPI_TxRxByte(uint8_t byte)
{
  SPITimeout = SPIT_FLAG_TIMEOUT;
  /* 等待发送缓冲区为空 */
  while ((SPI1->SR & SPI_I2S_FLAG_TXE) == (uint16_t)RESET)
  {
    if ((SPITimeout--) == 0) return Timeout_Callback(0);
  }
  *(__IO uint8_t*)(&(SPI1->DR)) = byte;

  SPITimeout = SPIT_FLAG_TIMEOUT;
  while ((SPI1->SR & SPI_I2S_FLAG_TXE) == (uint16_t)RESET)
  {
    if ((SPITimeout--) == 0) return Timeout_Callback(0);
  }
  /* 从接收缓冲区读取 */
  return *(__IO uint8_t*)(&(SPI1->DR));
}

/**
  * @brief  向 MAX7219 写入一个寄存器
  * @param  addr：寄存器地址
  * @param  dat：寄存器数据
  * @retval 无
  */
void MAX7219_Write(uint8_t addr, uint8_t dat)
{
  GPIO_ResetBits(GPIOD, GPIO_Pin_7);
  SPI_TxRxByte(addr);
  SPI_TxRxByte(dat);
  GPIO_SetBits(GPIOD, GPIO_Pin_7);
}

/**
  * @brief  MAX7219 初始化
  * @param  无
  * @retval 无
  */
void MAX7219_Init(void)
{
  MAX7219_Write(MAX7219_SHUT_DOWN, 0x01);    /* 0x00:shutdown, 0x01:normal */
  MAX7219_Write(MAX7219_DECODE_MODE, 0x00);  /* 旁路 B 码解码器，无译码 */
  MAX7219_Write(MAX7219_SCAN_LIMIT, 0x07);   /* 扫描 8 位数码管 */
  MAX7219_Write(MAX7219_INTENSITY, 0x01);    /* 0x00:min, 0xFF:max */
  MAX7219_Write(MAX7219_DISPLAY_TEST, 0x00); /* 0x00:normal, 0x01:test */
}
