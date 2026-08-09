/**
  ******************************************************************************
  * @file    bsp_exti.c
  * @author  HK32F030M_SDK
  * @brief   I/O 线中断应用 BSP 源码（EXTI 按键中断）
  * @note    根据官方例程 "05 EXTI——外部中断" 提炼
  ******************************************************************************
  */

#include "bsp_exti.h"

/**
  * @brief  配置嵌套向量中断控制器 NVIC
  * @param  无
  * @retval 无
  */
static void NVIC_Configuration(void)
{
  NVIC_InitTypeDef NVIC_InitStructure;

  /* 配置中断源：按键1 */
  NVIC_InitStructure.NVIC_IRQChannel = KEY1_INT_EXTI_IRQ;
  /* 配置优先级 */
  NVIC_InitStructure.NVIC_IRQChannelPriority = 1;
  /* 使能中断通道 */
  NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
  NVIC_Init(&NVIC_InitStructure);

  /* 配置中断源：按键2，其他使用上面相关配置 */
  NVIC_InitStructure.NVIC_IRQChannel = KEY2_INT_EXTI_IRQ;
  NVIC_Init(&NVIC_InitStructure);
}

/**
  * @brief  配置 IO 为 EXTI 中断口，并设置中断优先级
  * @param  无
  * @retval 无
  */
void EXTI_Key_Config(void)
{
  GPIO_InitTypeDef GPIO_InitStructure;
  EXTI_InitTypeDef EXTI_InitStructure;

  /* 开启按键 GPIO 口的时钟 */
  RCC_APB2PeriphClockCmd(KEY1_INT_GPIO_CLK, ENABLE);
  /* 开启系统配置时钟 */
  RCC_APB2PeriphClockCmd(RCC_APB2Periph_SYSCFG, ENABLE);

  /* 配置 NVIC 中断 */
  NVIC_Configuration();

  /*--------------------------KEY1 配置-----------------------------*/
  /* 选择按键用到的 GPIO */
  GPIO_InitStructure.GPIO_Pin = KEY1_INT_GPIO_PIN;
  /* 配置为浮空输入 */
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN;
  /* 配上下拉电阻：无拉，因为有外部上拉电阻 */
  GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;
  /* 配置 IO 速率 */
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_10MHz;
  GPIO_Init(KEY1_INT_GPIO_PORT, &GPIO_InitStructure);

  /* 选择 EXTI 的信号源 */
  SYSCFG_EXTILineConfig(KEY1_INT_EXTI_PORTSOURCE, KEY1_INT_EXTI_PINSOURCE);
  EXTI_InitStructure.EXTI_Line = KEY1_INT_EXTI_LINE;
  /* EXTI 为中断模式 */
  EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt;
  /* 下降沿中断 */
  EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Falling;
  /* 使能中断 */
  EXTI_InitStructure.EXTI_LineCmd = ENABLE;
  EXTI_Init(&EXTI_InitStructure);

  /*--------------------------KEY2 配置-----------------------------*/
  /* 选择按键用到的 GPIO */
  GPIO_InitStructure.GPIO_Pin = KEY2_INT_GPIO_PIN;
  /* 配置为浮空输入 */
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN;
  GPIO_Init(KEY2_INT_GPIO_PORT, &GPIO_InitStructure);

  /* 选择 EXTI 的信号源 */
  SYSCFG_EXTILineConfig(KEY2_INT_EXTI_PORTSOURCE, KEY2_INT_EXTI_PINSOURCE);
  EXTI_InitStructure.EXTI_Line = KEY2_INT_EXTI_LINE;
  /* EXTI 为中断模式 */
  EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt;
  /* 下降沿中断 */
  EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Falling;
  /* 使能中断 */
  EXTI_InitStructure.EXTI_LineCmd = ENABLE;
  EXTI_Init(&EXTI_InitStructure);
}

/*********************************************END OF FILE**********************/
