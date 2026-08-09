/**
  ******************************************************************************
  * @file    bsp_iwdg.c
  * @author  HK32F030M_SDK
  * @brief   独立看门狗 IWDG 源码
  * @note    根据官方例程 "19 IWDG——独立看门狗" 移植
  *          超时时间 Tout = prv/128 * rlv (s)，prv 预分频值、rlv 重装载值
  ******************************************************************************
  */

#include "bsp_iwdg.h"

/**
  * @brief  IWDG 配置
  * @param  prv：预分频器值，取值如下：
  *         @arg IWDG_Prescaler_4 / _8 / _16 / _32 / _64 / _128 / _256
  * @param  rlv：重装载值，取值范围 0~0xFFF
  * @retval 无
  * @note   IWDG_Config(IWDG_Prescaler_128, 890);  // IWDG 1s 超时溢出
  */
void IWDG_Config(uint8_t prv, uint16_t rlv)
{
  /* 使能 预分频寄存器 PR 和重装载寄存器 RLR 可写 */
  IWDG_WriteAccessCmd(IWDG_WriteAccess_Enable);

  /* 设置预分频器值 */
  IWDG_SetPrescaler(prv);

  /* 设置重装载寄存器值 */
  IWDG_SetReload(rlv);

  /* 把重装载寄存器的值放到计数器中 */
  IWDG_ReloadCounter();

  /* 使能 IWDG */
  IWDG_Enable();
}

/**
  * @brief  喂狗
  * @param  无
  * @retval 无
  */
void IWDG_Feed(void)
{
  /* 把重装载寄存器的值放到计数器中，喂狗，防止 IWDG 复位
     当计数器的值减到 0 的时候会产生系统复位 */
  IWDG_ReloadCounter();
}
