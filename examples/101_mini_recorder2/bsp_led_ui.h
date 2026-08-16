/**
  ******************************************************************************
  * @file    bsp_led_ui.h
  * @author  HK32F030Mxx_SDK
  * @brief   PC3 单 LED UI 驱动（TIM2_CH1 PWM 调光）
  * @note    引脚：PC3 = TIM2_CH1（AF4），PWM 频率 10kHz，亮度 0~255
  *           UI 模式：
  *            - IDLE 空闲熄灭
  *            - RECORD 录音呼吸（周期 1.5s）
  *            - PLAY 播放常亮 80%
  *            - PAUSE 暂停常亮 30%
  *            - TONE 提示音快呼吸（0.3s）
  *            - VU 录音/播放音量跟随
  *            - BLINK 操作反馈闪烁（n 次）
  *            - PROGRESS 长按擦除进度（5s 渐亮）
  *            - ERROR 错误慢闪（1s）
  *            上电自检：渐亮→渐灭 1 次
  ******************************************************************************
  */
#ifndef __BSP_LED_UI_H
#define __BSP_LED_UI_H

#include "hk32f030m.h"

/* ============================ 底层 PWM ================================= */
void LED_PWM_Init(void);            /* TIM2_CH1(PC3) PWM 初始化 */
void LED_SetBrightness(uint8_t b);  /* 设置亮度 0~255（0=灭） */
void LED_UI_RecordMute(void);       /* 录音静默：彻底关 TIM2 PWM 输出（避免干扰 ADC） */
void LED_UI_RecordUnmute(void);     /* 录音结束恢复 PWM 输出 */

/* ============================ UI 模式 ================================== */
/* 模式定义 */
typedef enum
{
  LED_UI_IDLE = 0,    /* 空闲：灭 */
  LED_UI_RECORD,      /* 录音：呼吸 1.5s */
  LED_UI_PLAY,        /* 播放：常亮 80% */
  LED_UI_PAUSE,       /* 暂停：常亮 30% */
  LED_UI_TONE,        /* 提示音：快呼吸 0.3s */
  LED_UI_VU,          /* 音量跟随（调用 LED_VU_Update 喂值） */
  LED_UI_BLINK,       /* 闪烁 n 次（LED_UI_Blink 触发） */
  LED_UI_PROGRESS,    /* 长按进度渐亮（LED_UI_Progress 喂进度） */
  LED_UI_ERROR,       /* 错误：慢闪 1s */
} LedUiMode;

/* ---- 模式切换 ---- */
void LED_UI_SetMode(LedUiMode mode);   /* 切换到指定模式 */
void LED_UI_Blink(uint8_t times);      /* 闪烁 n 次后回空闲 */
void LED_UI_Progress(uint8_t pct);     /* 长按进度 0~100（渐亮） */
void LED_UI_VU_Update(uint16_t level); /* 音量电平 0~4095（VU 模式） */

/* ---- 主循环轮询（必须周期调用） ---- */
void LED_UI_Process(void);             /* 模式状态机 + 呼吸/闪烁刷新 */

/* ---- 上电自检 ---- */
void LED_UI_SelfTest(void);            /* 渐亮→渐灭 1 次（阻塞 ~0.8s） */

#endif /* __BSP_LED_UI_H */
