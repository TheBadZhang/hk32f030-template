/**
  ******************************************************************************
  * @file    bsp_mcooutput.c
  * @author  HK32F030M_SDK
  * @brief   RCC MCO 输出配置源码
  * @note    根据官方例程 "04 RCC-MCO输出" 移植
  *          在 HK32F030M 芯片上，任何 GPIO 都可以作为 MCO 引脚，这里选择 PD1
  ******************************************************************************
  */

#include "bsp_mcooutput.h"

/**
  * @brief  初始化 MCO 引脚 PD1
  * @param  无
  * @retval 无
  */
void MCO_GPIO_Config(void)
{
  GPIO_InitTypeDef GPIO_InitStructure;

  /* 开启 GPIOD 的时钟 */
  RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOD, ENABLE);

  /* 选择要控制的 GPIO 引脚 */
  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1;
  /* 设置引脚模式为复用推挽输出 */
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
  GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
  /* 设置引脚速率为 10MHz */
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_10MHz;
  /* 关闭施密特功能 */
  GPIO_InitStructure.GPIO_Schmit = GPIO_Schmit_Disable;
  /* 设置 IO 口上、下拉电阻：无拉 */
  GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;
  /* 调用库函数，初始化 GPIO */
  GPIO_Init(GPIOD, &GPIO_InitStructure);

  GPIO_PinAFConfig(GPIOD, GPIO_PinSource1, GPIO_AF_5);
}
