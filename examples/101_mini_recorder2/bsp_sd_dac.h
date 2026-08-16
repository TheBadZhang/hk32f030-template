/**
  ******************************************************************************
  * @file    bsp_sd_dac.h
  * @author  HK32F030M_SDK
  * @brief   例程 31：Sigma-Delta DAC（ADC 8kHz 采样 → 多电平 Σ-Δ → 互补 PWM 输出）
  * @note    架构：
  *             PD6/AIN1 (ADC1_CH1) --8kHz采样--> 多电平 Σ-Δ 调制器 -->
  *             TIM1_CH2 (PD2) + TIM1_CH2N (PB4) 互补 PWM（250kHz, 128 级）--> 低通滤波
  *
  *           PWM = 250kHz（ARR+1=128），调制器时钟 = PWM 频率
  *           过采样率 = 250k/8k = 31.25×
  *           差分输出平均电平 = 3.3V × (2×D - 1)，D = adc/4096。
  *           过采样率越高带内噪声越低，但 PWM 频率越高、调制中断越频繁（CPU 占用越高）。
  ******************************************************************************
  */
#ifndef __BSP_SD_DAC_H
#define __BSP_SD_DAC_H

#include "hk32f030m.h"
#include "sigma_delta.h"   /* SD_LEVELS：Σ-Δ 输出电平数 */

/* ===================================================================
 * ★ 播放音量衰减（缓解电源冲击）
 *   播放时样本在 Σ-Δ 调制前衰减：SD_PLAY_VOLUME=100 全音量，
 *   每降 1 约 -0.09dB。喇叭电流 ≈ 正比于音量。
 *   若按播放键时芯片掉电复位，先降到 30~50 验证。
 * =================================================================== */
#ifndef SD_PLAY_VOLUME
#define SD_PLAY_VOLUME  50
#endif

/* ===================================================================
 * ★ 播放软启动（fade-in）时长（ms）
 *   播放开始后音量从 0 线性升到满（8kHz 节拍步进），
 *   避免 H 桥瞬间满幅冲击电源。0 = 关闭软启动。
 * =================================================================== */
#ifndef SD_FADE_IN_MS
#define SD_FADE_IN_MS   100
#endif

/* ===================================================================
 * ★ 测试信号源开关（关闭 —— app 使用真实 ADC 录音/播放）
 *   关闭：数据来自 PD6/AIN1 ADC 采样（8kHz）
 *   开启：内部直接产生正弦波（仅调试用）
 * =================================================================== */
#define SD_USE_SINE_TEST   (0)

/* ===================================================================
 * ★ PWM 频率独立定义：250kHz（ARR+1 = 128）
 *   采样率 8kHz（录音/播放节拍），调制器时钟 = PWM 频率 250kHz
 *   过采样率 = 250k/8k = 31.25×
 * =================================================================== */
#define SD_PWM_RATE     250000

/* ADC 采样率（8kHz 固定，录音/播放节拍） */
#define SD_SAMPLE_RATE  8000

/* 自动推导：PWM 周期数 = 系统时钟 / PWM频率 - 1 = 127（对应 128 级） */
#define SD_PWM_PERIOD   (32000000 / SD_PWM_RATE - 1)

/* ===================================================================
 * ★ Σ-Δ 输入低通滤波模式选择（宏切换）：
 *     SD_IIR_MODE = 0  不滤波（零阶保持直通）
 *     SD_IIR_MODE = 1  一阶低通（fc≈4kHz @250kHz）
 *     SD_IIR_MODE = 2  二阶 Butterworth（fc=4kHz @250kHz）
 *   全部 Q15 定点，无浮点/除法。
 * =================================================================== */
#define SD_IIR_MODE     1
#define SD_Q15_SHIFT    8

/* ---- 一阶系数（SD_IIR_MODE=1，fc=4kHz）：y[n] = A·x + (1−A)·y[n−1] ---- */
#define SD_IIR1_A       ((int32_t)(0.095643 * (1 << SD_Q15_SHIFT)))  /* ≈3134 */
#define SD_IIR1_1MA     ((1 << SD_Q15_SHIFT) - SD_IIR1_A)            /* ≈29634 */

/* ---- 二阶系数（SD_IIR_MODE=2，fc=4kHz）：Butterworth DF2T ---- */
/* y[n] = b0·x + v1;  v1[n+1] = b1·x − a1·y + v2;  v2[n+1] = b2·x − a2·y
   a1=−1.858 超 Q15，拆分为 −a1 = 2 − A1F/2^15 */
#define SD_IIR2_B0      ((int32_t)(0.002357 * (1 << SD_Q15_SHIFT)))  /* ≈77 */
#define SD_IIR2_B1      ((int32_t)(0.004714 * (1 << SD_Q15_SHIFT)))  /* ≈154 */
#define SD_IIR2_B2      ((int32_t)(0.002357 * (1 << SD_Q15_SHIFT)))  /* ≈77 */
#define SD_IIR2_A1F     ((int32_t)(0.141957 * (1 << SD_Q15_SHIFT)))  /* 2+a1 ≈4652 */
#define SD_IIR2_A2      ((int32_t)(0.867472 * (1 << SD_Q15_SHIFT)))  /* ≈28425 */

/* ============ TIM1 互补 PWM（CH2=PD2 / CH2N=PB4） ============ */
#define SD_TIM                 TIM1
#define SD_TIM_APBxClock_FUN   RCC_APB2PeriphClockCmd
#define SD_TIM_CLK             RCC_APB2Periph_TIM1

/* CH2 引脚：PD2 */
#define SD_CH2_GPIO_CLK        RCC_AHBPeriph_GPIOD
#define SD_CH2_PORT            GPIOD
#define SD_CH2_PIN             GPIO_Pin_2
#define SD_CH2_PinSource       GPIO_PinSource2
#define SD_CH2_AF              GPIO_AF_3

/* CH2N 引脚：PB4 */
#define SD_CH2N_GPIO_CLK       RCC_AHBPeriph_GPIOB
#define SD_CH2N_PORT           GPIOB
#define SD_CH2N_PIN            GPIO_Pin_4
#define SD_CH2N_PinSource      GPIO_PinSource4
#define SD_CH2N_AF             GPIO_AF_3

/* ============ TIM6 8kHz 采样节拍（触发 ADC） ============ */
#define SD_TIM6                 TIM6
#define SD_TIM6_APBxClock_FUN   RCC_APB1PeriphClockCmd
#define SD_TIM6_CLK             RCC_APB1Periph_TIM6
/* 32MHz / (0+1) / (4000-1+1) = 8kHz */
#define SD_TIM6_PRESCALER       0
#define SD_TIM6_PERIOD          (32000000 / SD_SAMPLE_RATE - 1)   /* = 3999 */
#define SD_TIM6_IRQn_DEF        TIM6_IRQn

/* ============ ADC：PD6 = AIN1 = ADC1_CH1 ============ */
#define SD_ADC_GPIO_CLK         RCC_AHBPeriph_GPIOD
#define SD_ADC_PORT             GPIOD
#define SD_ADC_PIN              GPIO_Pin_6
#define SD_ADC_CHANNEL          ADC_Channel_1
#define SD_ADC_IRQn_DEF         ADC1_IRQn

/* ============ 供中断/主循环访问的采样状态 ============ */
extern volatile int32_t g_sd_adc_value;  /* 最新 Q15 样本（ADC 或查表输出，-32768~32767） */
extern volatile uint8_t  g_sd_bit;         /* 当前 Σ-Δ 输出电平 0..SD_LEVELS-1（主循环可读） */

/* ============ 函数声明 ============ */
void SD_DAC_Init(void);       /* 初始化 ADC(PD6) + TIM6(8kHz) + TIM1 互补PWM */
void SD_DAC_Enable(void);     /* 开启 TIM1 调制（PLAYING 状态调用） */
void SD_DAC_Disable(void);    /* 关闭 TIM1 调制（非 PLAYING 状态调用） */

#endif /* __BSP_SD_DAC_H */
