/**
  ******************************************************************************
  * @file    bsp_key.c
  * @author  HK32F030M_SDK
  * @brief   按键板级支持包源码（扫描模式）
  ******************************************************************************
  */

#include "bsp_key.h"

/**
  * @brief  配置按键用到的 GPIO
  * @param  无
  * @retval 无
  */
void Key_GPIO_Config(void)
{
  GPIO_InitTypeDef GPIO_InitStructure;

  /* 开启按键端口时钟 */
  RCC_AHBPeriphClockCmd(KEY1_GPIO_CLK | KEY2_GPIO_CLK, ENABLE);

  /* 选择要控制的 GPIO 引脚 */
  GPIO_InitStructure.GPIO_Pin = KEY1_GPIO_PIN;
  /* 设置引脚模式为输入 */
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN;
  /* 设置引脚速率为 10MHz */
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_10MHz;
  /* 关闭施密特功能 */
  GPIO_InitStructure.GPIO_Schmit = GPIO_Schmit_Disable;
  /* 设置 IO 口上、下拉电阻：无拉 */
  GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;

  /* 调用库函数，初始化 GPIO */
  GPIO_Init(KEY1_GPIO_PORT, &GPIO_InitStructure);

  /* 选择按键 2 的引脚 */
  GPIO_InitStructure.GPIO_Pin = KEY2_GPIO_PIN;
  GPIO_Init(KEY2_GPIO_PORT, &GPIO_InitStructure);
}

/**
  * @brief  检测是否有按键按下（阻塞等待释放）
  * @param  GPIOx：GPIO 端口（GPIOA / GPIOB / GPIOC / GPIOD）
  * @param  GPIO_Pin：待读取的端口位
  * @retval KEY_ON（按下过）/ KEY_OFF（未按下）
  */
uint8_t Key_Scan(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin)
{
  /* 检测是否有按键按下 */
  if (GPIO_ReadInputDataBit(GPIOx, GPIO_Pin) == KEY_ON)
  {
    /* 等待按键释放 */
    while (GPIO_ReadInputDataBit(GPIOx, GPIO_Pin) == KEY_ON);
    return KEY_ON;
  }
  else
    return KEY_OFF;
}

/*********************************************END OF FILE**********************/
