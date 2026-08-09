/**
  ******************************************************************************
  * @file    bsp_tim1.h
  * @author  HK32F030M_SDK
  * @brief   高级定时器 TIM1 定时头文件
  * @note    根据官方例程 "16 TIM——高级定时器-定时" 移植
  *          PSC=31、Period=999 → 1ms 更新中断
  ******************************************************************************
  */
#ifndef __BSP_ADVANCETIME_H
#define __BSP_ADVANCETIME_H

#include "hk32f030m.h"

/********************高级定时器TIM参数定义，只限TIM1***************/
#define ADVANCE_TIM               TIM1
#define ADVANCE_TIM_APBxClock_FUN RCC_APB2PeriphClockCmd
#define ADVANCE_TIM_CLK           RCC_APB2Periph_TIM1
#define ADVANCE_TIM_Period        (1000 - 1)
#define ADVANCE_TIM_Prescaler     31
#define ADVANCE_TIM_IRQ           TIM1_UP_TRG_COM_IRQn
#define ADVANCE_TIM_IRQHandler    TIM1_UP_TRG_COM_IRQHandler

/**************************函数声明********************************/
void ADVANCE_TIM_Init(void);

#endif /* __BSP_ADVANCETIME_H */
