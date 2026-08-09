/**
  ******************************************************************************
  * @file    main.c
  * @author  HK32F030M_SDK
  * @brief   例程 09：USART1 指令控制 LED
  * @note    移植自官方例程 "09 USART1——USART1指令控制LED"
  *          原例程使用 getchar() 阻塞读取，本 SDK 使用串口中断接收 + 轮询
  *          读取环形队列（功能一致），发送 1~9 字符控制 RGB LED
  ******************************************************************************
  */

#include "main.h"
#include "bsp_usart.h"
#include "bsp_led.h"

static void Show_Message(void);

/**
  * @brief  主函数
  * @param  无
  * @retval 无
  */
int main(void)
{
  uint8_t ch;

  /* 初始化 RGB 彩灯 */
  LED_GPIO_Config();

  /* 初始化 USART 配置模式为 115200 8-N-1 */
  USART_Config();

  /* 打印指令输入提示信息 */
  Show_Message();

  while (1)
  {
    /* 轮询获取字符指令（中断接收存入环形队列） */
    if (Usart_RxAvailable() > 0)
    {
      Usart_RxRead(&ch, 1);
      printf("接收到字符：%c\n", ch);

      /* 根据字符指令控制 RGB 彩灯颜色 */
      switch (ch)
      {
        case '1':
          LED1_ON;
          break;
        case '2':
          LED2_ON;
          break;
        case '3':
          LED3_ON;
          break;
        case '4':
          LED1_OFF;
          break;
        case '5':
          LED2_OFF;
          break;
        case '6':
          LED3_OFF;
          break;
        case '7':
          LED1_TOGGLE;
          break;
        case '8':
          LED2_TOGGLE;
          break;
        case '9':
          LED3_TOGGLE;
          break;
        default:
          /* 如果不是指定指令字符，打印提示信息 */
          Show_Message();
          break;
      }
    }
  }
}

/**
  * @brief  打印指令输入提示信息
  * @param  无
  * @retval 无
  */
static void Show_Message(void)
{
  printf("\r\n   这是一个通过串口通信指令控制LED实验 \n");
  printf("使用  USART  参数为：%d 8-N-1 \n", DEBUG_USART_BAUDRATE);
  printf("开发板接到指令后控制LED状态，指令对应如下：\n");
  printf("   指令   ------    LED状态 \n");
  printf("     1    ------    LED1亮 \n");
  printf("     2    ------    LED2亮 \n");
  printf("     3    ------    LED3亮 \n");
  printf("     4    ------    LED1灭 \n");
  printf("     5    ------    LED2灭 \n");
  printf("     6    ------    LED3灭 \n");
  printf("     7    ------    LED1反转 \n");
  printf("     8    ------    LED2反转 \n");
  printf("     9    ------    LED3反转 \n");
}

#ifdef  USE_FULL_ASSERT
void assert_failed(char* file, uint32_t line)
{
  while (1)
  {
  }
}
#endif /* USE_FULL_ASSERT */
