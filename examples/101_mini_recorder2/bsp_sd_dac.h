/**
  ******************************************************************************
  * @file    bsp_sd_dac.h
  * @author  HK32F030M_SDK
  * @brief   例程 31：Sigma-Delta DAC（ADC 8kHz 采样 → 多电平 Σ-Δ → 互补 PWM 输出）
  * @note    架构：
  *             PD6/AIN1 (ADC1_CH1) --8kHz采样--> Σ-Δ 调制器/直通 -->
  *             TIM1_CH2 (PD2) + TIM1_CH2N (PB4) 互补 PWM --> 低通滤波
  *
  *           PWM 频率随调制方式自动切换（见 SD_MODULATOR_ORDER）：
  *           Σ-Δ 模式（ORDER=1/2）：PWM = 250kHz，ARR+1 = 128 级（7 位），
  *             过采样率 = 250k/8k = 31.25×，靠噪声整形换取带内精度。
  *           直接 PWM 模式（ORDER=0）：每采样点输出 1 个 PWM 周期，
  *             PWM = 8kHz，ARR+1 = 32MHz/8kHz = 4000 级 ≈ 12 位，
  *             分辨率不再依赖过采样（比 7 位精细 31 倍），
  *             但占空比纹波落在 8kHz，需外部低通滤波截止 < 8kHz。
  *
  *           ★ 死区（SD_DEADTIME_NS）是**绝对时间**，与 PWM 频率无关；
  *             但它占周期的比例会随频率变，故必须按最短周期取小值。
  *
  *           差分输出平均电平 = 3.3V × (2×D - 1)，D = adc/4096。
  ******************************************************************************
  */
#ifndef __BSP_SD_DAC_H
#define __BSP_SD_DAC_H

#include "hk32f030m.h"
#include "sigma_delta.h"   /* SD_MODULATOR_ORDER：调制方式选择（决定 PWM 频率/位宽） */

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
 * ★ 采样率（8kHz 固定，录音/播放节拍）
 * =================================================================== */
#define SD_SAMPLE_RATE  8000

/* ===================================================================
 * ★ PWM 频率/位宽随调制方式自动切换：
 *   Σ-Δ 模式（SD_MODULATOR_ORDER = 1/2，默认）：
 *     PWM = 调制器时钟 250kHz → ARR = 127 → 128 级（7 位）
 *     过采样率 = 250k/8k = 31.25×，高频量化噪声被整形到带外
 *   直接 PWM 模式（SD_MODULATOR_ORDER = 0）：
 *     每个采样点恰好输出 1 个 PWM 周期 → PWM = 采样率 8kHz
 *     ARR = 3999 → 4000 级 ≈ 12 位（位宽提升 5 位，比 7 位精细 31 倍）
 *     占空比直接代表样本值，不再依赖过采样（无噪声整形，
 *     故必须由外部低通滤波器把 8kHz 纹波滤掉）
 * =================================================================== */
#if (SD_MODULATOR_ORDER == 0)
#define SD_PWM_RATE     SD_SAMPLE_RATE      /* 8kHz → ARR = 3999，4000 级（≈12 位） */
#else
#define SD_PWM_RATE     250000              /* 250kHz → ARR = 127，128 级（7 位） */
#endif

/* 自动推导：PWM 周期数 = 系统时钟 / PWM频率 - 1（Σ-Δ:127 / 直接PWM:3999） */
#define SD_PWM_PERIOD   (32000000 / SD_PWM_RATE - 1)

/* PWM 电平数：CCR 有效范围 0 ~ SD_PWM_LEVELS-1（= ARR+1） */
#define SD_PWM_LEVELS   (SD_PWM_PERIOD + 1)

/* ---- 编译期校验（改错配置时直接报错，而不是上板才出异常波形）---- */
/* 1) PWM 周期必须整除系统时钟（否则实际频率与预期不符） */
_Static_assert((SD_PWM_PERIOD + 1) * SD_PWM_RATE == 32000000, "SD_PWM_RATE does not divide 32MHz exactly");
/* 2) 直接 PWM 模式下 PWM 必须等于采样率（每采样点 1 个 PWM 周期） */
#if (SD_MODULATOR_ORDER == 0)
_Static_assert(SD_PWM_RATE == SD_SAMPLE_RATE, "direct PWM requires PWM rate == sample rate");
#endif
/* 3) CCR 为 16 位，电平数不能超限 */
_Static_assert(SD_PWM_LEVELS <= 65536, "SD_PWM_LEVELS exceeds 16-bit CCR range");

/* ===================================================================
 * ★ 死区时间（互补 PWM 上下管切换的安全间隔）
 *
 *   概念（常见误区）：死区是**绝对时间**，不是周期的比例！
 *     它由 H 桥 MOSFET 的关断时间决定（栅极电阻/栅电容/驱动能力），
 *     与 PWM 频率、ARR 无关 → 切换 PWM 频率时 DTG 值**不需要跟着改**。
 *     反过来说：为了让死区保持恒定时间，频率变了 DTG 恰恰应该不变。
 *
 *   但可容忍的**上限**受周期约束（死区占周期比例不能大）：
 *     瓶颈是**最短周期**——Σ-Δ 模式 250kHz 时周期只有 4µs，
 *     而直接 PWM 模式 8kHz 周期 125µs，宽松 31 倍。
 *     所以要按 250kHz 定尺寸，该值在 8kHz 下只占 0.2%，自然成立。
 *
 *   占周期比例如何影响输出（互补 PWM + 差分负载）：
 *     死区把每路脉冲各削掉 DT（上升沿延迟），差分 = (2D-1)·Vcc
 *     不受影响，但当 D·T < DT 时该路脉冲被完全吃掉 → 削顶。
 *     差分线性区 = ±(1 − 2·DTG/LEVELS)·Vcc
 *       DTG=50（1.56µs）→ 占周期 39% → 仅 ±22% 满量程（大声压缩畸变）
 *       DTG=8 （250ns）  → 占周期 6%  → ±88% 满量程（推荐）
 *
 *   @note DTG 编码（DTG ≤ 127 时）：死区 = DTG × tDTS，
 *         tDTS = 31.25ns（CR1.CKD = DIV1，不分频）
 *   @note 死区只需满足“> 硬件最小关断时间”且“尽可能小”：
 *         超出必要值没有任何好处，只会多压缩线性区
 * =================================================================== */
#ifndef SD_DEADTIME_NS
#define SD_DEADTIME_NS   250     /* 绝对死区时间（ns）：给硬件关断时间留裕量 */
#endif
/* DTG = 死区(ns) / tDTS(ns) = ns × 32 / 1000（整数运算，tDTS=31.25ns） */
#define SD_DEADTIME_DTG  ((SD_DEADTIME_NS) * 32 / 1000)

/* 编译期校验：死区 ≤ 周期 12.5%（保证差分线性区 ≥ ±75% 满量程）
   本式随 SD_PWM_PERIOD 自动适配：Σ-Δ 模式(127)严格、直接 PWM(3999)宽松 */
_Static_assert(SD_DEADTIME_DTG * 8 <= SD_PWM_PERIOD,
               "dead time > 12.5% of PWM period: differential swing badly compressed");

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
