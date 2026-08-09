/**
  ******************************************************************************
  * @file    bsp_internal_flash.h
  * @author  HK32F030M_SDK
  * @brief   内部 FLASH 读写测试头文件
  * @note    根据官方例程 "25 读写内部FLASH" 移植
  *          FLASH_PAGE_SIZE=128B，测试区 0x08002000 ~ 0x08002400
  ******************************************************************************
  */
#ifndef __INTERNAL_FLASH_H
#define __INTERNAL_FLASH_H

#include "hk32f030m.h"

#define FLASH_PAGE_SIZE  ((uint16_t)0x80)

/* 写入的起始地址与结束地址 */
#define WRITE_START_ADDR  ((uint32_t)0x08002000)
#define WRITE_END_ADDR    ((uint32_t)0x08002400)

typedef enum
{
  FAILED = 0,
  PASSED = !FAILED
} TestStatus;

int InternalFlash_Test1(void);
int InternalFlash_Test2(void);

#endif /* __INTERNAL_FLASH_H */
