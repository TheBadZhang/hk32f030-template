/**
  ******************************************************************************
  * @file    main.c
  * @author  HK32F030M_SDK
  * @brief   例程 08：USART1 环形队列接收
  * @note    移植自官方例程 "08 USART1环形队列"
  *          串口中断接收数据存入节点环形队列，main 轮询取出回显
  ******************************************************************************
  */

#include "main.h"
#include "bsp_usart.h"
#include "rx_data_queue.h"

/**
  * @brief  主函数
  * @param  无
  * @retval 无
  */
int main(void)
{
  /* 进入到这里，系统的时钟已被配置为 32M */

  /* 初始化 USART 配置模式为 115200 8-N-1, 中断接收 */
  USART_Config();

  /* 初始化环形队列 */
  rx_queue_init();

  /* 发送一个字符串 */
  Usart_SendString(DEBUG_USARTx, "这是一个串口中断接收回显实验\n");
  printf("欢迎使用HK32F030M开发板\n\n\n\n");

  /* Infinite loop */
  while (1)
  {
    /* 获取数据并输出 */
    /* 实际应用中可参考 pull data 的方式获取数据进行处理 */
    pull_data_from_queue();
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
