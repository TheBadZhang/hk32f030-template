@*******************************************************************************
@* @file     startup_hk32f030m.s
@* @brief    HK32F030M 系列 Cortex-M0 启动文件（GNU as 语法，arm-none-eabi-gcc 使用）
@* @note     根据官方 KEIL_Startup_hk32f030m.s 移植：
@*           - 设置初始 SP
@*           - 设置初始 PC = Reset_Handler
@*           - 建立中断向量表
@*           - 调用 SystemInit
@*           复位后处理器处于线程模式、特权级、主栈。
@*******************************************************************************

  .syntax unified
  .cpu cortex-m0
  .fpu softvfp
  .thumb

.global  g_pfnVectors
.global  Default_Handler

@*******************************************************************************
@ Reset Handler：系统复位后执行的入口
@*******************************************************************************
  .section  .text.Reset_Handler
  .weak  Reset_Handler
  .type  Reset_Handler, %function
Reset_Handler:
  ldr   r0, =_estack           /* 设置栈指针 */
  mov   sp, r0

/* 调用系统时钟初始化函数 SystemInit */
  bl  SystemInit

LoopForever:
  b LoopForever

.size  Reset_Handler, .-Reset_Handler

@*******************************************************************************
@ 默认异常处理：未使用的中断统一陷入死循环，便于调试
@*******************************************************************************
  .section  .text.Default_Handler,"ax",%progbits
Default_Handler:
Infinite_Loop:
  b  Infinite_Loop
  .size  Default_Handler, .-Default_Handler

@*******************************************************************************
@ 中断向量表（与 KEIL 启动文件一一对应）
@ 前 16 项为 Cortex-M0 内核异常，后 32 项为 HK32F030M 外设中断（0~31）
@*******************************************************************************
  .section  .isr_vector,"a",%progbits
  .type  g_pfnVectors, %object
  .size  g_pfnVectors, .-g_pfnVectors

g_pfnVectors:
  .word  _estack
  .word  Reset_Handler
  .word  NMI_Handler
  .word  HardFault_Handler
  .word  0
  .word  0
  .word  0
  .word  0
  .word  0
  .word  0
  .word  0
  .word  SVC_Handler
  .word  0
  .word  0
  .word  PendSV_Handler
  .word  SysTick_Handler

  /* External Interrupts */
  .word  WWDG_IRQHandler            /* 0:  Window WatchDog                 */
  .word  0                          /* 1:  Reserved                         */
  .word  EXTI11_IRQHandler          /* 2:  EXTI Line 11 (AWU_WKP)           */
  .word  FLASH_IRQHandler           /* 3:  FLASH                            */
  .word  RCC_IRQHandler             /* 4:  RCC                              */
  .word  EXTI0_IRQHandler           /* 5:  EXTI Line 0                      */
  .word  EXTI1_IRQHandler           /* 6:  EXTI Line 1                      */
  .word  EXTI2_IRQHandler           /* 7:  EXTI Line 2                      */
  .word  EXTI3_IRQHandler           /* 8:  EXTI Line 3                      */
  .word  EXTI4_IRQHandler           /* 9:  EXTI Line 4                      */
  .word  EXTI5_IRQHandler           /* 10: EXTI Line 5                      */
  .word  TIM1_BRK_IRQHandler        /* 11: TIM1 break                       */
  .word  ADC1_IRQHandler            /* 12: ADC1 (combined with EXTI line 8) */
  .word  TIM1_UP_TRG_COM_IRQHandler /* 13: TIM1 Update/Trigger/Commutation  */
  .word  TIM1_CC_IRQHandler         /* 14: TIM1 Capture Compare             */
  .word  TIM2_IRQHandler            /* 15: TIM2                             */
  .word  0                          /* 16: Reserved                         */
  .word  TIM6_IRQHandler            /* 17: TIM6                             */
  .word  0                          /* 18: Reserved                         */
  .word  0                          /* 19: Reserved                         */
  .word  0                          /* 20: Reserved                         */
  .word  EXTI6_IRQHandler           /* 21: EXTI Line 6                      */
  .word  EXTI7_IRQHandler           /* 22: EXTI Line 7                      */
  .word  I2C1_IRQHandler            /* 23: I2C1 (combined with EXTI line 10)*/
  .word  0                          /* 24: Reserved                         */
  .word  SPI1_IRQHandler            /* 25: SPI1                             */
  .word  0                          /* 26: Reserved                         */
  .word  USART1_IRQHandler          /* 27: USART1 (combined with EXTI line 9)*/
  .word  0                          /* 28: Reserved                         */
  .word  0                          /* 29: Reserved                         */
  .word  0                          /* 30: Reserved                         */
  .word  0                          /* 31: Reserved                         */

@*******************************************************************************
@ 内核异常弱定义处理函数（可被用户强符号覆盖）
@*******************************************************************************
  .section  .text.NMI_Handler
  .weak  NMI_Handler
  .type  NMI_Handler, %function
NMI_Handler:
  b  Default_Handler
  .size  NMI_Handler, .-NMI_Handler

  .section  .text.HardFault_Handler
  .weak  HardFault_Handler
  .type  HardFault_Handler, %function
HardFault_Handler:
  b  Default_Handler
  .size  HardFault_Handler, .-HardFault_Handler

  .section  .text.SVC_Handler
  .weak  SVC_Handler
  .type  SVC_Handler, %function
SVC_Handler:
  b  Default_Handler
  .size  SVC_Handler, .-SVC_Handler

  .section  .text.PendSV_Handler
  .weak  PendSV_Handler
  .type  PendSV_Handler, %function
PendSV_Handler:
  b  Default_Handler
  .size  PendSV_Handler, .-PendSV_Handler

@*******************************************************************************
@ SysTick_Handler：不在此提供汇编弱定义（避免死循环版本覆盖 C weak 实现）
@   由 sdk/bsp/bsp_delay.c 提供 weak C 版本（内部调用 hal_tick_inc 毫秒计数）
@   应用/例程可自定义强符号覆盖（如例程 06_systick）
@   注意：GNU ld 对多个 weak 符号按目标文件链接顺序取第一个（startup.o 在前），
@         若此处保留汇编 weak（跳 Default_Handler 死循环），C weak 将被覆盖
@*******************************************************************************

@*******************************************************************************
@ 外设中断弱定义处理函数（可被用户强符号覆盖）
@*******************************************************************************
  .macro  def_irq_handler  handler_name
  .section  .text.\handler_name
  .weak  \handler_name
  .type  \handler_name, %function
\handler_name:
  b  Default_Handler
  .size  \handler_name, .-\handler_name
  .endm

  def_irq_handler  WWDG_IRQHandler
  def_irq_handler  EXTI11_IRQHandler
  def_irq_handler  FLASH_IRQHandler
  def_irq_handler  RCC_IRQHandler
  def_irq_handler  EXTI0_IRQHandler
  def_irq_handler  EXTI1_IRQHandler
  def_irq_handler  EXTI2_IRQHandler
  def_irq_handler  EXTI3_IRQHandler
  def_irq_handler  EXTI4_IRQHandler
  def_irq_handler  EXTI5_IRQHandler
  def_irq_handler  TIM1_BRK_IRQHandler
  def_irq_handler  ADC1_IRQHandler
  def_irq_handler  TIM1_UP_TRG_COM_IRQHandler
  def_irq_handler  TIM1_CC_IRQHandler
  def_irq_handler  TIM2_IRQHandler
  def_irq_handler  TIM6_IRQHandler
  def_irq_handler  EXTI6_IRQHandler
  def_irq_handler  EXTI7_IRQHandler
  def_irq_handler  I2C1_IRQHandler
  def_irq_handler  SPI1_IRQHandler
  def_irq_handler  USART1_IRQHandler

@*******************************************************************************
@ 结束
@*******************************************************************************
  .end
