/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    hk32f030m_it.c
  * @brief   Interrupt Service Routines.
  * @note    外设中断中 USART1_IRQHandler 由 SDK 的 bsp_usart.c 提供，请勿重复定义
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "hk32f030m_it.h"
#include "bsp_ch455g.h"
#include "bsp_sd_dac.h"
#include "bsp_audio.h"
#include "sigma_delta.h"

#if SD_USE_SINE_TEST
#include "tone_gen.h"
#endif

/* 占空比统计（在 250kHz 调制中断内累加，主循环定时读取清零） */
volatile uint32_t g_sd_ones = 0;    /* 输出位为 1 的次数 */
volatile uint32_t g_sd_total = 0;   /* 调制总步数 */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
/* USER CODE END 0 */

/* External variables --------------------------------------------------------*/
/* USER CODE BEGIN EV */
/* USER CODE END EV */

/******************************************************************************/
/*           Cortex-M0 Processor Interruption and Exception Handlers          */
/******************************************************************************/
/**
  * @brief This function handles Non maskable interrupt.
  */
void NMI_Handler(void)
{
  while (1)
  {
  }
}

/**
  * @brief This function handles Hard fault interrupt.
  */
void HardFault_Handler(void)
{
  /* USER CODE BEGIN HardFault_IRQn 0 */
  /* USER CODE END HardFault_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_HardFault_IRQn 0 */
    /* USER CODE END W1_HardFault_IRQn 0 */
  }
}

/**
  * @brief This function handles System service call via SWI instruction.
  */
void SVC_Handler(void)
{
}

/**
  * @brief This function handles Pendable request for system service.
  */
void PendSV_Handler(void)
{
}

/**
  * @brief This function handles System tick timer.
  * @note  SysTick_Handler 由 sdk/bsp/bsp_delay.c 提供（weak，内部调用 hal_tick_inc），
  *        本文件无需重复定义；如应用需要自定义，请自行调用 hal_tick_inc()
  */

/******************************************************************************/
/*                 HK32F030M Peripherals Interrupt Handlers                   */
/*  Add here the Interrupt Handlers for the used peripheral peripherals.      */
/*  For the available peripheral interrupt handler names,                     */
/*  please refer to the startup file.                                         */
/******************************************************************************/

/* USER CODE BEGIN 1 */
/**
  * @brief  EXTI Line 3 中断（CH455G SEG7 按键中断输出 -> PC3）
  */
void EXTI3_IRQHandler(void)
{
  CH455G_EXTI_Handler();
}

/**
  * @brief  ADC1 转换完成中断：录音时保存样本
  * @note   录音状态由 AUDIO_OnADCEOC 处理（12-bit → 16-bit 左对齐 → 缓冲）
  */
void ADC1_IRQHandler(void)
{
  static int cnt = 0;
  if (ADC_GetITStatus(ADC1, ADC_IT_EOC) == SET)
  {
#if SD_USE_SINE_TEST
    g_play_current = ToneGen_NextSample() / 4;
#else
    AUDIO_OnADCEOC();
#endif
    ADC_ClearITPendingBit(ADC1, ADC_IT_EOC);
  }
}

/**
  * @brief  TIM6 定时中断：8kHz 采样节拍
  * @note   录音：触发 ADC 转换（由 AUDIO_OnTIM6Tick 处理）
  */
void TIM6_IRQHandler(void)
{
  if (TIM_GetITStatus(TIM6, TIM_IT_Update) != RESET)
  {
#if SD_USE_SINE_TEST
    /* 正弦测试模式：直接触发 ADC（样本由 ADC 中断的 ToneGen 产生），
       不经过录音/播放状态机 */
    ADC_StartOfConversion(ADC1);
#else
    /* 8kHz 节拍：录音时触发 ADC；播放时取样本到 g_play_current */
    AUDIO_OnTIM6Tick();
#endif
    TIM_ClearITPendingBit(TIM6, TIM_IT_Update);
  }
}

/**
  * @brief  TIM1 更新中断：Σ-Δ 调制节拍（= PWM 频率 250kHz）
  * @note   每个 PWM 周期执行一次：
  *         播放：取样本（16-bit 左对齐 → Q15）→ 2 阶 Σ-Δ 调制 → CCR
  *         非播放：CCR 置 0（无输出）
  *         ⚠️ 中断频率高（250kHz），保持代码精简
  */
void TIM1_UP_TRG_COM_IRQHandler(void)
{
  static int32_t s_sample = 0;                  /* 调制输入（Q15） */
  int32_t xq, yq;
  uint8_t playing;

  if (TIM1->SR & TIM_FLAG_Update)
  {
#if SD_USE_SINE_TEST
    /* 正弦测试模式：无条件调制（样本由 ADC1 中断的 ToneGen 产生） */
    xq = (int32_t)g_play_current;
#else
    /* 录音播放模式：仅播放状态输出，否则保持静音中点 */
    playing = (AUDIO_GetState() == AUDIO_PLAYING);
    if (!playing)
    {
      xq = 0;
    } else {
      xq = (int32_t)g_play_current;
    }
#endif

#if (SD_IIR_MODE == 2)
    /* ---- 二阶 Butterworth（DF2T，全 Q15 直通）---- */
    {
      static int32_t s_v1 = 0;
      static int32_t s_v2 = 0;
      int32_t v1n, v2n;
      yq = s_v1 + ((SD_IIR2_B0 * xq) >> SD_Q15_SHIFT);
      s_sample = yq;
      v1n = ((SD_IIR2_B1 * xq) >> SD_Q15_SHIFT)
          + (yq << 1)
          - ((SD_IIR2_A1F * yq) >> SD_Q15_SHIFT)
          + s_v2;
      v2n = ((SD_IIR2_B2 * xq) >> SD_Q15_SHIFT)
          - ((SD_IIR2_A2 * yq) >> SD_Q15_SHIFT);
      s_v1 = v1n;
      s_v2 = v2n;
    }
#elif (SD_IIR_MODE == 1)
    /* ---- 一阶低通（全 Q15 直通）---- */
    {
      static int32_t s_y1 = 0;
      yq = ((SD_IIR1_A * xq) >> SD_Q15_SHIFT)
         + ((SD_IIR1_1MA * s_y1) >> SD_Q15_SHIFT);
      s_sample = yq;
      s_y1 = yq;
    }
#else
    /* ---- 不滤波：直通 ---- */
    s_sample = xq;
#endif

    TIM1->CCR2 = SigmaDelta_Modulate(s_sample);

    /* 清更新标志（写 1 清除） */
    TIM1->SR = (uint16_t)~TIM_FLAG_Update;
  }
}
/* USER CODE END 1 */

/************************ (C) COPYRIGHT HK32F030M_SDK *****END OF FILE****/
