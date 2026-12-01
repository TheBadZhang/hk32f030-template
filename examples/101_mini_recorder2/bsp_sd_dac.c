/**
  ******************************************************************************
  * @file    bsp_sd_dac.c
  * @author  HK32F030M_SDK
  * @brief   例程 31：Sigma-Delta DAC 外设驱动
  * @note    1. TIM1_CH2(PD2) + CH2N(PB4) 互补 PWM：
  *             Σ-Δ 模式（SD_MODULATOR_ORDER=1/2）250kHz，ARR+1=128 级（7 位），
  *             调制器时钟 = PWM 频率，每 PWM 周期调制 1 步；
  *             直接 PWM 模式（SD_MODULATOR_ORDER=0）8kHz，ARR+1=4000 级（≈12 位），
  *             每采样点输出 1 个 PWM 周期（占空比即样本值）
  *          2. TIM1 更新中断 = 调制节拍（= PWM 频率）
  *          3. TIM6 产生 8kHz 采样节拍，软件触发 ADC
  *          4. ADC1 通道 1（PD6/AIN1），EOC 中断读取
  *          数据流：TIM6 8kHz → 触发 ADC → EOC 存值 → TIM1 调制节拍 → CCR
  ******************************************************************************
  */

#include "bsp_sd_dac.h"
#include "sigma_delta.h"

volatile int32_t g_sd_adc_value = 0;
volatile uint8_t  g_sd_bit = 0;

/* ==================== ADC（PD6/AIN1） ==================== */

/**
  * @brief  ADC GPIO 初始化（PD6 模拟输入）
  */
static void SD_ADC_GPIO_Config(void)
{
  GPIO_InitTypeDef GPIO_InitStructure;

  RCC_AHBPeriphClockCmd(SD_ADC_GPIO_CLK, ENABLE);

  GPIO_InitStructure.GPIO_Pin  = SD_ADC_PIN;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AN;
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_10MHz;
  GPIO_Init(SD_ADC_PORT, &GPIO_InitStructure);
}

/**
  * @brief  ADC 模式配置（直接寄存器操作，省代码空间）
  * @note   功能固定：单次转换 + 软件触发 + 左对齐 + 向上扫描 + CH1(PD6)
  *         左对齐：12-bit 数据直接在高 12 位（bits15:4），无需软件移位
  *         采样时间 239.5 周期 ≈ 7.9us << 125us（8kHz 节拍）
  */
static void SD_ADC_Mode_Config(void)
{
  /* 打开 ADC 时钟（等效 RCC_APB2PeriphClockCmd(ADC, ENABLE)） */
  RCC->APB2ENR |= RCC_APB2ENR_ADCEN;

  /* 复位 ADC 外设（等效 ADC_DeInit） */
  RCC->APB2RSTR |= RCC_APB2RSTR_ADCRST;
  RCC->APB2RSTR &= ~RCC_APB2RSTR_ADCRST;

  /* CFGR1：单次转换 + 无外部触发 + 左对齐 + 向上扫描（等效 ADC_Init 默认值）
     左对齐 ALIGN=1：读回的 16-bit 值 = 12-bit<<4（0x0000~0xFFF0），
     正好匹配录音存储格式（左对齐），EOC 中断无需再 <<4
     采样由 TIM6 中断软件触发 */
  ADC1->CFGR1 = 0;

  /* 通道 1（PD6/AIN1）；采样时间 239.5 周期（SMPR[2:0]=111，等效 ADC_ChannelConfig） */
  ADC1->CHSELR = ADC_CHSELR_CHSEL1;
  ADC1->SMPR   = ADC_SampleTime_239_5Cycles;   /* 0x7 */

  /* 校准：置 ADCAL 并等待硬件清除（等效 ADC_GetCalibrationFactor，结果无需使用） */
  ADC1->CR |= ADC_CR_ADCAL;
  while (ADC1->CR & ADC_CR_ADCAL);

  /* 使能 EOC 中断（等效 ADC_ITConfig(ADC_IT_EOC, ENABLE)） */
  ADC1->IER |= ADC_IER_EOCIE;

  /* 使能 ADC 并等待就绪（等效 ADC_Cmd + 轮询 ADRDY） */
  ADC1->CR |= ADC_CR_ADEN;
  while (!(ADC1->ISR & ADC_ISR_ADRDY));
}

/**
  * @brief  ADC 中断优先级（低于 TIM6，避免打断采样节拍）
  */
static void SD_ADC_NVIC_Config(void)
{
  NVIC_InitTypeDef NVIC_InitStructure;

  NVIC_InitStructure.NVIC_IRQChannel = SD_ADC_IRQn_DEF;
  NVIC_InitStructure.NVIC_IRQChannelPriority = 2;
  NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
  NVIC_Init(&NVIC_InitStructure);
}

/* ==================== TIM6 8kHz 节拍（触发 ADC） ==================== */

/**
  * @brief  TIM6 定时中断配置（8kHz，仅用于触发 ADC 采样）
  */
static void SD_TIM6_Mode_Config(void)
{
  TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;

  SD_TIM6_APBxClock_FUN(SD_TIM6_CLK, ENABLE);

  TIM_TimeBaseStructure.TIM_Period = SD_TIM6_PERIOD;      /* 3999 → 8kHz */
  TIM_TimeBaseStructure.TIM_Prescaler = SD_TIM6_PRESCALER;
  TIM_TimeBaseInit(SD_TIM6, &TIM_TimeBaseStructure);

  TIM_ClearFlag(SD_TIM6, TIM_FLAG_Update);
  TIM_ITConfig(SD_TIM6, TIM_IT_Update, ENABLE);
  TIM_Cmd(SD_TIM6, ENABLE);
}

/**
  * @brief  TIM6 中断优先级配置
  */
static void SD_TIM6_NVIC_Config(void)
{
  NVIC_InitTypeDef NVIC_InitStructure;

  NVIC_InitStructure.NVIC_IRQChannel = SD_TIM6_IRQn_DEF;
  NVIC_InitStructure.NVIC_IRQChannelPriority = 2;   /* 低于 TIM1 调制节拍 */
  NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
  NVIC_Init(&NVIC_InitStructure);
}
/* ==================== TIM1 互补 PWM（PD2/PB4） ==================== */

/**
  * @brief  TIM1 CH2/CH2N GPIO 初始化
  */
static void SD_PWM_GPIO_Config(void)
{
  GPIO_InitTypeDef GPIO_InitStructure;

  /* CH2 = PD2 */
  RCC_AHBPeriphClockCmd(SD_CH2_GPIO_CLK, ENABLE);
  GPIO_PinAFConfig(SD_CH2_PORT, SD_CH2_PinSource, SD_CH2_AF);

  GPIO_InitStructure.GPIO_Pin   = SD_CH2_PIN;
  GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF;
  GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_10MHz;
  GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_NOPULL;
  GPIO_InitStructure.GPIO_Schmit = GPIO_Schmit_Disable;
  GPIO_Init(SD_CH2_PORT, &GPIO_InitStructure);

  /* CH2N = PB4 */
  RCC_AHBPeriphClockCmd(SD_CH2N_GPIO_CLK, ENABLE);
  GPIO_PinAFConfig(SD_CH2N_PORT, SD_CH2N_PinSource, SD_CH2N_AF);

  GPIO_InitStructure.GPIO_Pin = SD_CH2N_PIN;
  GPIO_Init(SD_CH2N_PORT, &GPIO_InitStructure);
}

/**
  * @brief  TIM1 互补 PWM 模式配置（PWM1，频率见 SD_PWM_RATE）
  * @note   无刹车输入（BKIN 不用）；死区 = SD_DEADTIME_NS（绝对时间，与 PWM 频率无关）
  */
static void SD_PWM_Mode_Config(void)
{
  TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
  TIM_OCInitTypeDef TIM_OCInitStructure;
  TIM_BDTRInitTypeDef TIM_BDTRInitStructure;

  SD_TIM_APBxClock_FUN(SD_TIM_CLK, ENABLE);

  /* 时基：32MHz，ARR = SD_PWM_PERIOD
     Σ-Δ 模式：ARR=127  → 250kHz，128 级（7 位）
     直接 PWM：ARR=3999 → 8kHz，  4000 级（≈12 位） */
  TIM_TimeBaseStructure.TIM_Period = SD_PWM_PERIOD;
  TIM_TimeBaseStructure.TIM_Prescaler = 0;
  TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
  TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
  TIM_TimeBaseStructure.TIM_RepetitionCounter = 0;
  TIM_TimeBaseInit(SD_TIM, &TIM_TimeBaseStructure);

  /* 输出比较通道 2：PWM1 模式，CH2 + CH2N 都使能 */
  TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1;
  TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;
  TIM_OCInitStructure.TIM_OutputNState = TIM_OutputNState_Enable;
  TIM_OCInitStructure.TIM_Pulse = SD_PWM_LEVELS >> 1;   /* 初始电平 = 周期中点（50% 占空比 = 静音，避免启动直流阶跃爆音） */
  TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High;
  TIM_OCInitStructure.TIM_OCNPolarity = TIM_OCNPolarity_High;
  TIM_OCInitStructure.TIM_OCIdleState = TIM_OCIdleState_Set;
  TIM_OCInitStructure.TIM_OCNIdleState = TIM_OCNIdleState_Reset;
  TIM_OC2Init(SD_TIM, &TIM_OCInitStructure);
  TIM_OC2PreloadConfig(SD_TIM, TIM_OCPreload_Enable);

  /* 刹车与死区：死区为**绝对时间** SD_DEADTIME_NS（详见 bsp_sd_dac.h），
     DTG = SD_DEADTIME_DTG = 时间 / tDTS；无刹车输入。
     ⚠️ 死区是硬件关断时间决定的常量，**不随 PWM 频率/ARR 变化**（
        tDTS 固定 31.25ns，故同一绝对时间的 DTG 也不变）；
        但其占周期的比例会随频率剧变，尺寸须按**最短周期**（Σ-Δ 250kHz
        仅 4µs）选取，否则互补 PWM 差分线性区被严重压缩 */
  TIM_BDTRInitStructure.TIM_OSSRState = TIM_OSSRState_Enable;
  TIM_BDTRInitStructure.TIM_OSSIState = TIM_OSSIState_Enable;
  TIM_BDTRInitStructure.TIM_LOCKLevel = TIM_LOCKLevel_OFF;
  TIM_BDTRInitStructure.TIM_DeadTime = SD_DEADTIME_DTG;
  TIM_BDTRInitStructure.TIM_Break = TIM_Break_Disable;
  TIM_BDTRInitStructure.TIM_BreakPolarity = TIM_BreakPolarity_High;
  TIM_BDTRInitStructure.TIM_AutomaticOutput = TIM_AutomaticOutput_Enable;
  TIM_BDTRConfig(SD_TIM, &TIM_BDTRInitStructure);

  /* 使能更新中断：调制节拍（= PWM 频率，每 PWM 周期调制 1 步）
     Σ-Δ 模式 250kHz；直接 PWM 模式 8kHz
     与 8kHz 采样（TIM6/ADC）完全独立，仅零阶保持读取 g_play_current */
  TIM_ClearFlag(SD_TIM, TIM_FLAG_Update);
  TIM_ITConfig(SD_TIM, TIM_IT_Update, ENABLE);

  TIM_Cmd(SD_TIM, ENABLE);
  TIM_CtrlPWMOutputs(SD_TIM, ENABLE);   /* 高级定时器主输出使能 */
}

/**
  * @brief  TIM1 更新中断优先级配置（调制节拍，最高优先级）
  */
static void SD_PWM_NVIC_Config(void)
{
  NVIC_InitTypeDef NVIC_InitStructure;

  NVIC_InitStructure.NVIC_IRQChannel = TIM1_UP_TRG_COM_IRQn;
  NVIC_InitStructure.NVIC_IRQChannelPriority = 0;
  NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
  NVIC_Init(&NVIC_InitStructure);
}

/**
* @brief  PD3 输出初始化（控制 H 桥使能，高电平工作）
* @param  无
* @retval 无
*/
static void PD3_GPIO_Config(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;

	/* 开启 GPIOD 端口时钟 */
	RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOD, ENABLE);

	/* 配置 PD3：推挽输出 */
	GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_3;
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_OUT;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_10MHz;
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_NOPULL;
	GPIO_Init(GPIOD, &GPIO_InitStructure);

	/* 初始状态：低电平（上电默认，H 桥关闭） */
	GPIO_ResetBits(GPIOD, GPIO_Pin_3);
}
/* ==================== 初始化入口 ==================== */

/**
  * @brief  Sigma-Delta DAC 初始化
  * @note   调用顺序：GPIO/外设时钟 → ADC → TIM6 → TIM1 PWM + 更新中断 → 触发首次转换
  *         初始化后 TIM1 保持关闭（等 PLAYING 状态由 SD_DAC_Enable 开启），
  *         避免 IDLE/录音期间 PWM 输出干扰 ADC 采样
  */
void SD_DAC_Init(void)
{
  uint16_t i;

  SD_ADC_GPIO_Config();
  SD_ADC_Mode_Config();
  SD_ADC_NVIC_Config();

  SD_TIM6_Mode_Config();
  SD_TIM6_NVIC_Config();

  SD_PWM_GPIO_Config();
  SD_PWM_Mode_Config();
  SD_PWM_NVIC_Config();

  PD3_GPIO_Config();

  SigmaDelta_Reset();

  /* 触发首次转换（后续由 TIM6 节拍触发） */
  ADC_StartOfConversion(ADC1);

  /* 初始化完成：默认关闭 TIM1（等 PLAYING 再开） */
  SD_DAC_Disable();
}

/**
  * @brief  开启 TIM1 调制输出（PLAYING 状态调用）
  * @note   使能更新中断 + 计数器 + 主输出
  * @param  无
  * @retval 无
  */
void SD_DAC_Enable(void)
{
  TIM_ClearFlag(SD_TIM, TIM_FLAG_Update);
  TIM_ITConfig(SD_TIM, TIM_IT_Update, ENABLE);
  TIM_Cmd(SD_TIM, ENABLE);
  TIM_CtrlPWMOutputs(SD_TIM, ENABLE);
	GPIO_SetBits(GPIOD, GPIO_Pin_3);
}

/**
  * @brief  关闭 TIM1 调制输出（非 PLAYING 状态调用）
  * @note   关主输出 + 计数器 + 更新中断（彻底停止，省电且不干扰 ADC）
  * @param  无
  * @retval 无
  */
void SD_DAC_Disable(void)
{
  TIM_CtrlPWMOutputs(SD_TIM, DISABLE);
  TIM_Cmd(SD_TIM, DISABLE);
  TIM_ITConfig(SD_TIM, TIM_IT_Update, DISABLE);
	GPIO_ResetBits(GPIOD, GPIO_Pin_3);
}

/*********************************************END OF FILE**********************/
