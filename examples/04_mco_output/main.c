/**
  ******************************************************************************
  * @file    main.c
  * @author  HK32F030M_SDK
  * @brief   例程 04：RCC MCO 输出
  * @note    移植自官方例程 "04 RCC-MCO输出"
  *          配置 MCO 引脚 PD1 对外提供时钟，用示波器即可在 PD1 测量到时钟信号
  *          MCO 时钟来源可以是：PLLCLK/2, HSI, HSE, SYSCLK
  ******************************************************************************
  */

#include "main.h"
#include "bsp_mcooutput.h"

/**
  * @brief  主函数
  * @param  无
  * @retval 无
  */
int main(void)
{
  /* 程序来到 main 函数之前，启动文件已调用 SystemInit() 将系统时钟初始化为 32MHz */

  /* MCO 引脚初始化，使用 PD1 引脚 */
  MCO_GPIO_Config();

  /* 设置 MCO 引脚输出时钟，用示波器即可在 PD1 测量到输出的时钟信号 */
  /* MCO 引脚输出可以是 LSI, HSI, SYSCLK */
  RCC_MCOConfig(RCC_MCOSource_HSI, RCC_MCOPrescaler_4);         /* 8M  */
  /* RCC_MCOConfig(RCC_MCOSource_SYSCLK, RCC_MCOPrescaler_8);  * 4M  */

  /* RCC_LSICmd(ENABLE);    // LSI 默认是关闭的，所以要先打开 */
  /* RCC_MCOConfig(RCC_MCOSource_LSI, RCC_MCOPrescaler_1);     * 114kHz */

  while (1)
  {
  }
}

#ifdef  USE_FULL_ASSERT
void assert_failed(char* file, uint32_t line)
{
  while (1)
  {
  }
}
#endif /* USE_FULL_ASSERT */
