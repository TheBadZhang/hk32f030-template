/**
  ******************************************************************************
  * @file    main.c
  * @author  HK32F030M_SDK
  * @brief   例程 33：复位测试（软件复位）
  * @note    移植自原厂例程 "1 Reset Test / 1.2 Software Reset Test"
  *          - 上电后打印本次复位原因（读 RCC_CSR 复位标志），然后清除标志
  *          - 主循环每约 1s 通过 NVIC_SystemReset() 触发一次软件复位，
  *            复位后重新进入 main，再次打印复位原因
  *          - 原厂 uart.c/uart.h 已替换为 SDK 的 bsp_usart.c/bsp_usart.h；
  *            printf 走 SDK 的 mpaland printf + bsp_debug.c 的 _putchar 输出
  *            （RTT 通道 0 + USART1）
  ******************************************************************************
  */

#include "main.h"
#include "bsp_usart.h"
#include "bsp_delay.h"

/**
  * @brief  打印并清除本次复位原因
  * @note   判断顺序保持原厂：上电复位 -> 软件复位 -> 其它复位
  *         （原厂 1.2 代码忘记调用 RCC_ClearFlag()，导致上电复位标志一直保留，
  *         软件复位后会被误判为"上电复位"；本移植在打印后补充清除动作，
  *         详见 NOTES.md "与 SDK BSP 的差异" 一节）
  */
void Reset_Init(void)
{
  if (RCC_GetFlagStatus(RCC_FLAG_PORRST) != RESET)
  {
    printf("SystemRest by power on reset ,Rcc_csr :0x%08X\r\n", RCC->CSR);
  }
  else if (RCC_GetFlagStatus(RCC_FLAG_SFTRST) != RESET)
  {
    printf("SystemRest by softReset ,Rcc_csr:0x%08X\r\n", RCC->CSR);
  }
  else
  {
    printf("SystemRest by other Reset ,Rcc_csr:0x%08X\r\n", RCC->CSR);
  }

  /* 清除复位标志，避免下一次复位原因误判 */
  RCC_ClearFlag();
}

/**
  * @brief  触发软件复位
  * @note   函数名保留原厂拼写（SoftWare_RestConfig），便于与原厂源码对照
  */
void SoftWare_RestConfig(void)
{
  printf("\r\nSoftware reset now ...\r\n");

  /* 留一点时间让串口把提示信息发送完毕（原厂用嵌套忙等循环，这里用 SysTick 延时） */
  delay_ms(10);

  /* Cortex-M0 内核软件复位：写 AIRCR.SYSRESETREQ，等效于原厂复位测试 */
  NVIC_SystemReset();
}

/**
  * @brief  主函数
  * @param  无
  * @retval 无
  */
int main(void)
{
  /* 配置串口为：115200 8-N-1 */
  USART_Config();

  /* SysTick 1ms 时基，供 delay_ms() 使用（bsp_delay.c） */
  delay_init();

  /* 打印本次复位原因，并清除复位标志 */
  Reset_Init();

  printf("\r\nMainloop--\r\nSoftware Reset Test\r\n");

  while (1)
  {
    /* 复位周期约 1s（原厂为嵌套忙等循环，时长取决于主频；这里改用 SysTick 延时） */
    delay_ms(1000);

    /* 触发软件复位：复位后重新执行 main，再次打印复位原因 */
    SoftWare_RestConfig();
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
