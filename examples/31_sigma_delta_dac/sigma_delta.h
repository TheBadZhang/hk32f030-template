/**
  ******************************************************************************
  * @file    sigma_delta.h
  * @author  HK32F030M_SDK
  * @brief   2 阶 Sigma-Delta 调制器（8-bit 输入 → 1-bit 流）头文件
  * @note    纯算法模块，无硬件依赖。每个调制器时钟周期输出 1 bit，
  *          在本例程中调制器时钟 = PWM 频率 = SD_OSR × 8kHz（见 bsp_sd_dac.h）
  *          输入为 8-bit 样本（0~255），与 SPI Flash 8-bit 存储格式一致
  ******************************************************************************
  */
#ifndef __SIGMA_DELTA_H
#define __SIGMA_DELTA_H

#include "hk32f030m.h"

/* 8-bit 满量程 */
#define SD_FULL_SCALE   ((int32_t)256)

/* 函数声明 */
void    SigmaDelta_Reset(void);               /* 复位调制器状态 */
uint8_t SigmaDelta_Modulate(uint8_t sample);  /* 2 阶调制一步，返回 1-bit 输出 */
uint8_t SigmaDelta_GetOutput(void);           /* 读取当前输出位（不改变状态） */

#endif /* __SIGMA_DELTA_H */
