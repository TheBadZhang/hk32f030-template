/**
  ******************************************************************************
  * @file    bsp_ch455g.h
  * @author  HK32F030M_SDK
  * @brief   CH455G 数码管驱动及键盘控制芯片 板级支持包头文件
  * @note    根据 CH455 中文手册（版本 1E，ch455g.PDF）编写
  *          硬件连接（用户板）：
  *            SCL = PC6、SDA = PC5（2 线串行接口）
  *            SEG7 = PC3（7 段模式下作为按键中断输出，低电平有效，EXTI 下降沿）
  *            7 个按键：公共端 DIG0，独立端 SEG0~SEG6
  *            28 颗 LED：4×7 阵列，4 个公共负极接 DIG0~DIG3，
  *                       公共正极接 SEG0~SEG6（数据位=1 点亮）
  ******************************************************************************
  */
#ifndef __BSP_CH455G_H
#define __BSP_CH455G_H

#include "hk32f030m.h"

/* ============================ 引脚定义 =================================== */
/* SCL = PC6（2 线串行时钟，推挽输出） */
#define CH455G_SCL_GPIO_CLK    RCC_AHBPeriph_GPIOC
#define CH455G_SCL_GPIO_PORT   GPIOC
#define CH455G_SCL_GPIO_PIN    GPIO_Pin_6

/* SDA = PC5（2 线串行数据，开漏输出，读时切换为输入） */
#define CH455G_SDA_GPIO_CLK    RCC_AHBPeriph_GPIOC
#define CH455G_SDA_GPIO_PORT   GPIOC
#define CH455G_SDA_GPIO_PIN    GPIO_Pin_5
#define CH455G_SDA_GPIO_SOURCE GPIO_PinSource5

/* 按键中断：SEG7 -> PC3（7 段模式下 SEG7 等效 INT#，低电平有效） */
#define CH455G_INT_GPIO_CLK       RCC_AHBPeriph_GPIOC
#define CH455G_INT_GPIO_PORT      GPIOC
#define CH455G_INT_GPIO_PIN       GPIO_Pin_3
#define CH455G_INT_EXTI_PORTSOURCE EXTI_PortSourceGPIOC
#define CH455G_INT_EXTI_PINSOURCE GPIO_PinSource3
#define CH455G_INT_EXTI_LINE      EXTI_Line3
#define CH455G_INT_EXTI_IRQ       EXTI3_IRQn

/* ============================ 操作命令 =================================== */
#define CH455G_CMD_SYS_PARAM  0x48   /* 设置系统参数 */
#define CH455G_CMD_READ_KEY   0x4F   /* 读取按键代码 */
#define CH455G_CMD_DIG0       0x68   /* 加载字数据：DIG0 */
#define CH455G_CMD_DIG1       0x6A   /* 加载字数据：DIG1 */
#define CH455G_CMD_DIG2       0x6C   /* 加载字数据：DIG2 */
#define CH455G_CMD_DIG3       0x6E   /* 加载字数据：DIG3 */

/* 系统参数字节2（7 段模式 + 亮度 8/8 + 显示/键盘使能）：
   [KOFF=0][INTENS=000][7SEG=1][SLEEP=0][0][ENA=1] = 00001001B = 0x09 */
#define CH455G_SYS_7SEG_FULL  0x09

/* ======================= 按键按下代码（编址+40H）========================== */
/* 公共端 DIG0 × 独立端 SEG0~SEG6 */
#define CH455G_KEY_SEG0  0x44   /* SEG0+DIG0 按下 */
#define CH455G_KEY_SEG1  0x4C   /* SEG1+DIG0 按下 */
#define CH455G_KEY_SEG2  0x54   /* SEG2+DIG0 按下 */
#define CH455G_KEY_SEG3  0x5C   /* SEG3+DIG0 按下 */
#define CH455G_KEY_SEG4  0x64   /* SEG4+DIG0 按下 */
#define CH455G_KEY_SEG5  0x6C   /* SEG5+DIG0 按下 */
#define CH455G_KEY_SEG6  0x74   /* SEG6+DIG0 按下 */

/* ============================ 函数声明 =================================== */
void     CH455G_Init(void);                    /* 初始化 GPIO + 7 段模式使能 */
void     CH455G_INT_Config(void);              /* 配置 PC3 EXTI 下降沿中断 */
void     CH455G_WriteData(uint8_t dig, uint8_t data);  /* 写字数据到指定 DIG */
void     CH455G_SetLed(uint8_t dig, uint8_t seg, uint8_t on); /* 单颗 LED 控制 */
void     CH455G_LedOn(uint8_t idx);      /* 按物理顺序点亮第 idx 颗（0~27） */
void     CH455G_Clear(void);                   /* 清除全部 LED */
void     CH455G_SetBrightness(uint8_t level);  /* 亮度 1~8（8=最亮默认） */
void     CH455G_RandomLight2(void);            /* 随机点亮 2 颗 LED */
uint8_t  CH455G_ReadKey(void);                 /* 读按键代码（读操作清中断） */
void     CH455G_EXTI_Handler(void);            /* EXTI3 中断处理（读按键） */
uint8_t  CH455G_GetKeyEvent(void);             /* 获取按键事件（非阻塞） */
void     CH455G_SelfTest(void);                /* 自检：循环测试写/读链路 */

#endif /* __BSP_CH455G_H */
