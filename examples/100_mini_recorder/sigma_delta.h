/**
  ******************************************************************************
  * @file    sigma_delta.h
  * @author  HK32F030M_SDK
  * @brief   2 阶 Sigma-Delta 调制器（8-bit 输入 → 1/2/3/7-bit 多电平流）
  * @note    全 Q15 定点（输入 int16 满量程 -32768~+32767）：
  *           - 输入满量程在调制器内部缩放 ×63/128（x/2 − x/128）
  *             → ±16128 = 最大反馈范围，保证积分器有界、永不削波
  *           - 反馈步长取 2 的幂（SD_STEP_SHIFT），量化用移位代替除法
  *             （M0 无硬件除法器，非 2 幂步长会调用软件除法，中断内很慢）
  *           - 累加器 int32，输入在反馈范围内时不会溢出
  *          输出量化位数由 SD_OUT_BITS 选择：
  *            1 → 2 电平（0/1）      步长 2^15（满量程）
  *            2 → 4 电平（0~3）      步长 2^13
  *            3 → 8 电平（0~7）      步长 2^12
  *            7 → 128 电平（0~127）★ 步长 2^8（增益误差 0.78%）
  ******************************************************************************
  */
#ifndef __SIGMA_DELTA_H
#define __SIGMA_DELTA_H

#include "hk32f030m.h"

/* Q15 满量程 */
#define SD_Q15_FULL     ((int32_t)32768)

/* ★ 输出量化位数：1 / 2 / 3 / 7（默认 7：128 电平，配合 250kHz PWM 的 ARR+1=128） */
#ifndef SD_OUT_BITS
#define SD_OUT_BITS     7
#endif

/* 输出电平数 */
#define SD_LEVELS       (1 << SD_OUT_BITS)

/* 反馈步长移位（2 的幂，最接近 满量程/(LEVELS-1)）：
   1-bit → 2^15=32768（精确）；7-bit → 2^8=256（32768/127≈258，误差 0.78%）
   2/3-bit 为近似（误差较大，仅调试用） */
#if (SD_OUT_BITS == 1)
#define SD_STEP_SHIFT   15
#elif (SD_OUT_BITS == 2)
#define SD_STEP_SHIFT   13
#elif (SD_OUT_BITS == 3)
#define SD_STEP_SHIFT   12
#else
#define SD_STEP_SHIFT   8    /* 7-bit */
#endif
#define SD_STEP_Q15     (1 << SD_STEP_SHIFT)

/* 函数声明 */
void    SigmaDelta_Reset(void);               /* 复位调制器状态 */
uint8_t SigmaDelta_Modulate(int32_t sample_q15);  /* 2 阶调制一步（Q15 输入），返回 0..SD_LEVELS-1 */
uint8_t SigmaDelta_GetOutput(void);           /* 读取当前输出电平（不改变状态） */

#endif /* __SIGMA_DELTA_H */
