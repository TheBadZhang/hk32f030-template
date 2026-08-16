/**
  ******************************************************************************
  * @file    bsp_led_ui.c
  * @author  HK32F030Mxx_SDK
  * @brief   PC3 单 LED UI 驱动（TIM2_CH1 PWM 调光）
  * @note    PC3 = AF4 = TIM2_CH1，PWM 10kHz（ARR=3199），亮度 0~255。
  *          ⚠️ PC3 LED 为【低电平点亮】（阳极接 VCC、阴极接 PC3）：
  *          亮度反相 —— b 越大 → CCR 越小（占空比越低）→ LED 越亮。
  *          所有 UI 动画基于 hal_get_tick() 毫秒时基，主循环轮询 LED_UI_Process。
  *          录音期间 LED_PWM 由 LED_UI_RecordMute/Unmute 关闭/恢复。
  ******************************************************************************
  */

#include "bsp_led_ui.h"
#include "bsp_delay.h"

/* ============================ 引脚/外设 =============================== */
#define LED_UI_TIM           TIM2
#define LED_UI_TIM_CLK       RCC_APB1Periph_TIM2
#define LED_UI_TIM_CLK_FUN   RCC_APB1PeriphClockCmd
#define LED_UI_GPIO_CLK      RCC_AHBPeriph_GPIOC
#define LED_UI_GPIO_PORT     GPIOC
#define LED_UI_GPIO_PIN      GPIO_Pin_3
#define LED_UI_GPIO_SOURCE   GPIO_PinSource3
#define LED_UI_GPIO_AF       GPIO_AF_4      /* TIM2_CH1 */

/* PWM 频率：10kHz（周期 100us，人眼无闪烁） */
#define LED_UI_PWM_PERIOD    (32000000 / 10000 - 1)   /* = 3199 */
/* LED 占空比上限：ARR=3199，CCR 用 0~3199 */
#define LED_UI_CCR_MAX       LED_UI_PWM_PERIOD

/* ============================ 内部状态 ================================= */
static LedUiMode  s_mode = LED_UI_IDLE;
static uint8_t    s_brightness = 0;     /* 当前目标亮度（0~255） */
static uint8_t    s_blink_cnt = 0;      /* 剩余闪烁次数 */
static uint8_t    s_blink_on = 0;       /* 当前闪烁是否亮 */
static uint32_t   s_blink_last_ms = 0;  /* 闪烁节拍时间戳 */

/* 呼吸参数 */
static uint8_t    s_breath_on = 0;      /* 呼吸是否点亮 */
static uint32_t   s_breath_start_ms = 0; /* 呼吸起始时间戳（相位从 0 起算） */
static uint16_t   s_breath_period = 1500; /* 呼吸周期 ms */
static uint8_t    s_breath_phase = 0;   /* 呼吸相位 0~255 */

/* 进度条渐亮 */
static uint8_t    s_progress_pct = 0;   /* 0~100 */

/* VU 峰值（衰减式） */
static uint16_t   s_vu_peak = 0;

/* ============================ 底层 PWM ================================= */

/**
  * @brief  TIM2_CH1(PC3) PWM 初始化（直接寄存器操作）
  * @note   PSC=0 32MHz，ARR=3199 → 10kHz，CH1 输出
  * @param  无
  * @retval 无
  */
void LED_PWM_Init(void)
{
  /* 时钟 */
  LED_UI_TIM_CLK_FUN(LED_UI_TIM_CLK, ENABLE);
  RCC_AHBPeriphClockCmd(LED_UI_GPIO_CLK, ENABLE);

  /* PC3 = AF4 = TIM2_CH1（AFRL AFSEL3） */
  GPIO_PinAFConfig(LED_UI_GPIO_PORT, LED_UI_GPIO_SOURCE, LED_UI_GPIO_AF);
  GPIO_InitTypeDef gpio;
  gpio.GPIO_Pin   = LED_UI_GPIO_PIN;
  gpio.GPIO_Mode  = GPIO_Mode_AF;
  gpio.GPIO_OType = GPIO_OType_PP;
  gpio.GPIO_Speed = GPIO_Speed_10MHz;
  gpio.GPIO_PuPd  = GPIO_PuPd_NOPULL;
  gpio.GPIO_Schmit = GPIO_Schmit_Disable;
  GPIO_Init(LED_UI_GPIO_PORT, &gpio);

  /* TIM2 PWM1 模式 CH1 */
  TIM2->CR1 &= ~TIM_CR1_CEN;                     /* 先停 */
  TIM2->PSC = 0;
  TIM2->ARR = LED_UI_PWM_PERIOD;
  TIM2->CCMR1 = TIM_CCMR1_OC1M_2 | TIM_CCMR1_OC1M_1 | TIM_CCMR1_OC1PE;  /* PWM1 + 预装载 */
  TIM2->CCER |= TIM_CCER_CC1E;                   /* CH1 输出使能 */
  TIM2->CCR1 = LED_UI_CCR_MAX;                   /* 初始灭（低电平亮 → 全高占空比=灭） */
  TIM2->CR1 |= TIM_CR1_ARPE | TIM_CR1_CEN;       /* 预装载 + 启动 */
}

/**
  * @brief  设置亮度
  * @param  b：0~255（0=灭），映射到 CCR1 0~3199
  * @note   ⚠️ PC3 LED 为【低电平点亮】：亮度反相 ——
  *         b 越大 → CCR1 越小（占空比越低）→ LED 越亮
  * @retval 无
  */
void LED_SetBrightness(uint8_t b)
{
  TIM2->CCR1 = (uint16_t)(((uint16_t)(255 - b) * LED_UI_CCR_MAX) / 255);
  s_brightness = b;
}

/* ============================ 录音静默 ================================= */
/* 录音期间必须彻底关闭 TIM2 PWM 输出：即使低占空比，PWM 开关边沿
   仍会耦合到 ADC 输入（PC3 与 PD6 相邻/电源噪声），污染采样信号 */
static uint8_t s_record_mute = 0;   /* 1=录音静默中 */

/**
  * @brief  录音静默：关闭 TIM2 CH1 + PC3 拉高（LED 低电平点亮 → 拉高=灭；且无 PWM 边沿干扰 ADC）
  * @param  无
  * @retval 无
  */
void LED_UI_RecordMute(void)
{
  s_record_mute = 1;
  TIM2->CR1 &= ~TIM_CR1_CEN;         /* 停计数器 */
  TIM2->CCER &= ~TIM_CCER_CC1E;      /* 关 CH1 输出 */
  /* 释放 GPIO 复用：PC3 恢复普通 GPIO 并拉高（LED 低电平点亮 → 拉高=灭） */
  GPIO_InitTypeDef gpio;
  gpio.GPIO_Pin   = LED_UI_GPIO_PIN;
  gpio.GPIO_Mode  = GPIO_Mode_OUT;
  gpio.GPIO_OType = GPIO_OType_PP;
  gpio.GPIO_Speed = GPIO_Speed_2MHz;
  gpio.GPIO_PuPd  = GPIO_PuPd_NOPULL;
  GPIO_Init(LED_UI_GPIO_PORT, &gpio);
  GPIO_SetBits(LED_UI_GPIO_PORT, LED_UI_GPIO_PIN);   /* 拉高 = 灭 */
}

/**
  * @brief  录音结束：恢复 PC3 为 TIM2_CH1 复用 + 开 CH1 输出
  * @param  无
  * @retval 无
  */
void LED_UI_RecordUnmute(void)
{
  /* 恢复 PC3 为 TIM2_CH1 复用 */
  GPIO_PinAFConfig(LED_UI_GPIO_PORT, LED_UI_GPIO_SOURCE, LED_UI_GPIO_AF);
  GPIO_InitTypeDef gpio;
  gpio.GPIO_Pin   = LED_UI_GPIO_PIN;
  gpio.GPIO_Mode  = GPIO_Mode_AF;
  gpio.GPIO_OType = GPIO_OType_PP;
  gpio.GPIO_Speed = GPIO_Speed_10MHz;
  gpio.GPIO_PuPd  = GPIO_PuPd_NOPULL;
  gpio.GPIO_Schmit = GPIO_Schmit_Disable;
  GPIO_Init(LED_UI_GPIO_PORT, &gpio);

  TIM2->CCER |= TIM_CCER_CC1E;       /* 恢复 CH1 输出 */
  TIM2->CR1 |= TIM_CR1_CEN;          /* 重启计数器 */
  TIM2->CCR1 = (uint16_t)(((uint16_t)(255 - s_brightness) * LED_UI_CCR_MAX) / 255); /* 恢复亮度 */
  s_record_mute = 0;
}

/* ============================ 内部动画辅助 ============================= */

/** 呼吸：根据相位算亮度（正弦缓动：0→满→0）
    相位 0~255 → 表索引 0~63（>>2 防越界，表仅 65 项） */
static uint8_t BreathValue(void)
{
  /* 半周期表：0~255 映射 sin(0..π)，峰值 255 */
  static const uint8_t sin_tab[65] = {
    0, 25, 50, 75, 100, 124, 149, 173, 196, 219, 241, 254, 254, 241, 219, 196,
    173, 149, 124, 100, 75, 50, 25, 0, 0, 25, 50, 75, 100, 124, 149, 173,
    196, 219, 241, 254, 254, 241, 219, 196, 173, 149, 124, 100, 75, 50, 25, 0,
    0, 25, 50, 75, 100, 124, 149, 173, 196, 219, 241, 254, 254, 241, 219, 196,
    173
  };
  return sin_tab[s_breath_phase >> 2];   /* 相位 0~255 → 索引 0~63 */
}

/* ============================ UI 模式 ================================== */

/**
  * @brief  切换 UI 模式
  * @param  mode：目标模式
  * @retval 无
  */
void LED_UI_SetMode(LedUiMode mode)
{
  s_mode = mode;
  s_blink_cnt = 0;
  s_breath_on = 0;
  s_progress_pct = 0;
  s_vu_peak = 0;

  /* 立即生效部分模式 */
  switch (mode)
  {
  case LED_UI_IDLE:
    /* 空闲：弱呼吸（峰值 200/255≈79%，周期 2s；反相后 0%~79% 明显可见） */
    s_breath_period = 2000;
    s_breath_start_ms = hal_get_tick();
    s_breath_phase = 0;
    LED_SetBrightness(0);
    break;
  case LED_UI_PLAY:
    LED_SetBrightness(204);   /* 80% */
    break;
  case LED_UI_PAUSE:
    LED_SetBrightness(77);    /* 30% */
    break;
  case LED_UI_RECORD:
  case LED_UI_TONE:
    s_breath_period = 1500;
    s_breath_start_ms = hal_get_tick();
    s_breath_phase = 0;
    break;
  case LED_UI_ERROR:
    s_breath_start_ms = hal_get_tick();
    s_breath_on = 1;
    break;
  default:
    break;
  }
}

/**
  * @brief  闪烁 n 次后回空闲
  * @param  times：闪烁次数（1~255）
  * @retval 无
  */
void LED_UI_Blink(uint8_t times)
{
  s_mode = LED_UI_BLINK;
  s_blink_cnt = times * 2;   /* 每次 = 亮+灭 */
  s_blink_on = 1;
  s_blink_last_ms = hal_get_tick();
  LED_SetBrightness(255);
}

/**
  * @brief  长按进度渐亮（0~100）
  * @param  pct：0~100（0=灭，100=满亮）
  * @retval 无
  */
void LED_UI_Progress(uint8_t pct)
{
  s_mode = LED_UI_PROGRESS;
  s_progress_pct = pct;
  LED_SetBrightness((uint8_t)((uint16_t)pct * 255 / 100));
}

/**
  * @brief  音量电平更新（VU 模式）
  * @param  level：0~4095（ADC 幅值）
  * @retval 无
  */
void LED_UI_VU_Update(uint16_t level)
{
  /* 峰值保持 + 衰减（每更新一次衰减一点） */
  if (level > s_vu_peak)
  {
    s_vu_peak = level;
  }
  else
  {
    s_vu_peak = (s_vu_peak >> 1) + (s_vu_peak >> 3);   /* ×0.625 缓慢衰减 */
  }
}

/* ============================ 主循环轮询 =============================== */

/**
  * @brief  UI 状态机（主循环周期调用，非阻塞）
  * @param  无
  * @retval 无
  */
void LED_UI_Process(void)
{
  uint32_t now = hal_get_tick();

  switch (s_mode)
  {
  case LED_UI_IDLE:
  case LED_UI_RECORD:
  case LED_UI_TONE:
    /* 呼吸（SysTick 精确相位）：
       相位 = (已运行时间 × 256) / 周期 → 0~255 随时间线性推进，
       时间到周期值即回绕，周期精确、无累积误差 */
    {
      uint32_t elapsed = now - s_breath_start_ms;
      uint8_t  b;

      /* 相位 = (elapsed mod 周期) × 256 / 周期：
         elapsed 先对周期取余 → 乘积 < 周期×256（≤512000）绝不溢出，
         且 (k×周期 + r)×256/周期 的 uint8 截断 ≡ r×256/周期（数学等价）
         → 时间驱动、0~255 线性推进、周期精确、长时间运行无溢出 */
      s_breath_phase = (uint8_t)(((elapsed % s_breath_period) * 256) / s_breath_period);

      if (s_mode == LED_UI_IDLE)
      {
        /* 空闲：弱呼吸，峰值 200/255≈79%（反相后 0%~79% 明显可见） */
        b = (uint8_t)((uint16_t)BreathValue() * 200 / 255);
      }
      else
      {
        b = BreathValue();
      }

      LED_SetBrightness(b);
    }
    break;

  case LED_UI_BLINK:
    /* 闪烁：每 200ms 翻转 */
    if (now - s_blink_last_ms >= 200)
    {
      s_blink_last_ms = now;
      if (s_blink_on)
      {
        s_blink_on = 0;
        LED_SetBrightness(0);
      }
      else
      {
        s_blink_on = 1;
        LED_SetBrightness(255);
        s_blink_cnt--;
      }
      if (s_blink_cnt == 0)
      {
        LED_SetBrightness(0);
        s_mode = LED_UI_IDLE;
      }
    }
    break;

  case LED_UI_VU:
    /* VU：峰值映射亮度（0~4095 → 0~255，低音量微亮） */
    {
      uint16_t v = s_vu_peak;
      uint8_t  b;

      if (v > 3000)      b = 255;
      else if (v > 1000) b = (uint8_t)((v - 1000) * 255 / 2000);
      else               b = (uint8_t)(v >> 4);   /* <1000 微亮 */

      LED_SetBrightness(b);
      /* 衰减 */
      s_vu_peak = (s_vu_peak >> 1) + (s_vu_peak >> 3);
    }
    break;

  case LED_UI_ERROR:
    /* 慢闪 1s */
    if (now - s_breath_start_ms >= 500)
    {
      s_breath_start_ms = now;
      s_breath_on = !s_breath_on;
      LED_SetBrightness(s_breath_on ? 255 : 0);
    }
    break;

  default:
    break;   /* IDLE/PLAY/PAUSE/PROGRESS 无需轮询 */
  }
}

/**
  * @brief  上电自检：渐亮→渐灭 1 次（阻塞 ~0.8s）
  * @param  无
  * @retval 无
  */
void LED_UI_SelfTest(void)
{
  uint8_t i;

  for (i = 0; i < 255; i++)
  {
    LED_SetBrightness(i);
    delay_ms(1);
  }
  for (i = 255; i > 0; i--)
  {
    LED_SetBrightness((uint8_t)(i - 1));
    delay_ms(1);
  }
  LED_SetBrightness(0);
}

/*********************************************END OF FILE**********************/
