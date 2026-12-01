/**
  ******************************************************************************
  * @file    main.c
  * @author  HK32F030M_SDK
  * @brief   例程 34：时钟测试（LSI RC 振荡器作为系统时钟）
  * @note    移植自原厂 app_hk32-master/app_hk32f030m/project/2 Clock Test/
  *          "2 LSI 114Khz RC oscillator test"。
  *          - 原厂工程通过修改 system_hk32f0301m.c 中的编译宏，在启动阶段把 SYSCLK
  *            切换到 LSI，并在 PC4(MCO) 输出 SYSCLK、PC7 输出 LED、PC3 作为与 MCO
  *            相邻的另一路输出，用示波器观察 LSI 频率以及两路 MCO 是否互相干扰。
  *          - 本 SDK 的 system_hk32f030m.c 由 SDK 统一编译、所有例程共享，例程不能
  *            修改其编译宏，因此本移植在 main() 中"运行时"把 SYSCLK 切换到 LSI
  *            （见 SystemClock_Config_LSI），效果等价。
  *          - 原厂 uart.c/uart.h 已替换为 SDK 的 bsp_usart.c/h；printf 走 SDK 的
  *            mpaland printf + bsp_debug.c 的 _putchar（RTT 通道 0 + USART1）。
  *          - 原厂 inc/hk32f030m_conf.h 中 LSI_VALUE=114000，SDK
  *            sdk/include/hk32f030m_conf.h 中 LSI_VALUE=128000：本移植不 include
  *            原厂 conf，所有时钟计算统一使用 SDK 值，差异见下方宏与 NOTES.md。
  ******************************************************************************
  */

#include "main.h"
#include "bsp_usart.h"
#include "bsp_debug.h"
#include "bsp_delay.h"

/* ============================ 时钟计算差异说明 ============================ */
/* 原厂工程 inc/hk32f030m_conf.h 定义 LSI_VALUE = 114000 Hz（早期批次标称值），
   本 SDK 的 sdk/include/hk32f030m_conf.h 定义 LSI_VALUE = 128000 Hz。
   本移植不 include 原厂 conf（避免覆盖 SDK 配置），因此：
   - RCC_GetClocksFreq() / SystemCoreClockUpdate() 一律按 SDK 的 128000 Hz 计算；
   - 原厂的 114000 只做打印对照，不参与任何频率、延时、波特率计算。             */
#define CLOCK_TEST_LSI_VALUE_UPSTREAM   (114000UL)

/**
  * @brief  MCO 时钟输出 GPIO 配置（PC4，AF5 = MCO）
  * @note   保持原厂实现
  */
static void Gpio_MCO_Config(void)
{
  GPIO_InitTypeDef GPIO_InitStructure;

  /* 开启 GPIOC 时钟 */
  RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOC, ENABLE);

  GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_4;
  GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF;
  GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
  GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_NOPULL;
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_10MHz;
  GPIO_Init(GPIOC, &GPIO_InitStructure);
  GPIO_PinAFConfig(GPIOC, GPIO_PinSource4, GPIO_AF_5);
}

/**
  * @brief  LED 与相邻 MCO 输出 GPIO 配置（PC7 = LED，PC3 = MCO 另一路）
  * @note   保持原厂实现；原厂在 PC7 输出模式下也调用了 GPIO_PinAFConfig(PC7, AF5)，
  *         输出模式下 AFR 不生效，这里不保留该调用（无功能影响）
  */
static void Gpio_Config(void)
{
  GPIO_InitTypeDef GPIO_InitStructure;

  /* 开启 GPIOC 时钟 */
  RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOC, ENABLE);

  /* PC7：LED 推挽输出 */
  GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_7;
  GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_OUT;
  GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
  GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_NOPULL;
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_10MHz;
  GPIO_Init(GPIOC, &GPIO_InitStructure);

  /* PC3：与 MCO(PC4) 相邻的另一路 MCO 输出，用于观察两路输出是否互相干扰 */
  GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_3;
  GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF;
  GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
  GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_NOPULL;
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_10MHz;
  GPIO_Init(GPIOC, &GPIO_InitStructure);
  GPIO_PinAFConfig(GPIOC, GPIO_PinSource3, GPIO_AF_5);
}

/**
  * @brief  运行时把 SYSCLK 切换为 LSI
  * @note   等价于原厂在 system_hk32f0301m.c 中把 SYSCLK_SOURCE 配成 LSI 的启动效果。
  *         注意状态位 RCC_CFGR_SWS_LSI = 0x0C，而时钟源选择值
  *         RCC_SYSCLKSource_LSI = RCC_CFGR_SW_LSI = 0x03，二者不能混用
  *         （RCC_GetSYSCLKSource() 返回的是 SWS 状态位 0x0C）。
  *         原厂 SetSysClockToLSI() 还会把 FLASH 等待周期降到 0；运行态切换时当前
  *         等待周期（HSI 32MHz 下为 2）对更慢的 LSI 仍然安全，故不改 FLASH->ACR。
  */
static void SystemClock_Config_LSI(void)
{
  /* 1. 打开 LSI 并等待稳定 */
  RCC_LSICmd(ENABLE);
  while (RCC_GetFlagStatus(RCC_FLAG_LSIRDY) == RESET)
  {
  }

  /* 2. 切换 SYSCLK 到 LSI */
  RCC_SYSCLKConfig(RCC_SYSCLKSource_LSI);

  /* 3. 等待时钟切换完成（SWS = LSI） */
  while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_LSI)
  {
  }

  /* 4. 按新的 SYSCLK 更新全局 SystemCoreClock（SDK 按 LSI_VALUE=128000 计算） */
  SystemCoreClockUpdate();
}

/**
  * @brief  主函数
  * @param  无
  * @retval 无
  */
int main(void)
{
  uint32_t i, j;

  /* 配置串口为：115200 8-N-1（此时 SYSCLK 仍为 HSI 32MHz） */
  USART_Config();

  /* SysTick 1ms 时基，供 delay_ms() 使用（bsp_delay.c） */
  delay_init();

  printf("\r\nMainloop--\r\n");
  printf("Clock Test: LSI RC oscillator (upstream: 2 LSI 114Khz RC oscillator test)\r\n");
  printf("LSI_VALUE: SDK conf = %u Hz, upstream conf = %u Hz\r\n",
         (unsigned int)LSI_VALUE, (unsigned int)CLOCK_TEST_LSI_VALUE_UPSTREAM);
  printf("Upstream switched SYSCLK to LSI at startup (system file macro);\r\n");
  printf("this port switches SYSCLK to LSI at runtime in main().\r\n");
  printf("After switch: MCO(PC4)/MCO(PC3) output SYSCLK, LED toggles on PC7,\r\n");
  printf("UART baud derived from old BRR will deviate from 115200.\r\n");

  /* 留时间让串口把上面的提示发送完（切换后串口波特率会偏差，不再输出日志） */
  delay_ms(10);

  Gpio_MCO_Config();
  Gpio_Config();

  /* 运行时切换系统时钟到 LSI */
  SystemClock_Config_LSI();

  /* MCO 选择 SYSCLK 输出：
     原厂代码此处为 RCC_MCOPrescaler_1，而文件头注释写的是"128 分频输出"，
     二者不一致；本移植保持原厂代码行为（1 分频）。如需 128 分频示波观察，
     把参数改为 RCC_MCOPrescaler_128 即可，详见 NOTES.md。 */
  RCC_MCOConfig(RCC_MCOSource_SYSCLK, RCC_MCOPrescaler_1);

  while (1)
  {
    /* 原厂用空循环做软件延时，使 LED 以约 1s 周期闪烁；
       这里保留同样循环次数并加入 __NOP()，防止编译器在优化时删除空循环
       （SYSCLK 已降为约 128kHz，循环时间相应变长） */
    for (i = 0; i < 10; i++)
    {
      for (j = 0; j < 0x0fff; j++)
      {
        __NOP();
      }
    }
    GPIO_Toggle(GPIOC, GPIO_Pin_7);
  }
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(char* file, uint32_t line)
{
  /* User can add his own implementation to report the file name and line number */
  (void)file;
  (void)line;
  while (1)
  {
  }
}
#endif /* USE_FULL_ASSERT */

/************************ (C) COPYRIGHT HK32F030M_SDK *****END OF FILE****/
