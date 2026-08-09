/**
  ******************************************************************************
  * @file    main.c
  * @author  HK32F030M_SDK
  * @brief   例程 02：USART1 收发 + printf 重定向
  * @note    移植自官方例程 "07 USART1接收发送"
  *          串口参数：115200-8-N-1
  *          TX = PA3, RX = PD6
  *          printf 输出重定向到 USART1（GCC newlib _write）
  *          接收到的数据存入环形队列并原样回显
  ******************************************************************************
  */

#include "main.h"
#include "bsp_usart.h"
#include "bsp_delay.h"

#define RX_BUF_MAX  64

/**
  * @brief  主函数
  * @param  无
  * @retval 无
  */
int main(void)
{
  static uint8_t rx_buf[RX_BUF_MAX];
  uint16_t rx_len = 0;

  /* 串口初始化（含 NVIC 与接收中断） */
  USART_Config();
  delay_init();

  printf("\r\nHK32F030M_SDK USART1 Test\r\n");
  printf("Please send data, it will be echoed back:\r\n");

  while (1)
  {
    /* 从环形队列读取接收到的数据并回显 */
    rx_len = Usart_RxRead(rx_buf, sizeof(rx_buf));
    if (rx_len > 0)
    {
      Usart_SendData(DEBUG_USARTx, rx_buf, rx_len);
    }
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
