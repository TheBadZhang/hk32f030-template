/**
  ******************************************************************************
  * @file    hk32f030m_it.c
  * @brief   Interrupt Service Routines.
  * @note    例程 31：数据流
  *          TIM6 8kHz 节拍 → 软件触发 ADC → ADC1 EOC 存值
  *          → TIM1 更新中断 512kHz：取新采样（零阶保持）+ 2 阶 Σ-Δ 调制 1 步
  *            + 1bit 互补 PWM 输出（0%/100%），并在中断内统计占空比
  ******************************************************************************
  */

#include "main.h"
#include "hk32f030m_it.h"
#include "bsp_sd_dac.h"
#include "sigma_delta.h"

#if SD_USE_SINE_TEST
#include "tone_gen.h"
#endif

/* 占空比统计（在 512kHz 调制中断内累加，主循环定时读取清零） */
volatile uint32_t g_sd_ones = 0;    /* 输出位为 1 的次数 */
volatile uint32_t g_sd_total = 0;   /* 调制总步数 */

/******************************************************************************/

/*                 HK32F030M Peripherals Interrupt Handlers                   */
/******************************************************************************/

/**
  * @brief  ADC1 转换完成中断：保存采样值并置标志
  * @note   12-bit ADC 值右移 4 位 → 8-bit，与 Σ-Δ 调制器输入宽度一致
  */
void ADC1_IRQHandler(void)
{
  if (ADC_GetITStatus(ADC1, ADC_IT_EOC) == SET)
  {
    g_sd_adc_value = (uint8_t)(ADC_GetConversionValue(ADC1) >> 4);
    g_sd_adc_new = 1;
  }
  ADC_ClearITPendingBit(ADC1, ADC_IT_EOC);
}

/**
  * @brief  TIM6 定时中断：8kHz 采样节拍
  * @note   SD_USE_SINE_TEST=1：直接产生 440Hz 查表样本（旁路 ADC）
  *         SD_USE_SINE_TEST=0：触发 ADC 转换（默认）
  */
void TIM6_IRQHandler(void)
{
  if (TIM_GetITStatus(TIM6, TIM_IT_Update) != RESET)
  {
#if SD_USE_SINE_TEST
    /* 测试信号源：440Hz 查表 → 8-bit 样本，直接送入调制输入 */
    g_sd_adc_value = ToneGen_NextSample();
    g_sd_adc_new = 1;
#else
    /* 触发一轮 ADC 转换（约 8us，远小于 125us 周期） */
    ADC_StartOfConversion(ADC1);
#endif

    TIM_ClearITPendingBit(TIM6, TIM_IT_Update);
  }
}

/**
  * @brief  TIM1 更新中断：调制节拍（= PWM 频率 = SD_OSR × 8kHz）
  * @note   每个 PWM 周期执行一次：
  *          1. 若 ADC 有新采样，装入调制输入（零阶保持，持续 SD_OSR 个 PWM 周期）
  *          2. 2 阶 Σ-Δ 调制 1 步，输出 1 bit
  *          3. 互补 PWM 占空比 0%/100%（1 bit 分辨率）
  *          4. 统计输出位（供主循环验证占空比）
  *          ⚠️ 本中断频率高（512kHz），务必保持代码精简；直接操作寄存器
  *          ⚠️ 中断优先级 0（最高），期间 ADC/TIM6 中断被屏蔽，标志读写安全
  */
void TIM1_UP_TRG_COM_IRQHandler(void)
{
  static uint8_t s_sample = 0;    /* 当前调制输入（8-bit，零阶保持） */

  if (TIM1->SR & TIM_FLAG_Update)
  {
    /* 新采样装入（8-bit 原子读） */
    if (g_sd_adc_new)
    {
      s_sample = g_sd_adc_value;
      g_sd_adc_new = 0;
    }

    /* 2 阶 Σ-Δ 调制一步（LTO 内联，纯整数运算） */
    g_sd_bit = SigmaDelta_Modulate(s_sample);

    /* 1 bit 互补 PWM：直接写 CCR2（PD2/PD4 互补对） */
    TIM1->CCR2 = g_sd_bit ? SD_PWM_CCR_HIGH : SD_PWM_CCR_LOW;

    /* 占空比统计 */
    g_sd_ones  += g_sd_bit;
    g_sd_total++;

    /* 清更新标志（写 1 清除） */
    TIM1->SR = (uint16_t)~TIM_FLAG_Update;
  }
}

/************************ (C) COPYRIGHT HK32F030M_SDK *****END OF FILE****/
