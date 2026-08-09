/**
  ******************************************************************************
  * @file    hk32f030m_it_template.c
  * @brief   中断服务函数模板（复制到你的工程中使用，如 app/hk32f030m_it.c）
  * @note    ⚠️ 默认无需此文件：
  *          startup_hk32f030m.s 已为所有中断提供 .weak 弱定义（统一跳转
  *          Default_Handler 死循环），未使用的中断无需任何处理代码。
  *          只有需要实际处理中断时，才复制本模板并在对应函数中填写逻辑。
  *
  *          使用步骤：
  *          1. 将本文件复制为 <工程目录>/hk32f030m_it.c（.h 一并复制）
  *          2. 只保留/实现你用到的那几个 Handler，其余删除（startup 会兜底）
  *          3. 在 main.c 中使能对应外设中断（如 USART_ITConfig、TIM_ITConfig 等）
  ******************************************************************************
  */

#include "main.h"
#include "hk32f030m_it.h"

/******************************************************************************/
/*           Cortex-M0 内核异常处理（startup 已有弱定义死循环兜底，           */
/*           仅当你需要特殊处理时才定义，如 HardFault 记录出错现场）          */
/******************************************************************************/

/* NMI 不可屏蔽中断：一般保持默认（不定义即用 startup 死循环） */
/* void NMI_Handler(void)
{
  while (1) { }
} */

/* HardFault 硬错误：可在此打断点，或读取 SCB->HFSR / SCB->CFSR 定位出错原因 */
/* void HardFault_Handler(void)
{
  // 示例：读取错误状态寄存器（调试用，可打断点观察）
  // volatile uint32_t hfsr = SCB->HFSR;
  // volatile uint32_t cfsr = SCB->CFSR;
  while (1) { }
} */

/* SVC 系统服务调用：仅使用 RTOS 时需要 */
/* void SVC_Handler(void) { } */

/* PendSV：仅使用 RTOS 时需要 */
/* void PendSV_Handler(void) { } */

/* SysTick：使用 SysTick 中断定时（非轮询）时需要 */
/* void SysTick_Handler(void) { } */

/******************************************************************************/
/*                 HK32F030M 外设中断（按需实现，其余删掉）                    */
/*                 startup 已为下表全部外设中断提供弱定义死循环兜底           */
/******************************************************************************/

/* 窗口看门狗 WWDG */
/* void WWDG_IRQHandler(void) { } */

/* EXTI 外部中断（按键等）：KeyN_INT_EXTI_LINE 见 bsp_exti.h */
/* void EXTI0_IRQHandler(void) { }
   void EXTI1_IRQHandler(void) { }
   void EXTI2_IRQHandler(void) { }
   void EXTI3_IRQHandler(void) { }
   void EXTI4_IRQHandler(void) { }
   void EXTI5_IRQHandler(void) { }
   void EXTI6_IRQHandler(void) { }
   void EXTI7_IRQHandler(void) { }
   void EXTI11_IRQHandler(void) { }   // AWU 唤醒（例程 23 用） */

/* FLASH / RCC */
/* void FLASH_IRQHandler(void) { }
   void RCC_IRQHandler(void) { } */

/* TIM1 高级定时器 */
/* void TIM1_BRK_IRQHandler(void) { }
   void TIM1_UP_TRG_COM_IRQHandler(void) { }
   void TIM1_CC_IRQHandler(void) { } */

/* ADC */
/* void ADC1_IRQHandler(void) { } */

/* TIM2 / TIM6 */
/* void TIM2_IRQHandler(void) { }
   void TIM6_IRQHandler(void) { } */

/* I2C1 */
/* void I2C1_IRQHandler(void) { } */

/* SPI1 */
/* void SPI1_IRQHandler(void) { } */

/* USART1：若使用 SDK bsp_usart.c 的中断接收，请勿重复定义 USART1_IRQHandler，
   改为实现弱回调 USART1_RxCpltCallback（见 examples/08_usart_queue） */
/* void USART1_IRQHandler(void) { } */

/************************ (C) COPYRIGHT HK32F030M_SDK *****END OF FILE****/
