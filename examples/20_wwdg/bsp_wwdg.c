/**
  ******************************************************************************
  * @file    bsp_wwdg.c
  * @author  HK32F030M_SDK
  * @brief   窗口看门狗 WWDG 源码
  * @note    根据官方例程 "20 WWDG——窗口看门狗" 移植
  ******************************************************************************
  */

#include "bsp_wwdg.h"

/**
  * @brief  WWDG 中断优先级初始化
  * @param  无
  * @retval 无
  */
static void WWDG_NVIC_Config(void)
{
  NVIC_InitTypeDef NVIC_InitStructure;

  NVIC_InitStructure.NVIC_IRQChannel = WWDG_IRQn;
  NVIC_InitStructure.NVIC_IRQChannelPriority = 0;
  NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
  NVIC_Init(&NVIC_InitStructure);
}

/**
  * @brief  WWDG 配置函数
  * @param  tr：递减计时器的值，取值范围为：0x7f~0x40
  * @param  wr：窗口值，取值范围为：0x7f~0x40
  * @param  prv：预分频器值，取值可以是
  *         @arg WWDG_Prescaler_1 / _2 / _4 / _8
  * @retval 无
  */
void WWDG_Config(uint8_t tr, uint8_t wr, uint32_t prv)
{
  /* 开启 WWDG 时钟 */
  RCC_APB1PeriphClockCmd(RCC_APB1Periph_WWDG, ENABLE);

  /* 设置递减计数器的值 */
  WWDG_SetCounter(tr);

  /* 设置预分频器的值 */
  WWDG_SetPrescaler(prv);

  /* 设置上窗口值 */
  WWDG_SetWindowValue(wr);

  /* 设置计数器的值，使能 WWDG */
  WWDG_Enable(WWDG_CNT);

  /* 清除提前唤醒中断标志位 */
  WWDG_ClearFlag();
  /* 配置 WWDG 中断优先级 */
  WWDG_NVIC_Config();
  /* 开 WWDG 中断 */
  WWDG_EnableIT();
}

/**
  * @brief  喂狗
  * @param  无
  * @retval 无
  */
void WWDG_Feed(void)
{
  /* 喂狗，刷新递减计数器的值，设置成最大 WWDG_CNT=0x7F */
  WWDG_SetCounter(WWDG_CNT);
}
