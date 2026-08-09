/**
  ******************************************************************************
  * @file    bsp_wwdg.h
  * @author  HK32F030M_SDK
  * @brief   窗口看门狗 WWDG 头文件
  * @note    根据官方例程 "20 WWDG——窗口看门狗" 移植
  ******************************************************************************
  */
#ifndef __BSP_WWDG_H
#define __BSP_WWDG_H

#include "hk32f030m.h"

/* 窗口计数器值，范围为：0x40~0x7F，一般设置成最大 0x7F */
#define WWDG_CNT  0x7F

void WWDG_Config(uint8_t tr, uint8_t wr, uint32_t prv);
void WWDG_Feed(void);

#endif /* __BSP_WWDG_H */
