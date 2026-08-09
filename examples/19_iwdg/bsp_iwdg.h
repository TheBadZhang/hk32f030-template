/**
  ******************************************************************************
  * @file    bsp_iwdg.h
  * @author  HK32F030M_SDK
  * @brief   独立看门狗 IWDG 头文件
  * @note    根据官方例程 "19 IWDG——独立看门狗" 移植
  ******************************************************************************
  */
#ifndef __IWDG_H
#define __IWDG_H

#include "hk32f030m.h"

void IWDG_Feed(void);
void IWDG_Config(uint8_t prv, uint16_t rlv);

#endif /* __IWDG_H */
