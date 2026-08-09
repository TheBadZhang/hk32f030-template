/**
  ******************************************************************************
  * @file    bsp_internal_eeprom.h
  * @author  HK32F030M_SDK
  * @brief   内部 EEPROM + UID 读写测试头文件
  * @note    依据《HK32F030M 用户手册 V1.5》第 3.4 节（EEPROM）与第 22 章（UID）
  *          内部 EEPROM：0x0C00_0000 ~ 0x0C00_01BF（448 字节，按字节擦除/编程）
  *          - 编程：30us/字节（典型）；擦除：4ms/字节（典型）
  *          - 擦除后为随机值（非 0xFF）
  ******************************************************************************
  */
#ifndef __INTERNAL_EEPROM_H
#define __INTERNAL_EEPROM_H

#include "hk32f030m.h"

/* 内部 EEPROM 地址范围（16K 器件：448 字节） */
#define EEPROM_BASE_ADDR     ((uint32_t)0x0C000000)
#define EEPROM_SIZE          ((uint32_t)448)
#define EEPROM_END_ADDR      (EEPROM_BASE_ADDR + EEPROM_SIZE)

/* 测试区：前 64 字节（不影响后面用户数据区） */
#define EEPROM_TEST_ADDR     EEPROM_BASE_ADDR
#define EEPROM_TEST_LEN      ((uint32_t)64)

typedef enum
{
  FAILED = 0,
  PASSED = !FAILED
} TestStatus;

int InternalEEPROM_Test(void);
int InternalUID_Test(void);

#endif /* __INTERNAL_EEPROM_H */
