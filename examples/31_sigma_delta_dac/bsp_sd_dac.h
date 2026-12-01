/**
  ******************************************************************************
  * @file    bsp_sd_dac.h
  * @author  HK32F030M_SDK
  * @brief   例程 31：Sigma-Delta DAC（ADC 8kHz 采样 → 2 阶 Σ-Δ 调制 → 互补 PWM 输出）
  * @note    架构：
  *             PD6/AIN1 (ADC1_CH1) --8kHz采样--> 2阶 Σ-Δ 调制器 --1bit流-->
  *             TIM1_CH2 (PD2) + TIM1_CH2N (PB4) 互补 PWM（0%/100%）--> 低通滤波恢复模拟信号
  *
  *           过采样倍数由 SD_OSR 宏选择（4/8/16/32/64），手工测试时改这一处即可：
  *             SD_OSR=4  → PWM ≈ 32kHz
  *             SD_OSR=8  → PWM ≈ 64kHz
  *             SD_OSR=16 → PWM ≈ 128kHz
  *             SD_OSR=32 → PWM ≈ 256kHz
  *             SD_OSR=64 → PWM ≈ 516kHz
  *           调制器时钟 = PWM 频率，每个 PWM 周期输出 1 bit（占空比分辨率 1 bit），
  *           差分输出平均电平 = 3.3V × (2×D - 1)，D = adc/4096。
  *           过采样率越高带内噪声越低，但 PWM 频率越高、调制中断越频繁（CPU 占用越高）。
  ******************************************************************************
  */
#ifndef __BSP_SD_DAC_H
#define __BSP_SD_DAC_H

#include "hk32f030m.h"

/* ===================================================================
 * ★ 测试信号源开关（默认关闭）
 *   关闭：数据来自 PD6/AIN1 ADC 采样（8kHz）
 *   开启：内部直接产生 440Hz 正弦波（查表法），送入 Σ-Δ → PWM，
 *         不再读取 ADC（可断开输入，用于无信号源时验证链路）
 * =================================================================== */
#define SD_USE_SINE_TEST   (0)

/* ===================================================================
 * ★ 过采样率选择（手工测试：改这一处即可，其余宏自动推导）
 *   可选：4 / 8 / 16 / 32 / 64
 *   PWM 频率 = 32MHz / (ARR+1)，SD_OSR 倍过采样（调制器时钟 = PWM 频率）
 * =================================================================== */
#define SD_OSR          (16)

/* ADC 采样率（8kHz 固定，可改；过采样倍数为 SD_OSR） */
#define SD_SAMPLE_RATE  8000

/* 自动推导：PWM 周期数 = 系统时钟 / (采样率 × OSR) */
#define SD_PWM_PERIOD   (32000000 / (SD_SAMPLE_RATE * SD_OSR) - 1)

/* ============ TIM1 互补 PWM（CH2=PD2 / CH2N=PB4） ============ */
#define SD_TIM                 TIM1
#define SD_TIM_APBxClock_FUN   RCC_APB2PeriphClockCmd
#define SD_TIM_CLK             RCC_APB2Periph_TIM1

/* Σ-Δ 输出位 → CCR：1 → ARR+1（PWM1 模式恒高 100%），0 → 0（恒低 0%） */
#define SD_PWM_CCR_HIGH        (SD_PWM_PERIOD + 1)
#define SD_PWM_CCR_LOW         0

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
extern volatile uint8_t  g_sd_adc_value;   /* 最新 8-bit 样本（ADC>>4 或查表输出） */
extern volatile uint8_t  g_sd_adc_new;     /* 1 = 有新采样尚未送入调制器 */
extern volatile uint8_t  g_sd_bit;         /* 当前 Σ-Δ 输出位（主循环可读） */

/* ============ 函数声明 ============ */
void SD_DAC_Init(void);       /* 初始化 ADC(PD6) + TIM6(8kHz) + TIM1 互补PWM */

#endif /* __BSP_SD_DAC_H */
