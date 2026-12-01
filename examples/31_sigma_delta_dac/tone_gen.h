/**
  ******************************************************************************
  * @file    tone_gen.h
  * @author  HK32F030M_SDK
  * @brief   测试信号发生器：440Hz 正弦波（查表法）头文件
  * @note    纯算法模块。8kHz 采样率下 440Hz 每个周期约 18.2 个采样点，
  *          用 128 点 8-bit 正弦表 + 相位累加器，输出 8-bit 满量程样本（0~255）。
  *          表内值 = 128 + 127×sin(2πk/128)，与 SPI Flash 8-bit 存储格式一致。
  ******************************************************************************
  */
#ifndef __TONE_GEN_H
#define __TONE_GEN_H

#include "hk32f030m.h"

/* 采样率与信号频率 */
#define TONE_SAMPLE_RATE   8000
#define TONE_FREQ_HZ       440

/* 相位累加器位宽与步进 = freq/sample_rate × 2^PHASE_BITS */
#define TONE_PHASE_BITS    24
#define TONE_PHASE_STEP    ((uint32_t)((uint64_t)TONE_FREQ_HZ * (1UL << TONE_PHASE_BITS) / TONE_SAMPLE_RATE))

/* 函数声明 */
void    ToneGen_Reset(void);              /* 复位相位累加器 */
uint8_t ToneGen_NextSample(void);         /* 产生下一个 8-bit 样本（0~255） */

#endif /* __TONE_GEN_H */
