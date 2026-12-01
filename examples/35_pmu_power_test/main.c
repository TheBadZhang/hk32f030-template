/**
  ******************************************************************************
  * @file    main.c
  * @author  HK32F030M_SDK
  * @brief   例程 35：PMU 低功耗测试（Sleep 模式 + SysTick 唤醒）
  * @note    移植自原厂 app_hk32-master/app_hk32f030m/project/3 PMU and
  *          PowerConsumption Test/LowPowerMode/"1_SleepMode_WakeupBySystemTicker"。
  *          - 原厂工程：PC7 为 LED，PC3 输出 MCO(SYSCLK/2)；SysTick 配置为 10Hz，
  *            进入 Sleep 模式后由 SysTick 中断唤醒；串口收到 'E' 时重新装载
  *            SysTick 并再次进入 Sleep。
  *          - 原厂 usart.c/usart.h 已替换为 SDK 的 bsp_usart.c/h：
  *            原厂 USART_Configurature() 对应 SDK 的 USART_Config()；
  *            原厂在 USART1_IRQHandler 内读取 RDR 并回显，SDK bsp_usart.c 已提供
  *            强符号 USART1_IRQHandler，这里改用其弱回调 USART1_RxCpltCallback()
  *            完成"接收 + 回显"的等价逻辑（应用层禁止再定义 USART1_IRQHandler）。
  *          - printf 走 SDK 的 mpaland printf + bsp_debug.c 的 _putchar
  *            （RTT 通道 0 + USART1）。
  ******************************************************************************
  */

#include "main.h"
#include "bsp_usart.h"
#include "mcu.h"

static void ledGpioInit(void);
static void ledGpioToggle(void);
static void led_off(void);
static void led_on(void);

/* 原厂遗留变量：本移植按变量名的原始意图把它用作 SysTick 唤醒标志
   （原厂 main.c 中该变量定义后未使用，详见 NOTES.md "与上游差异" 一节） */
volatile uint8_t sysTickIntFlag = 0;

/* 串口最近一次收到的字符（原厂在 USART1_IRQHandler 中直接写入该全局变量） */
char dataGet;

/**
  * @brief  串口接收完成回调
  * @param  byte：接收到的字节
  * @note   SDK bsp_usart.c 中的 USART1_RxCpltCallback() 为弱定义，本文件提供强定义，
  *         等价替代原厂 usart.c 的 USART1_IRQHandler：保存字符并回显。
  */
void USART1_RxCpltCallback(uint8_t byte)
{
  dataGet = (char)byte;
  /* 原厂在中断中回显接收到的字符 */
  bsp_uart_putc(byte);
}

/**
  * @brief  主函数
  * @param  无
  * @retval 无
  */
int main(void)
{
  ledGpioInit();

  /* 原厂 USART_Configurature() -> SDK bsp_usart 的 USART_Config() */
  USART_Config();

  /* SysTick 配置为 10Hz（每 100ms 一次中断） */
  Systick_Init();

  printf("\r\nMainloop--\r\n");
  printf("PMU LowPowerMode Test: 1_SleepMode_WakeupBySystemTicker\r\n");
  printf("SYSCLK = %u Hz, SysTick = 10Hz, MCO(PC3) = SYSCLK/2\r\n",
         (unsigned int)SYSCLK_FREQ);
  printf("LED(PC7) toggles every 100ms after wakeup by SysTick;\r\n");
  printf("send 'E' to reload SysTick and enter Sleep mode once.\r\n");

  /* PC3 输出 MCO（原厂 mcu.c 的 MCO_Configurature） */
  MCO_Configurature();

  /* 原厂：初始化完成后立即进入 Sleep，由 SysTick 中断唤醒 */
  PWR_EnterSleepMode(PWR_Entry_WFI);

  while (1)
  {
    if (dataGet == 'E')
    {
      dataGet = 0;
      led_off();
      /* 重新装载 SysTick 计数（10Hz）后再次进入 Sleep，等待 SysTick 唤醒 */
      SysTick->LOAD = (uint32_t)((SYSCLK_FREQ / 10U) - 1UL);
      SysTick->VAL  = 0UL;
      PWR_EnterSleepMode(PWR_Entry_WFI);
    }
    else
    {
      /* 每 100ms 被 SysTick 唤醒一次：翻转 LED 后再次进入 Sleep。
         （原厂主循环在 else 分支中不睡眠，唤醒后会全速翻转 LED；
         本移植补上"等待下一次 SysTick 再睡"的逻辑，使现象符合
         例程名称"由 SystemTicker 周期唤醒"的预期，见 NOTES.md） */
      sysTickIntFlag = 0;
      ledGpioToggle();
      while (sysTickIntFlag == 0)
      {
        PWR_EnterSleepMode(PWR_Entry_WFI);
      }
    }
  }
}

/**
  * @brief  LED GPIO 初始化（PC7 推挽输出）
  * @note   保持原厂实现
  */
static void ledGpioInit(void)
{
  GPIO_InitTypeDef m_gpio;

  RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOC, ENABLE);

  m_gpio.GPIO_Mode  = GPIO_Mode_OUT;
  m_gpio.GPIO_OType = GPIO_OType_PP;
  m_gpio.GPIO_Pin   = GPIO_Pin_7;
  m_gpio.GPIO_PuPd  = GPIO_PuPd_NOPULL;
  m_gpio.GPIO_Speed = GPIO_Speed_10MHz;
  GPIO_Init(GPIOC, &m_gpio);
}

/**
  * @brief  翻转 LED（PC7）
  * @note   保持原厂实现（直接操作 ODR）
  */
static void ledGpioToggle(void)
{
  GPIOC->ODR ^= GPIO_Pin_7;
}

/**
  * @brief  熄灭 LED（PC7 输出高电平）
  * @note   保持原厂实现
  */
static void led_off(void)
{
  GPIO_SetBits(GPIOC, GPIO_Pin_7);
}

/**
  * @brief  点亮 LED（PC7 输出低电平）
  * @note   保持原厂实现；本移植主循环未使用，保留以对照原厂源码
  */
static void led_on(void)
{
  GPIO_ResetBits(GPIOC, GPIO_Pin_7);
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
