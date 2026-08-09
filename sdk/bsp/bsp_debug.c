/**
  ******************************************************************************
  * @file    bsp_debug.c
  * @author  HK32F030Mxx_SDK
  * @brief   调试输出板级支持包源码
  * @note    为 mpaland printf（printf.h）提供 _putchar 底层实现：
  *          - SEGGER RTT 通道 0（需 J-Link 连接，RTT Viewer 查看）
  *          - USART1 串口（需先调用 USART_Config()，未初始化自动丢弃）
  *          RTT 缓冲区默认 256B（third_party/rtt/Config/SEGGER_RTT_Conf.h 可调）
  ******************************************************************************
  */
#include "bsp_debug.h"

#include "SEGGER_RTT.h"
#include "printf.h"
#include "bsp_usart.h"

/**
  * @brief  初始化调试输出（RTT 支持惰性初始化，一般无需显式调用）
  */
void bsp_debug_init(void)
{
  SEGGER_RTT_Init();
}

/**
  * @brief  单字符输出：RTT 通道 0 + USART1
  * @param  c：待输出字符
  */
void bsp_debug_putc(char c)
{
  /* RTT 通道 0（J-Link RTT Viewer 实时查看） */
  SEGGER_RTT_PutChar(0, (char)c);
  /* USART1 串口（未初始化时 bsp_uart_putc 内部自动丢弃） */
  bsp_uart_putc((uint8_t)c);
}

/**
  * @brief  字符串输出：RTT 通道 0 + USART1
  * @param  s：以 '\0' 结尾的字符串
  */
void bsp_debug_puts(const char* s)
{
  SEGGER_RTT_WriteString(0, s);
  while (*s)
  {
    bsp_uart_putc((uint8_t)*s++);
  }
}

/**
  * @brief  mpaland printf（printf.h）的底层单字符输出函数
  * @param  character：待输出字符
  * @note   这是 printf_/vprintf_/fctprintf 的唯一底层出口
  */
void _putchar(char character)
{
  bsp_debug_putc(character);
}
