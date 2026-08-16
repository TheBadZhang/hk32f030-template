/**
  ******************************************************************************
  * @file    tone_gen.h
  * @author  HK32F030M_SDK
  * @brief   测试信号发生器：440Hz 正弦波（查表法）头文件
  * @note    纯算法模块。全 Q15 双极性定点输出（音频标准格式）：
  *           - 输出 -32768 ~ +32767（0 = 静音，±32767 = 满量程）
  *           - 128 点 Q15 正弦表（round(32767×sin(2πk/128))）
  *           - 相位累加器 24 位，输出频率 = TONE_FREQ_HZ
  *           - 幅度管理由 SigmaDelta_Modulate 内部 ×63/128 缩放完成
  *             （±32768 → ±16128 = Σ-Δ 最大反馈范围，永不削波）
  ******************************************************************************
  */
#ifndef __TONE_GEN_H
#define __TONE_GEN_H

#include "hk32f030m.h"

/* 采样率（需与 bsp_sd_dac.h 的 SD_SAMPLE_RATE 一致 = 8kHz） */
#define TONE_SAMPLE_RATE   8000

/* 相位累加器位宽（固定 24 位） */
#define TONE_PHASE_BITS    24

/* 默认频率 2000Hz（相位步进 = freq/sample_rate × 2^PHASE_BITS） */
#define TONE_DEFAULT_HZ    2000
#define TONE_PHASE_STEP    ((uint32_t)((uint64_t)TONE_DEFAULT_HZ * (1UL << TONE_PHASE_BITS) / TONE_SAMPLE_RATE))

/* 函数声明 */
void    ToneGen_Reset(void);              /* 复位相位累加器 */
void    ToneGen_SetFreq(uint32_t freq_hz);/* 设置输出频率（Hz），并复位相位 */
int16_t ToneGen_NextSample(void);         /* 产生下一个 Q15 样本（-32768~32767） */

#endif /* __TONE_GEN_H */
