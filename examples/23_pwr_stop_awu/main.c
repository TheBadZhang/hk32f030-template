/**
  ******************************************************************************
  * @file    main.c
  * @author  HK32F030M_SDK
  * @brief   例程 23：PWR 停止模式，自动唤醒定时器（AWU）唤醒
  * @note    移植自官方例程 "23 PWR——电源管理：停止模式，自动唤醒定时器（AWU）唤醒"
  ******************************************************************************
  */

#include "main.h"
#include "bsp_led.h"
#include "bsp_usart.h"

static void Delay(__IO uint32_t nCount);
static void AWU_EXTI_NVIC_Config(void);
static void AWU_Config(void);

/**
  * @brief  主函数
  * @param  无
  * @retval 无
  */
int main(void)
{
  /* LED 端口初始化 */
  LED_GPIO_Config();

  /* 初始化 USART1 */
  USART_Config();

  /* 使能 PWR 时钟，不使能 PWR 的话，进入 STOP 模式后是无法通过外部中断唤醒的 */
  RCC_APB1PeriphClockCmd(RCC_APB1Periph_PWR, ENABLE);

  printf("\r\n 欢迎使用HK32F030M开发板 \r\n");
  printf("\r\n HK32F030M 停机模式例程 \r\n ");

  printf("\r\n 实验说明:\r\n");
  printf("\r\n 1.本程序中，LED1表示MCU正常运行，LED2表示停机状态，LED3表示刚从停机状态被唤醒\r\n");
  printf("\r\n 2.程序运行一段时间后自动进入停机状态，在停机状态下，AWU会在2秒后自动唤醒MCU\r\n");
  printf("\r\n 3.本实验执行这样一个循环：\r\n ------》LED1亮(正常运行)->LED2亮灯(停机模式)->按KEY1或KEY2唤醒->LED3亮(刚被唤醒)-----》\r\n");
  printf("\r\n 4.在停机状态下，DAP下载器无法给HK32下载程序，\r\n AWU唤醒后下载，\r\n 或按复位键使芯片处于复位状态，然后在电脑上点击下载按钮，再释放复位按键，即可下载\r\n");

  /* 设置 AWU */
  AWU_Config();

  while (1)
  {
    /* 执行任务 */
    printf("\r\n HK32正常运行，LED1亮\r\n");
    LED1_ON;
    Delay(0xFFFFF);

    /* 任务执行完毕，进入睡眠降低功耗 */
    printf("\r\n 进入停机模式，自动唤醒定时器2秒后自动唤醒MCU \r\n");

    /* 使用 LED2 指示，进入睡眠状态 */
    LED2_ON;

    /* 进入停止模式，设置电压调节器为低功耗模式，等待中断唤醒 */
    PWR_EnterStopMode(PWR_Regulator_LowPower, PWR_Entry_WFI);

    /* 被唤醒，中断中点亮 LED3 指示唤醒状态 */
    Delay(0xFFFFF);
    LED3_OFF;

    printf("\r\n 已退出停机模式\r\n");
  }
}

/* 简单的延时函数 */
static void Delay(__IO uint32_t nCount)
{
  for (; nCount != 0; nCount--);
}

/**
  * @brief  AWU EXTI 中断配置（EXTI Line11）
  * @param  无
  * @retval 无
  */
static void AWU_EXTI_NVIC_Config(void)
{
  EXTI_InitTypeDef EXTI_InitStructure;

  /* 使能系统配置时钟 */
  RCC_APB2PeriphClockCmd(RCC_APB2Periph_SYSCFG, ENABLE);

  /* EXTI line11 配置 */
  EXTI_InitStructure.EXTI_Line = EXTI_Line11;
  EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt;
  EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising;
  EXTI_InitStructure.EXTI_LineCmd = ENABLE;
  EXTI_Init(&EXTI_InitStructure);
  EXTI_ClearITPendingBit(EXTI_Line11);

  /* 设置中断优先级 */
  NVIC_SetPriority(EXTI11_IRQn, 2);
  /* 使能中断 */
  NVIC_EnableIRQ(EXTI11_IRQn);
}

/**
  * @brief  AWU 配置
  * @param  无
  * @retval 无
  */
static void AWU_Config(void)
{
  /* 使能 AWU 时钟 */
  RCC_APB1PeriphClockCmd(RCC_APB1Periph_AWU, ENABLE);

  /* 等待内部低速时钟就绪 */
  if (RCC_GetFlagStatus(RCC_FLAG_LSIRDY) == RESET)
  {
    RCC_LSICmd(ENABLE);
    while (RCC_GetFlagStatus(RCC_FLAG_LSIRDY) == RESET);
  }

  /* 设置 AWU 的时钟分频 */
  AWU_CLKConfig(AWU_CLK_LSI128);

  /* 设置 AWU 中断 */
  AWU_EXTI_NVIC_Config();

  /* 设置 AWU 计数器值 */
  while (ERROR == AWU_TimerCounterAndStart(114000));    /* 约 1 秒时间 */
}

#ifdef  USE_FULL_ASSERT
void assert_failed(char* file, uint32_t line)
{
  while (1)
  {
  }
}
#endif /* USE_FULL_ASSERT */
