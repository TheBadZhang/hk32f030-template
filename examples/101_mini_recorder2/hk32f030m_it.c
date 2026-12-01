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
#include "bsp_sd_dac.h"
#include "bsp_audio.h"
#include "sigma_delta.h"
#include "log.h"

#if SD_USE_SINE_TEST
#include "tone_gen.h"
#endif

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
/* 按键唤醒标志（main.c 定义，EXTI ISR 置位） */
extern volatile uint8_t g_wakeup_pending;

/**
  * @brief  EXTI1 中断（KEY1=PA1 唤醒）
  * @note   停止模式按键唤醒；清挂起 + 置唤醒标志
  */
void EXTI1_IRQHandler(void)
{
  if (EXTI->PR & EXTI_PR_PR1)
  {
    EXTI->PR = EXTI_PR_PR1;   /* 写 1 清挂起 */
    g_wakeup_pending = 1;
  }
}

/**
  * @brief  EXTI4 中断（KEY4=PC4 唤醒）
  */
void EXTI4_IRQHandler(void)
{
  if (EXTI->PR & EXTI_PR_PR4)
  {
    EXTI->PR = EXTI_PR_PR4;
    g_wakeup_pending = 1;
  }
}

/**
  * @brief  EXTI5 中断（KEY3=PC5 唤醒）
  */
void EXTI5_IRQHandler(void)
{
  if (EXTI->PR & EXTI_PR_PR5)
  {
    EXTI->PR = EXTI_PR_PR5;
    g_wakeup_pending = 1;
  }
}

/**
  * @brief  EXTI6 中断（KEY2=PC6 唤醒）
  */
void EXTI6_IRQHandler(void)
{
  if (EXTI->PR & EXTI_PR_PR6)
  {
    EXTI->PR = EXTI_PR_PR6;
    g_wakeup_pending = 1;
  }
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
    g_play_current = ToneGen_NextSample() >> 3;
#else
    AUDIO_OnADCEOC();
#endif
    ADC_ClearITPendingBit(ADC1, ADC_IT_EOC);
  }
}

/**
  * @brief  TIM6 定时中断：8kHz 采样节拍
  * @note   由 AUDIO_OnTIM6Tick 分发：
  *         录音/测试：触发 ADC 转换；播放：从 FIFO 取样本；提示音：输出 Tone
  */
void TIM6_IRQHandler(void)
{
  if (TIM_GetITStatus(TIM6, TIM_IT_Update) != RESET)
  {
#if SD_USE_SINE_TEST
    /* 正弦测试模式：直接触发 ADC（样本由 ADC 中断的 ToneGen 产生） */
    ADC_StartOfConversion(ADC1);
#else
    /* 录音/播放/提示音状态机：8kHz 节拍处理 */
    AUDIO_OnTIM6Tick();
#endif
    TIM_ClearITPendingBit(TIM6, TIM_IT_Update);
  }
}

/**
  * @brief  TIM1 更新中断：调制节拍（= PWM 频率）
  * @note   每个 PWM 周期执行一次，频率随调制方式变化：
  *           Σ-Δ 模式（SD_MODULATOR_ORDER=1/2）→ 250kHz，输出 128 级
  *           直接 PWM 模式（SD_MODULATOR_ORDER=0）→ 8kHz，输出 4000 级（≈12 位）
  *         播放/提示音：取样本（16-bit 左对齐 → Q15）→ 调制 → CCR2
  *         非播放：样本置 0（输出中点 = 差分静音）
  *         ⚠️ Σ-Δ 模式中断频率高（250kHz），保持代码精简
  */
void TIM1_UP_TRG_COM_IRQHandler(void)
{
  static int32_t s_sample = 0;                  /* 当前样本（Q15） */
  int32_t xq;
  uint8_t playing;

  if (TIM1->SR & TIM_FLAG_Update)
  {
#if SD_USE_SINE_TEST
    /* 正弦测试模式：无条件调制（样本由 ADC1 中断的 ToneGen 产生） */
    xq = (int32_t)g_play_current;
#else
    /* 录音播放模式：仅播放/提示音状态输出，否则保持静音中点 */
    playing = (AUDIO_GetState() == AUDIO_PLAYING) || AUDIO_ToneActive();
    if (!playing)
    {
      xq = 0;
    } else {
      xq = (int32_t)g_play_current;
    }
#endif

    /* 调制方式选择（稳定性对照测试）：
       SD_MODULATOR_ORDER=2 → 二阶 Σ-Δ（默认，噪声整形更好）
       SD_MODULATOR_ORDER=1 → 一阶 Σ-Δ（无条件稳定，作基准对照）
       SD_MODULATOR_ORDER=0 → 直接 PWM（Q15→CCR2 线性映射，无 Σ-Δ） */
#if (SD_MODULATOR_ORDER == 0)
    /* ============ 直接 PWM（不经 Σ-Δ）============
       PWM 频率 = 采样率 8kHz（每采样点恰好输出 1 个 PWM 周期），
       ARR = SD_PWM_PERIOD = 3999 → CCR2 ∈ 0~3999，4000 级 ≈ 12 位
       （Σ-Δ 模式仅 128 级 / 7 位，此处位宽提升 5 位）

       Q15(-32768~+32767) → CCR2(0~3999)：
         ccr = (x + 32768) × 4000 / 65536
             = ((x + 32768) × SD_PWM_LEVELS) >> 16
       中点 0 → 2000（50% 占空比 = 差分静音）
       @note 全部中间量为 uint32（最大 65535×4000≈2.6e8，不溢出） */

    /* ⚠️ 此处不做 IIR 滤波：SD_IIR 系数按 250kHz 调制节拍设计，
       搬到 8kHz 后实际截止频率降到约 1/31（≈128Hz），会毁掉音频高频；
       直接 PWM 的纹波落在 8kHz，平滑/抗混叠交给外部低通滤波（截止 < 8kHz） */
    s_sample = xq;
    TIM1->CCR2 = (uint16_t)(((uint32_t)(s_sample + 32768) * SD_PWM_LEVELS) >> 16);
#else
    /* ============ Σ-Δ 调制（250kHz 过采样）============ */
#if (SD_IIR_MODE == 2)
    /* ---- 二阶 Butterworth（DF2T，全 Q15 直通）---- */
    {
      int32_t yq;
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
      int32_t yq;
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

    /* ⚠️ 调制器输入必须保持 Q15 满量程（±32767）！
       不要做 s_sample >>= 8 之类的缩放：调制器内部反馈是 ±16128 量级，
       输入被缩小后无法平衡反馈，积分器单向饱和 → 输出失真/压死 */

#if (SD_MODULATOR_ORDER == 1)
    TIM1->CCR2 = SigmaDelta1_Modulate(s_sample);
#else
    TIM1->CCR2 = SigmaDelta_Modulate(s_sample);
#endif
#endif

    /* 清更新标志（写 1 清除） */
    TIM1->SR = (uint16_t)~TIM_FLAG_Update;
  }
}
/* USER CODE END 1 */

/************************ (C) COPYRIGHT HK32F030M_SDK *****END OF FILE****/
