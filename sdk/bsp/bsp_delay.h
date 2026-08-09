/**
  ******************************************************************************
  * @file    bsp_delay.h
  * @author  HK32F030M_SDK
  * @brief   基于 SysTick 的精确延时头文件
  * @note    根据官方例程 "06 SysTick——系统定时器" 中的 systick_delay 提炼
  ******************************************************************************
  */
#ifndef __BSP_DELAY_H
#define __BSP_DELAY_H

#include "hk32f030m.h"

/* ============================ HAL 风格 SysTick 时基（tick） ================= */
/* @note 本模块提供 weak 版 SysTick_Handler（内部调用 hal_tick_inc），
        应用如自定义 SysTick_Handler 需自行调用 hal_tick_inc() */
void     hal_tick_init(void);   /* 配置 SysTick 为 1ms 周期中断（delay_us/ms 依赖） */
uint32_t hal_get_tick(void);    /* 获取系统毫秒计数 */
void     hal_tick_inc(void);    /* 累加毫秒计数（SysTick_Handler 调用） */

/* ============================ 延时函数（基于 tick 运行） =================== */
void delay_init(void);          /* 等价于 hal_tick_init（兼容旧接口） */
void delay_us(uint32_t nus);    /* us 级延时（基于 SysTick->VAL 忙等待） */
void delay_ms(uint32_t nms);    /* ms 级延时（基于 hal_get_tick 差值，HAL_Delay 风格） */

#endif /* __BSP_DELAY_H */
