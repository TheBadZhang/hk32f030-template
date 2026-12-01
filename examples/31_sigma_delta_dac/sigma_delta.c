/**
  ******************************************************************************
  * @file    sigma_delta.c
  * @author  HK32F030Mxx_SDK
  * @brief   2 阶 Sigma-Delta 调制器（8-bit 输入 → 1-bit 流）
  * @note    算法（2 阶积分器反馈拓扑，无条件稳定）：
  *            e1 = sample - out*256         // 第一级：输入与输出的误差
  *            a1 += e1                      // 第一级积分器
  *            e2 = a1 - out*256             // 第二级：一级积分结果与输出的误差
  *            a2 += e2                      // 第二级积分器
  *            out = (a2 >= 128) ? 1 : 0     // 符号量化
  *
  *          输出位流平均占空比 D ≈ sample/256（8-bit 输入满量程）。
  *          在本例程中调制器在 PWM 频率（= SD_OSR × 8kHz）下运行，int32 累加器
  *          值域有界不会溢出。
  ******************************************************************************
  */

#include "sigma_delta.h"

static int32_t s_acc1 = 0;      /* 第一级积分器 */
static int32_t s_acc2 = 0;      /* 第二级积分器 */
static uint8_t s_output_bit = 0; /* 当前输出位 */

/**
  * @brief  复位调制器状态（初始化时调用一次）
  */
void SigmaDelta_Reset(void)
{
  s_acc1 = 0;
  s_acc2 = 0;
  s_output_bit = 0;
}

/**
  * @brief  2 阶调制一步：输入 8-bit 样本，返回 1-bit 输出
  * @param  sample：0 ~ 255（8-bit 样本）
  * @retval 输出位：1 或 0
  */
uint8_t SigmaDelta_Modulate(uint8_t sample)
{
  int32_t err;

  /* 第一级：误差 = 输入 - 输出参考电平 */
  err = (int32_t)sample - (s_output_bit ? SD_FULL_SCALE : 0);
  s_acc1 += err;

  /* 第二级：误差 = 第一级积分结果 - 输出参考电平 */
  err = s_acc1 - (s_output_bit ? SD_FULL_SCALE : 0);
  s_acc2 += err;

  /* 符号量化（阈值 = 半量程） */
  if (s_acc2 >= (SD_FULL_SCALE / 2))
  {
    s_output_bit = 1;
  }
  else
  {
    s_output_bit = 0;
  }

  return s_output_bit;
}

/**
  * @brief  读取当前输出位（主循环统计占空比用，不改变调制器状态）
  * @retval 当前输出位：1 或 0
  */
uint8_t SigmaDelta_GetOutput(void)
{
  return s_output_bit;
}

/*********************************************END OF FILE**********************/
