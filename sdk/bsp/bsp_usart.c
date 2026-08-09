/**
  ******************************************************************************
  * @file    bsp_usart.c
  * @author  HK32F030M_SDK
  * @brief   USART1 板级支持包源码
  * @note    本模块提供 USART1_IRQHandler（强符号），应用层请勿重复定义
  ******************************************************************************
  */

#include "bsp_usart.h"

/* 接收环形队列 */
static volatile uint8_t  usart_rx_buf[USART_RX_BUF_SIZE];
static volatile uint16_t usart_rx_head = 0;   /* 写入位置 */
static volatile uint16_t usart_rx_tail = 0;   /* 读取位置 */

/**
  * @brief  配置嵌套向量中断控制器 NVIC
  * @param  无
  * @retval 无
  */
static void NVIC_Configuration(void)
{
  NVIC_InitTypeDef NVIC_InitStructure;

  /* 配置 USART 为中断源 */
  NVIC_InitStructure.NVIC_IRQChannel = DEBUG_USART_IRQ;
  /* 优先级 */
  NVIC_InitStructure.NVIC_IRQChannelPriority = 1;
  /* 使能中断 */
  NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
  /* 初始化配置 NVIC */
  NVIC_Init(&NVIC_InitStructure);
}

/**
  * @brief  USART GPIO 配置、工作参数配置
  * @param  无
  * @retval 无
  */
void USART_Config(void)
{
  GPIO_InitTypeDef GPIO_InitStructure;
  USART_InitTypeDef USART_InitStructure;

  /* 打开串口 GPIO 的时钟 */
  RCC_AHBPeriphClockCmd(DEBUG_USART_TX_GPIO_CLK | DEBUG_USART_RX_GPIO_CLK, ENABLE);

  /* 打开串口外设的时钟 */
  RCC_APB2PeriphClockCmd(DEBUG_USART_CLK, ENABLE);

  /* 将 USART 信号连接到 IO 口上 */
  GPIO_PinAFConfig(DEBUG_USART_TX_GPIO_PORT, DEBUG_USART_TX_PIN_SOURCE, DEBUG_USART_TX_PIN_AF);
  GPIO_PinAFConfig(DEBUG_USART_RX_GPIO_PORT, DEBUG_USART_RX_PIN_SOURCE, DEBUG_USART_RX_PIN_AF);

  /* 将 USART Tx 的 GPIO 配置为推挽复用模式 */
  GPIO_InitStructure.GPIO_Pin   = DEBUG_USART_TX_GPIO_PIN;
  GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF;
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_10MHz;
  GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
  GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_NOPULL;
  GPIO_Init(DEBUG_USART_TX_GPIO_PORT, &GPIO_InitStructure);

  /* 将 USART Rx 的 GPIO 配置为复用模式 */
  GPIO_InitStructure.GPIO_Pin = DEBUG_USART_RX_GPIO_PIN;
  GPIO_Init(DEBUG_USART_RX_GPIO_PORT, &GPIO_InitStructure);

  /* 配置串口的工作参数 */
  USART_InitStructure.USART_BaudRate            = DEBUG_USART_BAUDRATE;
  USART_InitStructure.USART_WordLength          = USART_WordLength_8b;   /* 8 位数据 */
  USART_InitStructure.USART_StopBits            = USART_StopBits_1;      /* 1 个停止位 */
  USART_InitStructure.USART_Parity              = USART_Parity_No;       /* 无校验 */
  USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None; /* 无流控 */
  USART_InitStructure.USART_Mode                = USART_Mode_Rx | USART_Mode_Tx;  /* 收发 */
  USART_Init(DEBUG_USARTx, &USART_InitStructure);

  /* 串口中断优先级配置 */
  NVIC_Configuration();

  /* 使能串口接收中断 */
  USART_ITConfig(DEBUG_USARTx, USART_IT_RXNE, ENABLE);

  /* 使能串口 */
  USART_Cmd(DEBUG_USARTx, ENABLE);
}

/**
  * @brief  发送一个字节
  * @param  pUSARTx：串口外设指针
  * @param  ch：待发送字节
  * @retval 无
  */
void Usart_SendByte(USART_TypeDef* pUSARTx, uint8_t ch)
{
  USART_SendData(pUSARTx, ch);
  /* 等待发送数据寄存器空 */
  while (USART_GetFlagStatus(pUSARTx, USART_FLAG_TXE) == RESET);
}

/**
  * @brief  发送字符串
  * @param  pUSARTx：串口外设指针
  * @param  str：字符串指针
  * @retval 无
  */
void Usart_SendString(USART_TypeDef* pUSARTx, char* str)
{
  while (*str != '\0')
  {
    Usart_SendByte(pUSARTx, (uint8_t)*str++);
  }
}

/**
  * @brief  发送半字（低字节）
  * @param  pUSARTx：串口外设指针
  * @param  ch：待发送半字
  * @retval 无
  */
void Usart_SendHalfWord(USART_TypeDef* pUSARTx, uint16_t ch)
{
  uint8_t temp_h = (uint8_t)(ch >> 8);  /* 高字节 */
  uint8_t temp_l = (uint8_t)(ch & 0xff);/* 低字节 */

  Usart_SendByte(pUSARTx, temp_h);
  Usart_SendByte(pUSARTx, temp_l);
}

/**
  * @brief  发送指定长度数据
  * @param  pUSARTx：串口外设指针
  * @param  buf：数据缓冲区
  * @param  len：数据长度
  * @retval 无
  */
void Usart_SendData(USART_TypeDef* pUSARTx, uint8_t* buf, uint16_t len)
{
  uint16_t i;
  for (i = 0; i < len; i++)
  {
    Usart_SendByte(pUSARTx, buf[i]);
  }
}

/* HEX 转 ASCII 查询表 */
static const uint8_t hex_table[16] = { '0', '1', '2', '3', '4', '5', '6', '7',
                                       '8', '9', 'A', 'B', 'C', 'D', 'E', 'F' };

/**
  * @brief  以 HEX 格式（ASCII）输出数据，便于串口调试查看二进制数据
  * @param  pUSARTx：串口外设指针
  * @param  hex：待输出数据缓冲区
  * @param  len：数据长度
  * @retval 无
  */
void Usart_TxHex(USART_TypeDef* pUSARTx, uint8_t* hex, uint8_t len)
{
  while (len--)
  {
    Usart_SendByte(pUSARTx, hex_table[*hex >> 4]);
    Usart_SendByte(pUSARTx, hex_table[*hex & 0x0F]);
    hex++;
  }
}

/**
  * @brief  printf 底层发送一个字符（供 _write 重定向调用）
  * @param  ch：待发送字节
  * @retval 无
  */
void bsp_uart_putc(uint8_t ch)
{
  /* 串口未初始化时直接丢弃，避免复位瞬间打印异常 */
  if ((DEBUG_USARTx->CR1 & USART_CR1_UE) == 0)
  {
    return;
  }
  /* 等待发送数据寄存器空 */
  while (USART_GetFlagStatus(DEBUG_USARTx, USART_FLAG_TXE) == RESET);
  USART_SendData(DEBUG_USARTx, ch);
}

/**
  * @brief  接收完成回调（弱定义，用户可覆盖实现）
  * @param  byte：接收到的字节
  * @retval 无
  */
__attribute__((weak))
void USART1_RxCpltCallback(uint8_t byte)
{
  (void)byte;
}

/**
  * @brief  USART1 中断处理（强符号，应用层请勿重复定义）
  *         接收数据存入环形队列并触发回调
  * @param  无
  * @retval 无
  */
void USART1_IRQHandler(void)
{
  uint8_t byte;

  if (USART_GetITStatus(DEBUG_USARTx, USART_IT_RXNE) != RESET)
  {
    /* HK32F030M 的 USART 接收数据寄存器为 RDR */
    byte = (uint8_t)(DEBUG_USARTx->RDR & 0xFF);
    USART_ClearITPendingBit(DEBUG_USARTx, USART_IT_RXNE);

    /* 写入环形队列（满则丢弃最旧策略：覆盖式保留最新） */
    uint16_t next = (uint16_t)((usart_rx_head + 1) % USART_RX_BUF_SIZE);
    if (next != usart_rx_tail)
    {
      usart_rx_buf[usart_rx_head] = byte;
      usart_rx_head = next;
    }
    else
    {
      /* 队列满：丢弃新字节（或在此覆盖最旧数据） */
    }

    /* 用户回调 */
    USART1_RxCpltCallback(byte);
  }
}

/**
  * @brief  获取环形队列中可读字节数
  * @param  无
  * @retval 可读字节数
  */
uint16_t Usart_RxAvailable(void)
{
  if (usart_rx_head >= usart_rx_tail)
    return (uint16_t)(usart_rx_head - usart_rx_tail);
  else
    return (uint16_t)(USART_RX_BUF_SIZE - usart_rx_tail + usart_rx_head);
}

/**
  * @brief  从环形队列读取数据
  * @param  buf：输出缓冲区
  * @param  len：期望读取长度
  * @retval 实际读取长度
  */
uint16_t Usart_RxRead(uint8_t* buf, uint16_t len)
{
  uint16_t i;
  uint16_t avail = Usart_RxAvailable();

  if (len > avail) len = avail;

  for (i = 0; i < len; i++)
  {
    buf[i] = usart_rx_buf[usart_rx_tail];
    usart_rx_tail = (uint16_t)((usart_rx_tail + 1) % USART_RX_BUF_SIZE);
  }
  return len;
}

/**
  * @brief  清空环形队列
  * @param  无
  * @retval 无
  */
void Usart_RxClear(void)
{
  usart_rx_head = 0;
  usart_rx_tail = 0;
}

/*********************************************END OF FILE**********************/
