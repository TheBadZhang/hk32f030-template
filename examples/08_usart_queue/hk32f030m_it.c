/**
  ******************************************************************************
  * @file    hk32f030m_it.c
  * @brief   Interrupt Service Routines.
  * @note    例程 08：USART1 接收中断回调，将字节写入环形队列
  *          USART1_IRQHandler 由 SDK 的 bsp_usart.c 提供（强符号），
  *          这里覆盖其弱定义的 USART1_RxCpltCallback 回调
  ******************************************************************************
  */

#include "main.h"
#include "hk32f030m_it.h"
#include "bsp_usart.h"
#include "rx_data_queue.h"

/******************************************************************************/

/*                 HK32F030M Peripherals Interrupt Handlers                   */
/******************************************************************************/
/**
  * @brief  USART1 接收完成回调（在 SDK 的 USART1_IRQHandler 中被调用）
  * @param  byte：接收到的字节
  * @retval 无
  */
void USART1_RxCpltCallback(uint8_t byte)
{
  QUEUE_DATA_TYPE* data_p;

  /* 获取写缓冲区指针，准备写入新数据 */
  data_p = cbWrite(&rx_queue);

  if (data_p != NULL) /* 若缓冲队列未满，开始传输 */
  {
    /* 往缓冲区写入数据 */
    *(data_p->head + data_p->len) = byte;

    if (++data_p->len >= QUEUE_NODE_DATA_LEN)
    {
      cbWriteFinish(&rx_queue);
    }
  }
}

/************************ (C) COPYRIGHT HK32F030M_SDK *****END OF FILE****/
