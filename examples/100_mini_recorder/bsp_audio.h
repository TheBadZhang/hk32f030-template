/**
  ******************************************************************************
  * @file    bsp_audio.h
  * @author  HK32F030M_SDK
  * @brief   录音/播放板级支持包头文件
  * @note    录音数据以标准 WAV 文件格式存储到 SPI Flash（HK25Q40，512KB）：
  *            [0x000000] 44 字节 WAV 头（RIFF/WAVE/fmt/data，PCM）
  *            [0x00002C] 音频样本（可配采样率/位深，默认 8kHz 16-bit）
  *          容量：8kHz × 16-bit × 20s = 320KB，需擦除 79 个扇区（4KB/扇区）
  ******************************************************************************
  */
#ifndef __BSP_AUDIO_H
#define __BSP_AUDIO_H

#include "hk32f030m.h"
#include "bsp_spi_flash.h"
#include "fifo.h"

/* ============================ 状态机 =================================== */
typedef enum
{
  AUDIO_IDLE = 0,      /* 空闲 */
  AUDIO_RECORDING,     /* 录音中 */
  AUDIO_PLAYING,       /* 播放中 */
} AudioState;

/* ============================ 参数定义（可配置） ======================= */
#define AUDIO_SAMPLE_RATE   8000      /* 采样率 Hz */
#define AUDIO_BITS_PER_SAMPLE 16      /* 位深：8 或 16 */
#define AUDIO_NUM_CHANNELS  1         /* 声道：单声道 */
#define AUDIO_BYTES_PER_SAMPLE (AUDIO_BITS_PER_SAMPLE / 8)
#define AUDIO_DURATION_S    200       /* 最长录音 20s */
#define AUDIO_MAX_SAMPLES   (AUDIO_SAMPLE_RATE * AUDIO_DURATION_S)   /* 160000 */
#define AUDIO_MAX_BYTES     (AUDIO_MAX_SAMPLES * AUDIO_BYTES_PER_SAMPLE)  /* 320000 B */

/* ============================ WAV 头 =================================== */
#define AUDIO_WAV_HEADER_LEN  44      /* 标准 PCM WAV 头 44 字节 */

/* ============================ Flash 布局 =============================== */
#define AUDIO_DATA_ADDR     AUDIO_WAV_HEADER_LEN   /* 音频数据起始 = WAV 头后 */
#define AUDIO_ERASE_BYTES   (AUDIO_MAX_BYTES + AUDIO_WAV_HEADER_LEN)  /* 320044 B */
#define AUDIO_SECTOR_CNT    ((AUDIO_ERASE_BYTES + 4095) / 4096)  /* =79 扇区 */

/* ============================ RAM 缓冲（FIFO） ========================== */
/* RAM 仅 2KB：录音/播放共用单个 FIFO（两者不会同时工作）
   录音：ADC 中断写 FIFO → main 循环读 FIFO → flash
   播放：main 循环从 flash 写 FIFO → TIM1 中断读 FIFO 出样本 */
#define AUDIO_FIFO_SIZE     512        /* FIFO 字节容量（2 的幂） */
#define AUDIO_FIFO_SAMPLES  (AUDIO_FIFO_SIZE / AUDIO_BYTES_PER_SAMPLE)

/* ADC 启动预热：丢弃前 N 个样本，避免首部异常波形 */
#define AUDIO_WARMUP_SAMPLES  16

/* ============================ 函数声明 ================================= */
void     AUDIO_Init(void);             /* 初始化 SPI Flash */
void     AUDIO_EraseFlash(void);       /* KEY1：擦除录音区（打印进度） */
void     AUDIO_EraseAllFlash(void);    /* KEY1 长按：擦除全部音频数据（79 扇区） */
void     AUDIO_StartRecord(void);      /* KEY2：开始录音（擦除后） */
void     AUDIO_StopRecord(void);       /* KEY2：结束录音（写 WAV 头 + 关 ADC） */
void     AUDIO_DumpWav(void);          /* KEY4：导出 WAV 二进制（头+数据，直接存文件） */
void     AUDIO_StartPlayOnce(void);   /* KEY3 短按：播放一次（播完自动停止） */
void     AUDIO_StartPlayLoop(void);   /* KEY3 长按：循环播放 */
void     AUDIO_Pause(void);            /* 播放中按 KEY1：暂停 + 关 PD3/PWM */
uint8_t  AUDIO_GetState(void);         /* 获取当前状态 */
void     AUDIO_Process(void);          /* 主循环轮询：处理 flash 读写 */

/* 导出 WAV 数据块（供 KEY4 或外部调用，读 flash 经串口发二进制） */
void     AUDIO_ExportWavBlock(uint8_t *buf, uint32_t addr, uint16_t len);

/* ADC 测试模式：直接 8kHz 采集，main 打印原始值排查录音问题 */
void     AUDIO_TestADC_Start(void);    /* 开启测试：TIM6 触发 ADC + EOC 存原始值 */
void     AUDIO_TestADC_Stop(void);     /* 关闭测试 */
extern volatile uint16_t g_adc_test_raw;      /* 最新 12-bit 原始 ADC 值（0~4095） */
extern volatile uint8_t  g_adc_test_new;      /* 新样本标志（main 读取后清） */

/* 中断回调（由 hk32f030m_it.c 调用） */
void     AUDIO_OnADCEOC(void);         /* ADC 转换完成：录音时存 FIFO */
void     AUDIO_OnTIM6Tick(void);       /* 8kHz 节拍：录音触发 ADC / 播放取样本 */
int16_t  AUDIO_GetPlaySample(void);    /* 从 FIFO 取播放样本（8kHz 调用） */
extern volatile int16_t g_play_current;  /* 当前播放样本（TIM6 更新，TIM1 使用） */

#endif /* __BSP_AUDIO_H */
