/**
  ******************************************************************************
  * @file    bsp_debug.h
  * @author  HK32F030M_SDK
  * @brief   调试输出板级支持包头
  * @note    输出通道（默认同时开启）：
  *          1. SEGGER RTT 通道 0 —— J-Link 调试器实时查看（RTT Viewer/Client）
  *          2. USART1 串口 —— 串口助手查看（未初始化时自动丢弃）
  *          本模块为 mpaland printf（printf.h）提供 _putchar 底层实现，
  *          禁止再使用 newlib 的 printf/scanf/sprintf/snprintf 等接口。
  ******************************************************************************
  */
#ifndef __BSP_DEBUG_H
#define __BSP_DEBUG_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void bsp_debug_init(void);           /* 可选：提前初始化 RTT（printf 首次调用会自动初始化） */
void bsp_debug_putc(char c);         /* 单字符输出：RTT 通道 0 + USART1 */
void bsp_debug_puts(const char* s);  /* 字符串输出：RTT 通道 0 + USART1 */

#ifdef __cplusplus
}
#endif

#endif /* __BSP_DEBUG_H */
