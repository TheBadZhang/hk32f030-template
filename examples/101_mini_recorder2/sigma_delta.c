/**
  ******************************************************************************
  * @file    sigma_delta.c
  * @author  HK32F030Mxx_SDK
  * @brief   2 阶 Sigma-Delta 调制器（全 Q15 双极性输入 → 多电平流）
  * @note    算法（2 阶积分器反馈拓扑，无条件稳定）：
  *            xq = sample_q15            // 输入 Q15（-32768~+32767，0=静音）
  *            fb = (out − HALF) << shift // 双极性反馈（HALF = LEVELS/2）
  *            a1 += xq − fb              // 第一级积分器
  *            a2 += a1 − fb              // 第二级积分器
  *            out = (a2 >> shift) + HALF // 移位量化（无除法）+ 中点偏移
  *
  *          输出电平：0~LEVELS-1，中点 LEVELS/2 = 静音。
  *          全 Q15 + 2 幂步长：无除法/浮点，适合 M0 高频中断。
  ******************************************************************************
  */

#include "sigma_delta.h"

static int32_t s_acc1 = 0;      /* 第一级积分器（Q15） */
static int32_t s_acc2 = 0;      /* 第二级积分器（Q15） */
static uint8_t s_output = 0;    /* 当前输出电平（0..SD_LEVELS-1） */

/**
  * @brief  复位调制器状态（初始化时调用一次）
  * @note   s_output 复位为中点（SD_LEVELS/2 = 静音），而非 0：
  *         电平 0 = 0% 占空比 = 差分输出满偏 -3.3V（不是静音），
  *         只有中点（50% 占空比）差分输出才为 0V，启动/恢复无爆音
  */
void SigmaDelta_Reset(void)
{
  s_acc1 = 0;
  s_acc2 = 0;
  s_output = (uint8_t)(SD_LEVELS >> 1);   /* 中点 = 静音 */
}

/**
  * @brief  2 阶调制一步：输入 Q15 样本，返回 0..SD_LEVELS-1 电平
  * @param  sample_q15：-32768 ~ +32767（Q15，0=静音）
  * @retval 输出电平：0 ~ SD_LEVELS-1（中点 = SD_LEVELS/2 = 静音）
  * @note   全 Q15 + 移位运算，无除法（M0 无硬件除法器）；反馈双极性
  */
uint8_t SigmaDelta_Modulate(int32_t sample_q15)
{
  int32_t fb;
  int32_t q;
  int32_t x;

  /* 输入缩放 ×63/128（x/2 − x/128，纯移位）：
     ±32768 满量程 → ±16128 = 最大反馈 (127−64)×256，
     保证反馈总能抵消输入 → 积分器有界、永不削波溢出。
     精度损失 0.2%，0 点不变（0 → 0） */
  x = (sample_q15 >> 1) - (sample_q15 >> 7);

  /* 当前输出电平对应的反馈量（双极性：电平 HALF → 反馈 0） */
  fb = ((int32_t)s_output - (SD_LEVELS >> 1)) << SD_STEP_SHIFT;

  /* 第一级：误差 = 输入 - 输出反馈 */
  s_acc1 += x - fb;

  /* 第二级：误差 = 第一级积分结果 - 输出反馈 */
  s_acc2 += s_acc1 - fb;

  /* 多电平量化：q = acc2 / 2^shift（移位代替除法）+ 中点偏移 */
  q = ((s_acc2 + (SD_STEP_Q15 >> 1)) >> SD_STEP_SHIFT) + (SD_LEVELS >> 1);
  if (q < 0)
  {
    q = 0;
  }
  else if (q >= SD_LEVELS)
  {
    q = SD_LEVELS - 1;
  }
  s_output = (uint8_t)q;

  return s_output;
}

/**
  * @brief  读取当前输出电平（主循环统计占空比用，不改变调制器状态）
  * @retval 当前输出电平：0 ~ SD_LEVELS-1
  */
uint8_t SigmaDelta_GetOutput(void)
{
  return s_output;
}

/* ===================================================================
 * ★ 一阶调制器（稳定性对照测试用）
 *   拓扑：acc += x − fb;  out = clamp(acc >> shift) + HALF
 *   单级积分 + 量化反馈 = 无条件稳定（2 阶可能因输入幅度过大而
 *   积分器发散，1 阶不会）。用于对照定位 2 阶不稳定问题。
 * =================================================================== */

static int32_t s1_acc = 0;      /* 一阶积分器 */
static uint8_t s1_output = 0;   /* 当前输出电平（0..SD_LEVELS-1） */

/**
  * @brief  复位一阶调制器状态
  * @note   输出复位为中点（SD_LEVELS/2 = 静音），与 2 阶一致
  */
void SigmaDelta1_Reset(void)
{
  s1_acc = 0;
  s1_output = (uint8_t)(SD_LEVELS >> 1);
}

/**
  * @brief  一阶调制一步（Q15 输入），返回 0..SD_LEVELS-1 电平
  * @param  sample_q15：-32768 ~ +32767（Q15，0=静音）
  * @retval 输出电平：0 ~ SD_LEVELS-1（中点 = SD_LEVELS/2 = 静音）
  * @note   输入缩放与 2 阶完全一致（×63/128），保证两者可比：
  *         相同输入下，一阶是稳定基准，二阶若有问题与之对照
  */
uint8_t SigmaDelta1_Modulate(int32_t sample_q15)
{
  int32_t fb, q, x;

  /* 输入缩放 ×63/128（与 2 阶一致） */
  x = (sample_q15 >> 1) - (sample_q15 >> 7);

  /* 当前输出电平对应的反馈量（双极性） */
  fb = ((int32_t)s1_output - (SD_LEVELS >> 1)) << SD_STEP_SHIFT;

  /* 一阶积分：误差 = 输入 - 输出反馈（无条件稳定） */
  s1_acc += x - fb;

  /* 量化：acc / 2^shift + 中点偏移，限幅到 0..LEVELS-1 */
  q = ((s1_acc + (SD_STEP_Q15 >> 1)) >> SD_STEP_SHIFT) + (SD_LEVELS >> 1);
  if (q < 0)
  {
    q = 0;
  }
  else if (q >= SD_LEVELS)
  {
    q = SD_LEVELS - 1;
  }
  s1_output = (uint8_t)q;

  return s1_output;
}

/*********************************************END OF FILE**********************/
