/**
  ******************************************************************************
  * @file    iic.h
  * @author  HK32F030M_SDK
  * @brief   I2C1 从机初始化及主机模式辅助函数声明
  * @note    移植自原厂 20_I2Cslave 工程 inc/iic.h。
  *          原厂 iic.h 中没有从机地址宏，地址是 iic.c 中的字面量 0xB0；
  *          本移植新增 I2C_SLAVE_ADDR 宏，便于对照与修改。
  ******************************************************************************
  */
#ifndef __IIC_H
#define __IIC_H

#include <stdint.h>

/**
  * @brief I2C1 从机自身地址（原厂 iic.c 中 I2C_OwnAddress1 = 0xB0）
  * @note  0xB0 是 8 位写地址形式，硬件取 OAR1.OA1[7:1] = 0x58，
  *        即 7 位从机地址 0x58：主机写事务地址字节 0xB0，读事务地址字节 0xB1。
  */
#define I2C_SLAVE_ADDR   ((uint8_t)0xB0)

void HKIIC_Init(void);
void HKIIC_Read(uint8_t SalveAddr, uint8_t startaddr, uint8_t *buffer, uint8_t Length);
void HKIIC_Write(uint8_t SalveAddr, uint8_t startaddr, uint8_t *buffer, uint8_t Length);

#endif /* __IIC_H */
