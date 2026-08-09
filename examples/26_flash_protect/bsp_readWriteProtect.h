/**
  ******************************************************************************
  * @file    bsp_readWriteProtect.h
  * @author  HK32F030M_SDK
  * @brief   内部 FLASH 读写保护与解除头文件
  * @note    根据官方例程 "26 设置FLASH的读写保护与解除" 移植
  ******************************************************************************
  */
#ifndef __INTERNAL_FLASH_H
#define __INTERNAL_FLASH_H

#include "hk32f030m.h"

/* 信息输出 */
#define FLASH_DEBUG_ON  1

#define FLASH_INFO(fmt, arg...)   printf("<<-FLASH-INFO->> " fmt "\n", ##arg)
#define FLASH_ERROR(fmt, arg...)  printf("<<-FLASH-ERROR->> " fmt "\n", ##arg)
#define FLASH_DEBUG(fmt, arg...)  do { \
                                    if (FLASH_DEBUG_ON) \
                                    printf("<<-FLASH-DEBUG->> [%d]" fmt "\n", __LINE__, ##arg); \
                                  } while (0)

/* 函数声明 */
void WriteProtect_Toggle(void);
void ReadProtect_Toggle(void);

#endif /* __INTERNAL_FLASH_H */
