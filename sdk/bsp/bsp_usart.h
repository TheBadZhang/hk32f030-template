/**
  ******************************************************************************
  * @file    bsp_usart.h
  * @author  HK32F030M_SDK
  * @brief   USART1 板级支持包头文件（中断接收 + 环形队列 + printf 重定向）
  * @note    根据官方例程 "07 USART1接收发送" / "08 USART1环形队列" 提炼
  *          默认引脚：USART1 TX = PA3(AF1), RX = PD6(AF1)
  *          可切换引脚：在编译时定义 UART_PORT_TX_A3_RX_B4 使用 PA3(TX)+PB4(RX,AF4)
  *                     在编译时定义 UART_PORT_TX_PD1  使用 PD1(TX,AF1)+PD6(RX,AF1)
  ******************************************************************************
  */
#ifndef __BSP_USART_H
#define __BSP_USART_H

#include "hk32f030m.h"
/* 轻量 printf（mpaland）：提供 printf/sprintf/snprintf，禁止 newlib 版本 */
#include "printf.h"

/* 串口 1 - USART1 */
#define DEBUG_USARTx        USART1
#define DEBUG_USART_CLK     RCC_APB2Periph_USART1
/* 波特率（可被编译宏覆盖：xmake -DDEBUG_USART_BAUDRATE=1000000） */
#ifndef DEBUG_USART_BAUDRATE
#define DEBUG_USART_BAUDRATE 115200
#endif

/* 串口引脚选择：
   默认 TX=A3(RX=D6)；若定义 UART_PORT_TX_A3_RX_B4 则 RX=PB4(AF4)；
   若定义 UART_PORT_TX_PD1 则 TX=PD1(AF1)，RX 保持 PD6(AF1) */
#if defined(UART_PORT_TX_A3_RX_B4)
#define DEBUG_USART_TX_GPIO_CLK   RCC_AHBPeriph_GPIOA
#define DEBUG_USART_TX_GPIO_PORT  GPIOA
#define DEBUG_USART_TX_GPIO_PIN   GPIO_Pin_3
#define DEBUG_USART_TX_PIN_SOURCE GPIO_PinSource3
#define DEBUG_USART_TX_PIN_AF     GPIO_AF_1

#define DEBUG_USART_RX_GPIO_CLK   RCC_AHBPeriph_GPIOB
#define DEBUG_USART_RX_GPIO_PORT  GPIOB
#define DEBUG_USART_RX_GPIO_PIN   GPIO_Pin_4
#define DEBUG_USART_RX_PIN_SOURCE GPIO_PinSource4
#define DEBUG_USART_RX_PIN_AF     GPIO_AF_4
#elif defined(UART_PORT_TX_PD1)
/* TX=PD1(AF1=USART1_TX)，RX=PD6(AF1) */
#define DEBUG_USART_TX_GPIO_CLK   RCC_AHBPeriph_GPIOD
#define DEBUG_USART_TX_GPIO_PORT  GPIOD
#define DEBUG_USART_TX_GPIO_PIN   GPIO_Pin_1
#define DEBUG_USART_TX_PIN_SOURCE GPIO_PinSource1
#define DEBUG_USART_TX_PIN_AF     GPIO_AF_1

#define DEBUG_USART_RX_GPIO_CLK   RCC_AHBPeriph_GPIOD
#define DEBUG_USART_RX_GPIO_PORT  GPIOD
#define DEBUG_USART_RX_GPIO_PIN   GPIO_Pin_6
#define DEBUG_USART_RX_PIN_SOURCE GPIO_PinSource6
#define DEBUG_USART_RX_PIN_AF     GPIO_AF_1
#else
#define DEBUG_USART_TX_GPIO_CLK   RCC_AHBPeriph_GPIOA
#define DEBUG_USART_TX_GPIO_PORT  GPIOA
#define DEBUG_USART_TX_GPIO_PIN   GPIO_Pin_3
#define DEBUG_USART_TX_PIN_SOURCE GPIO_PinSource3
#define DEBUG_USART_TX_PIN_AF     GPIO_AF_1

#define DEBUG_USART_RX_GPIO_CLK   RCC_AHBPeriph_GPIOD
#define DEBUG_USART_RX_GPIO_PORT  GPIOD
#define DEBUG_USART_RX_GPIO_PIN   GPIO_Pin_6
#define DEBUG_USART_RX_PIN_SOURCE GPIO_PinSource6
#define DEBUG_USART_RX_PIN_AF     GPIO_AF_1
#endif /* UART_PORT_TX_A3_RX_B4 */

#define DEBUG_USART_IRQ           USART1_IRQn

/* 接收环形缓冲区大小（RAM 有限，注意调整） */
#define USART_RX_BUF_SIZE   128

/* 函数声明 */
void     USART_Config(void);                       /* 串口初始化（GPIO/参数/NVIC/中断） */
void     Usart_SendByte(USART_TypeDef* pUSARTx, uint8_t ch);   /* 发送一个字节 */
void     Usart_SendString(USART_TypeDef* pUSARTx, char* str);  /* 发送字符串 */
void     Usart_SendHalfWord(USART_TypeDef* pUSARTx, uint16_t ch); /* 发送半字 */
void     Usart_SendData(USART_TypeDef* pUSARTx, uint8_t* buf, uint16_t len); /* 发送指定长度数据 */
void     Usart_TxHex(USART_TypeDef* pUSARTx, uint8_t* hex, uint8_t len); /* 以 HEX 格式输出数据（调试用） */

uint16_t Usart_RxAvailable(void);                  /* 环形队列中可读字节数 */
uint16_t Usart_RxRead(uint8_t* buf, uint16_t len); /* 从环形队列读取 len 字节 */
void     Usart_RxClear(void);                      /* 清空环形队列 */

void     bsp_uart_putc(uint8_t ch);                /* printf 底层发送一个字符 */

/* 接收完成回调（弱定义，用户可在应用层覆盖实现） */
void     USART1_RxCpltCallback(uint8_t byte);

#endif /* __BSP_USART_H */
