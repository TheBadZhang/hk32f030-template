/**
  ******************************************************************************
  * @file    main.c
  * @author  HK32F030M_SDK
  * @brief   例程 21：PWR 睡眠模式，外部中断唤醒
  * @note    移植自官方例程 "21 PWR——电源管理：睡眠模式，外部中断唤醒"
  *          LED1 正常运行，LED2 睡眠状态，LED3 刚被唤醒
  ******************************************************************************
  */

#include "main.h"
#include "bsp_led.h"
#include "bsp_usart.h"
#include "bsp_exti.h"

static void Delay(__IO uint32_t nCount);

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

  /* 初始化按键为中断模式，按下中断后会进入中断服务函数 */
  EXTI_Key_Config();

  printf("\r\n 欢迎使用HK32F030M开发板 \r\n");
  printf("\r\n HK32F030M 睡眠模式例程 \r\n ");

  printf("\r\n 实验说明:\r\n");
  printf("\r\n 1.本程序中，LED1表示MCU正常运行，LED2表示睡眠状态，LED3表示刚从睡眠状态被唤醒\r\n");
  printf("\r\n 2.程序运行一段时间后自动进入睡眠状态，在睡眠状态下，可使用KEY1或KEY2唤醒\r\n");
  printf("\r\n 3.本实验执行这样一个循环：\r\n ------》LED1亮(正常运行)->LED2亮灯(睡眠模式)->按KEY1或KEY2唤醒->LED3亮(刚被唤醒)-----》\r\n");
  printf("\r\n 4.在睡眠状态下，DAP下载器无法给HK32下载程序，\r\n 可按KEY1、KEY2唤醒后下载，\r\n 或按复位键使芯片处于复位状态，然后在电脑上点击下载按钮，再释放复位按键，即可下载\r\n");

  while (1)
  {
    /* 执行任务 */
    printf("\r\n HK32正常运行，LED1亮\r\n");
    LED1_ON;
    Delay(0xFFFFF);

    /* 任务执行完毕，进入睡眠降低功耗 */
    printf("\r\n 进入睡眠模式，按KEY1或KEY2按键可唤醒\r\n");
    LED2_ON;
    /* 进入睡眠模式（WFI 指令进入睡眠） */
    __WFI();

    /* 等待中断唤醒 K1 或 K2 按键中断 */
    /* 被唤醒，LED3 灯指示 */
    Delay(0xFFFFF);
    LED3_OFF;

    printf("\r\n 已退出睡眠模式\r\n");
  }
}

static void Delay(__IO uint32_t nCount)  /* 简单的延时函数 */
{
  for (; nCount != 0; nCount--);
}

#ifdef  USE_FULL_ASSERT
void assert_failed(char* file, uint32_t line)
{
  while (1)
  {
  }
}
#endif /* USE_FULL_ASSERT */
