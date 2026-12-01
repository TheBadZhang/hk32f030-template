/**
  ******************************************************************************
  * @file    bsp_spi_flash.h
  * @author  HK32F030M_SDK
  * @brief   SPI Flash 读写驱动（独立于 PWM，暂未接入 Σ-Δ 数据流）
  * @note    引脚（用户实际接线，与例程 12 的板载默认不同）：
  *          SPI1：SCK=PA2、CS=PA3、MISO=PC7、MOSI=PD4，复用功能 AF2
  *          适配 HK25Q40（W25Q 兼容），容量 4Mbit = 512KB，扇区 4KB
  ******************************************************************************
  */
#ifndef __BSP_SPI_FLASH_H
#define __BSP_SPI_FLASH_H

#include "hk32f030m.h"

/* ==================== FLASH 芯片参数 ==================== */
#define SPI_FLASH_PageSize        256
#define SPI_FLASH_PerWritePageSize 256

/* 命令定义 */
#define W25X_WriteEnable          0x06
#define W25X_WriteDisable         0x04
#define W25X_ReadStatusReg        0x05
#define W25X_WriteStatusReg       0x01
#define W25X_ReadData             0x03
#define W25X_FastReadData         0x0B
#define W25X_PageProgram          0x02
#define W25X_SectorErase          0x20
#define W25X_BlockErase           0xD8
#define W25X_ChipErase            0xC7
#define W25X_PowerDown            0xB9
#define W25X_ReleasePowerDown     0xAB
#define W25X_DeviceID             0xAB
#define W25X_ManufactDeviceID     0x90
#define W25X_JedecDeviceID        0x9F

/* WIP(busy) 标志 */
#define WIP_Flag                  0x01
#define Dummy_Byte                0xFF

/* ==================== SPI 外设 ==================== */
#define FLASH_SPIx                SPI1
#define FLASH_SPI_CLK             RCC_APB2Periph_SPI1

/* ==================== 引脚定义（用户接线） ==================== */
/* CS：PA3（普通 GPIO 输出） */
#define FLASH_SPI_CS_CLK          RCC_AHBPeriph_GPIOA
#define FLASH_SPI_CS_PORT         GPIOA
#define FLASH_SPI_CS_PIN          GPIO_Pin_3

/* SCK：PA2（AF2） */
#define FLASH_SPI_SCK_CLK         RCC_AHBPeriph_GPIOA
#define FLASH_SPI_SCK_PORT        GPIOA
#define FLASH_SPI_SCK_PIN         GPIO_Pin_2
#define FLASH_SPI_SCK_PinSource   GPIO_PinSource2
#define FLASH_SPI_SCK_AF          GPIO_AF_2

/* MISO：PC7（AF2） */
#define FLASH_SPI_MISO_CLK        RCC_AHBPeriph_GPIOC
#define FLASH_SPI_MISO_PORT       GPIOC
#define FLASH_SPI_MISO_PIN        GPIO_Pin_7
#define FLASH_SPI_MISO_PinSource  GPIO_PinSource7
#define FLASH_SPI_MISO_AF         GPIO_AF_2

/* MOSI：PD4（AF2） */
#define FLASH_SPI_MOSI_CLK        RCC_AHBPeriph_GPIOD
#define FLASH_SPI_MOSI_PORT       GPIOD
#define FLASH_SPI_MOSI_PIN        GPIO_Pin_4
#define FLASH_SPI_MOSI_PinSource  GPIO_PinSource4
#define FLASH_SPI_MOSI_AF         GPIO_AF_2

#define SPI_FLASH_CS_LOW()   GPIO_ResetBits(FLASH_SPI_CS_PORT, FLASH_SPI_CS_PIN)
#define SPI_FLASH_CS_HIGH()  GPIO_SetBits(FLASH_SPI_CS_PORT, FLASH_SPI_CS_PIN)

/* 等待超时时间 */
#define SPIT_FLAG_TIMEOUT         ((uint32_t)0x1000)
#define SPIT_LONG_TIMEOUT         ((uint32_t)0xFFFFFF)

/* ==================== 函数声明 ==================== */
void SPI_FLASH_Init(void);                      /* 初始化 SPI + GPIO */
uint32_t SPI_FLASH_ReadID(void);                /* 读 JEDEC ID（3 字节） */

void SPI_FLASH_BufferWrite(uint8_t* pBuffer, uint32_t WriteAddr, uint16_t NumByteToWrite);
void SPI_FLASH_BufferRead(uint8_t* pBuffer, uint32_t ReadAddr, uint16_t NumByteToRead);
void SPI_FLASH_PageWrite(uint8_t* pBuffer, uint32_t WriteAddr, uint16_t NumByteToWrite);

/* 连续突发读会话（流式顺序读，地址自动递增，减少 SPI 命令开销） */
void SPI_FLASH_BurstReadStart(uint32_t ReadAddr);
void SPI_FLASH_BurstReadBytes(uint8_t* pBuffer, uint16_t NumByteToRead);
void SPI_FLASH_BurstReadStop(void);

void SPI_FLASH_SectorErase(uint32_t SectorAddr); /* 擦 4KB 扇区 */
void SPI_FLASH_BulkErase(void);                  /* 整片擦除 */

uint8_t SPI_FLASH_SendByte(uint8_t byte);        /* 底层收发一个字节 */

#endif /* __BSP_SPI_FLASH_H */
