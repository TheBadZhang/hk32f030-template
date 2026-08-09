/**
  ******************************************************************************
  * @file    bsp_i2c_gpio.h
  * @author  HK32F030M_SDK
  * @brief   GPIO 模拟 I2C 头文件
  * @note    根据官方例程 "11 GPIO模拟I2C读写EEPROM-AT24C02" 移植
  *          SCL=PC6、SDA=PC5
  ******************************************************************************
  */
#ifndef __BSP_I2C_GPIO_H
#define __BSP_I2C_GPIO_H

#include "hk32f030m.h"

/**************************I2C参数定义********************************/
#define sEE_I2C_SCL_GPIO_CLK   RCC_AHBPeriph_GPIOC
#define sEE_I2C_SCL_PORT       GPIOC
#define sEE_I2C_SCL_PIN        GPIO_Pin_6
#define sEE_I2C_SCL_SOURCE     GPIO_PinSource6
#define sEE_I2C_SDA_GPIO_CLK   RCC_AHBPeriph_GPIOC
#define sEE_I2C_SDA_PORT       GPIOC
#define sEE_I2C_SDA_PIN        GPIO_Pin_5
#define sEE_I2C_SDA_SOURCE     GPIO_PinSource5

#define Sf_SCL_H  GPIO_SetBits(sEE_I2C_SCL_PORT, sEE_I2C_SCL_PIN)
#define Sf_SCL_L  GPIO_ResetBits(sEE_I2C_SCL_PORT, sEE_I2C_SCL_PIN)

#define Sf_SDA_H  GPIO_SetBits(sEE_I2C_SDA_PORT, sEE_I2C_SDA_PIN)
#define Sf_SDA_L  GPIO_ResetBits(sEE_I2C_SDA_PORT, sEE_I2C_SDA_PIN)

#define Sf_I2C_ACK_OK   0
#define Sf_I2C_ACK_FAIL 1

#define EEPROM_DEV_ADDR       0xA0
#define EEPROM_WR             0x00
#define EEPROM_RD             0x01
#define EEPROM_WORD_ADDR_SIZE 0x08

#define EEPROM_PAGE_SIZE  8
#define EEPROM_SIZE       256   /* 24xx02 总容量 */
/* #define EEPROM_PAGE_SIZE 16 */

/* 函数声明 */
void    Sf_I2C_Init(void);
void    Sf_I2C_Delay(uint8_t t);
void    Sf_I2C_Start(void);
void    Sf_I2C_Stop(void);
void    Sf_I2C_Ack(void);
void    Sf_I2C_Nack(void);
int8_t  Sf_I2C_GetAck(void);
void    Sf_I2C_SendOneByte(uint8_t dataValue);
uint8_t Sf_I2C_ReceiveOneByte(uint8_t ack_cmd);

#endif /* __BSP_I2C_GPIO_H */
