/**
  ******************************************************************************
  * @file    bsp_led.c
  * @author  HK32F030M_SDK
  * @brief   LED 板级支持包源码
  ******************************************************************************
  */

#include "bsp_led.h"

/**
  * @brief  初始化 LED 使用的 GPIO
  * @param  无
  * @retval 无
  */
void LED_GPIO_Config(void)
{
  GPIO_InitTypeDef GPIO_InitStructure;

  /* 开启 LED 端口时钟 */
  RCC_AHBPeriphClockCmd(LED1_GPIO_CLK | LED2_GPIO_CLK | LED3_GPIO_CLK, ENABLE);

  /* 配置 LED1：推挽输出 */
  GPIO_InitStructure.GPIO_Pin   = LED1_GPIO_PIN;
  GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_OUT;
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_10MHz;
  GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
  GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_NOPULL;
  GPIO_Init(LED1_GPIO_PORT, &GPIO_InitStructure);

  /* 配置 LED2 */
  GPIO_InitStructure.GPIO_Pin   = LED2_GPIO_PIN;
  GPIO_Init(LED2_GPIO_PORT, &GPIO_InitStructure);

  /* 配置 LED3 */
  GPIO_InitStructure.GPIO_Pin   = LED3_GPIO_PIN;
  GPIO_Init(LED3_GPIO_PORT, &GPIO_InitStructure);

  /* 初始状态：全部熄灭（高电平） */
  LED1_OFF;
  LED2_OFF;
  LED3_OFF;
}

/*********************************************END OF FILE**********************/
