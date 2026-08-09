/**
  ******************************************************************************
  * @file    bsp_max7219.h
  * @author  HK32F030M_SDK
  * @brief   MAX7219 8x8 LED 点阵驱动头文件
  * @note    移植自 hk32f030m-template-main 的 Examples/SPI/MAX7219_8x8LED
  *          SPI1：SCK=PD3、MOSI=PD4、CS=PD7（复用功能 AF2）
  ******************************************************************************
  */
#ifndef __BSP_MAX7219_H
#define __BSP_MAX7219_H

#include "hk32f030m.h"

/* MAX7219 寄存器地址 */
#define MAX7219_DECODE_MODE  0x09
#define MAX7219_INTENSITY    0x0A
#define MAX7219_SCAN_LIMIT   0x0B
#define MAX7219_SHUT_DOWN    0x0C
#define MAX7219_DISPLAY_TEST 0x0F

/* 函数声明 */
void MAX7219_Init(void);
void MAX7219_Write(uint8_t addr, uint8_t dat);
void SPIx_GPIO_Config(void);   /* SPI GPIO 初始化（main 中调用） */
void SPIx_Config(void);        /* SPI1 主模式配置（main 中调用） */

#endif /* __BSP_MAX7219_H */
