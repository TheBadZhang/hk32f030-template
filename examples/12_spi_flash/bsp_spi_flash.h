/**
  ******************************************************************************
  * @file    bsp_spi_flash.h
  * @author  HK32F030M_SDK
  * @brief   SPI 读写串行 FLASH 头文件
  * @note    根据官方例程 "12 SPI——读写串行FLASH" 移植
  *          SPI1：CS=PD7、SCK=PD3、MISO=PB4、MOSI=PD4，复用功能 AF2
  ******************************************************************************
  */
#ifndef __SPI_FLASH_H
#define __SPI_FLASH_H

#include "hk32f030m.h"
#include <stdio.h>

/* #define sFLASH_ID  0xEF3015  // W25X16 */
/* #define sFLASH_ID  0xEF4015  // W25Q16 */
/* #define sFLASH_ID  0XEF4018  // W25Q128 */
/* #define sFLASH_ID  0XEF4017  // W25Q64 */
#define  sFLASH_ID  0x1C3113    /* HK25Q40 */

#define SPI_FLASH_PageSize        256
#define SPI_FLASH_PerWritePageSize 256

/* 命令定义-开头 */
#define W25X_WriteEnable          0x06
#define W25X_WriteDisable         0x04
#define W25X_ReadStatusReg        0x05
#define W25X_WriteStatusReg       0x01
#define W25X_ReadData             0x03
#define W25X_FastReadData         0x0B
#define W25X_FastReadDual         0x3B
#define W25X_PageProgram          0x02
#define W25X_BlockErase           0xD8
#define W25X_SectorErase          0x20
#define W25X_ChipErase            0xC7
#define W25X_PowerDown            0xB9
#define W25X_ReleasePowerDown     0xAB
#define W25X_DeviceID             0xAB
#define W25X_ManufactDeviceID     0x90
#define W25X_JedecDeviceID        0x9F

/* WIP(busy)标志，FLASH 内部正在写入 */
#define WIP_Flag   0x01
#define Dummy_Byte 0xFF
/* 命令定义-结尾 */

/* SPI 接口定义-开头 */
#define FLASH_SPIx                    SPI1
#define FLASH_SPI_APBxClock_FUN       RCC_APB2PeriphClockCmd
#define FLASH_SPI_CLK                 RCC_APB2Periph_SPI1

/* CS(NSS) 引脚，片选选普通 GPIO 即可 */
#define FLASH_SPI_CS_APBxClock_FUN    RCC_AHBPeriphClockCmd
#define FLASH_SPI_CS_CLK              RCC_AHBPeriph_GPIOD
#define FLASH_SPI_CS_PORT             GPIOD
#define FLASH_SPI_CS_PIN              GPIO_Pin_7
#define FLASH_SPI_CS_GPIO_PinSource   GPIO_PinSource7
#define FLASH_SPI_CS_AF               GPIO_AF_2

/* SCK 引脚 */
#define FLASH_SPI_SCK_APBxClock_FUN   RCC_AHBPeriphClockCmd
#define FLASH_SPI_SCK_CLK             RCC_AHBPeriph_GPIOD
#define FLASH_SPI_SCK_PORT            GPIOD
#define FLASH_SPI_SCK_PIN             GPIO_Pin_3
#define FLASH_SPI_SCK_GPIO_PinSource  GPIO_PinSource3
#define FLASH_SPI_SCK_AF              GPIO_AF_2

/* MISO 引脚 */
#define FLASH_SPI_MISO_APBxClock_FUN  RCC_AHBPeriphClockCmd
#define FLASH_SPI_MISO_CLK            RCC_AHBPeriph_GPIOB
#define FLASH_SPI_MISO_PORT           GPIOB
#define FLASH_SPI_MISO_PIN            GPIO_Pin_4
#define FLASH_SPI_MISO_GPIO_PinSource GPIO_PinSource4
#define FLASH_SPI_MISO_AF             GPIO_AF_2

/* MOSI 引脚 */
#define FLASH_SPI_MOSI_APBxClock_FUN  RCC_AHBPeriphClockCmd
#define FLASH_SPI_MOSI_CLK            RCC_AHBPeriph_GPIOD
#define FLASH_SPI_MOSI_PORT           GPIOD
#define FLASH_SPI_MOSI_PIN            GPIO_Pin_4
#define FLASH_SPI_MOSI_GPIO_PinSource GPIO_PinSource4
#define FLASH_SPI_MOSI_AF             GPIO_AF_2

#define SPI_FLASH_CS_LOW()   GPIO_ResetBits(FLASH_SPI_CS_PORT, FLASH_SPI_CS_PIN)
#define SPI_FLASH_CS_HIGH()  GPIO_SetBits(FLASH_SPI_CS_PORT, FLASH_SPI_CS_PIN)
/* SPI 接口定义-结尾 */

/* 等待超时时间 */
#define SPIT_FLAG_TIMEOUT  ((uint32_t)0x1000)
#define SPIT_LONG_TIMEOUT  ((uint32_t)(10 * SPIT_FLAG_TIMEOUT))

/* 信息输出 */
#define FLASH_DEBUG_ON  1

#define FLASH_INFO(fmt, arg...)   printf("<<-FLASH-INFO->> " fmt "\n", ##arg)
#define FLASH_ERROR(fmt, arg...)  printf("<<-FLASH-ERROR->> " fmt "\n", ##arg)
#define FLASH_DEBUG(fmt, arg...)  do { \
                                    if (FLASH_DEBUG_ON) \
                                    printf("<<-FLASH-DEBUG->> [%d]" fmt "\n", __LINE__, ##arg); \
                                  } while (0)

/* 函数声明 */
void     SPI_FLASH_Init(void);
void     SPI_FLASH_SectorErase(uint32_t SectorAddr);
void     SPI_FLASH_BulkErase(void);
void     SPI_FLASH_PageWrite(uint8_t* pBuffer, uint32_t WriteAddr, uint16_t NumByteToWrite);
void     SPI_FLASH_BufferWrite(uint8_t* pBuffer, uint32_t WriteAddr, uint16_t NumByteToWrite);
void     SPI_FLASH_BufferRead(uint8_t* pBuffer, uint32_t ReadAddr, uint16_t NumByteToRead);
uint32_t SPI_FLASH_ReadID(void);
uint32_t SPI_FLASH_ReadDeviceID(void);
void     SPI_FLASH_StartReadSequence(uint32_t ReadAddr);
void     SPI_Flash_PowerDown(void);
void     SPI_Flash_WAKEUP(void);

uint8_t  SPI_FLASH_ReadByte(void);
uint8_t  SPI_FLASH_SendByte(uint8_t byte);
uint16_t SPI_FLASH_SendHalfWord(uint16_t HalfWord);
void     SPI_FLASH_WriteEnable(void);
void     SPI_FLASH_WaitForWriteEnd(void);

#endif /* __SPI_FLASH_H */
