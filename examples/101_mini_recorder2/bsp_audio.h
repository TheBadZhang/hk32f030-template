/**
  ******************************************************************************
  * @file    bsp_audio.h
  * @author  HK32F030M_SDK
  * @brief   录音/播放板级支持包头文件（分段录音）
  * @note    录音数据按"段"存储在 SPI Flash，段之间扇区对齐、互不影响擦除：
  *           段 N： [段头 64B][音频数据 ...]（占整数个 4KB 扇区）
  *           下一段从数据末尾的下一扇区开始 → 段长可变，剩余空间留给下一段
  *           段头在录音结束后一次性写入（flash 只能 1→0，先写头无法回写长度）
  *           采样率/位深默认 8kHz 16-bit，单声道，单段最长 20s（320KB）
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
#define AUDIO_DURATION_S    32        /* 单段最长录音 32s（32×16000B = 512KB，16 段铺满 8MB） */
#define AUDIO_MAX_SAMPLES   (AUDIO_SAMPLE_RATE * AUDIO_DURATION_S)   /* 256000 */
#define AUDIO_MAX_BYTES     (AUDIO_MAX_SAMPLES * AUDIO_BYTES_PER_SAMPLE)  /* 512000 B */

/* ============================ WAV 头 =================================== */
#define AUDIO_WAV_HEADER_LEN  44      /* 标准 PCM WAV 头 44 字节（导出/调试用） */

/* ============================ 分段录音 ================================= */
/* ★ flash 中每段直接以标准 WAV 格式存储（44 字节 RIFF 头 + PCM 数据）：
     段 N: [WAV 头 44B][PCM 数据]（占整数个 4KB 扇区）
     判断段有效性：读段首 4 字节 == "RIFF"（WAV 魔数）
     dump 到串口时原样发送段内容（头+数据）即为可播放 .wav */
#define AUDIO_SEG_HEADER_LEN  AUDIO_WAV_HEADER_LEN   /* 段头 = 标准 WAV 头 44B */
#define AUDIO_SEG_MAX_BYTES   AUDIO_MAX_BYTES        /* 单段最大长度 = 512KB ≈ 32s */
#define AUDIO_MAX_SEGMENTS    16          /* 段表上限（512KB×16 = 8MB，正好铺满） */
#define AUDIO_FLASH_SIZE_MAX  (8UL*1024*1024)      /* 假设 64Mbit=8MB，Init 时按 JEDEC 校正 */

/* ============================ 段表 EEPROM 持久化 ======================= */
/* 段表存片内 EEPROM（448B @ 0x0C000000），上电免扫描 SPI flash：
   布局：[魔数4][ver1][count1][rsv2][段表 16×8B][CRC4] = 140B
   ⚠️ EEPROM 擦除后为随机值，须靠魔数+CRC 判断有效性 */
#define AUDIO_EEPROM_BASE       ((uint32_t)0x0C000000)
#define AUDIO_EEPROM_MAGIC_0    'H'         /* "HKST" */
#define AUDIO_EEPROM_MAGIC_1    'K'
#define AUDIO_EEPROM_MAGIC_2    'S'
#define AUDIO_EEPROM_MAGIC_3    'T'
#define AUDIO_EEPROM_VER        2   /* v2：段头改为标准 WAV(44B)，旧 v1 段表失效 */
#define AUDIO_EEPROM_HEADER     8           /* magic4+ver1+count1+rsv2 */
#define AUDIO_EEPROM_SEG_SIZE   8           /* data_addr(4) + data_len(4) */
#define AUDIO_EEPROM_TOTAL      (AUDIO_EEPROM_HEADER + AUDIO_MAX_SEGMENTS * AUDIO_EEPROM_SEG_SIZE + 4)

/* 段信息（RAM 段表项） */
typedef struct
{
  uint32_t data_addr;   /* 段数据起始地址（flash） */
  uint32_t data_len;    /* 段数据长度（字节） */
} AudioSeg;

/* ============================ RAM 缓冲（FIFO） ========================== */
/* RAM 仅 2KB：录音/播放共用单个 FIFO（两者不会同时工作）
   录音：ADC 中断写 FIFO → main 循环读 FIFO → flash
   播放：main 循环从 flash 写 FIFO → TIM1 中断读 FIFO 出样本 */
#define AUDIO_FIFO_SIZE     512        /* FIFO 字节容量（2 的幂） */
#define AUDIO_FIFO_SAMPLES  (AUDIO_FIFO_SIZE / AUDIO_BYTES_PER_SAMPLE)

/* ADC 启动预热：丢弃前 N 个样本，避免首部异常波形 */
#define AUDIO_WARMUP_SAMPLES  16

/* ============================ 函数声明 ================================= */
void     AUDIO_Init(void);             /* 初始化 SPI Flash + 扫描分段表 */
void     AUDIO_EraseAllFlash(void);    /* 擦除全部已用段（打印进度） */

/* ---- 分段 API ---- */
void     AUDIO_SegScan(void);          /* 扫描 flash 重建段表 */
uint8_t  AUDIO_SegCount(void);         /* 段数量 */
int8_t   AUDIO_SegCurrent(void);       /* 当前选中段（-1=无） */
uint32_t AUDIO_SegLen(int8_t idx);     /* 指定段数据长度（字节） */
void     AUDIO_SegSelectNext(void);    /* 向前选择：下一段（回绕） */
void     AUDIO_SegSelectPrev(void);    /* 向后选择：上一段（回绕） */
void     AUDIO_SegSelectFirst(void);   /* 跳到第一段 */
void     AUDIO_SegSelectLast(void);    /* 跳到最后一段 */

/* ---- 录音/播放 ---- */
void     AUDIO_StartRecord(void);      /* 开始录音：在段表末尾开新段（自动擦除） */
void     AUDIO_StopRecord(void);       /* 结束录音：写段头 + 关 ADC */
void     AUDIO_DumpWav(void);          /* 导出当前段 WAV 二进制（头+数据，直接存文件） */
void     AUDIO_StartPlayOnce(void);   /* 短按播放：播放当前段一次（播完自动停止） */
void     AUDIO_StartPlayLoop(void);   /* 长按播放：循环播放当前段 */
void     AUDIO_Pause(void);            /* 暂停播放（关 H 桥/PWM） */
uint8_t  AUDIO_GetState(void);         /* 获取当前状态 */
void     AUDIO_Process(void);          /* 主循环轮询：处理 flash 读写 */

/* ---- 提示音 ---- */
void     AUDIO_PlayTone(uint32_t ms, uint16_t freq_hz);  /* 喇叭播放正弦提示音（阻塞 ms 毫秒） */
uint8_t  AUDIO_ToneActive(void);       /* 提示音播放中标志（中断判断用） */

/* 导出 WAV 数据块（读 flash 经串口发二进制） */
void     AUDIO_ExportWavBlock(uint8_t *buf, uint32_t addr, uint16_t len);

/* ADC 测试模式：直接 8kHz 采集，main 打印原始值排查录音问题 */
void     AUDIO_TestADC_Start(void);    /* 开启测试：TIM6 触发 ADC + EOC 存原始值 */
void     AUDIO_TestADC_Stop(void);     /* 关闭测试 */
extern volatile int16_t g_adc_test_raw;      /* 最新 ADC 偏移值（-2048~+2047，静音=0） */
extern volatile uint8_t  g_adc_test_new;      /* 新样本标志（main 读取后清） */

/* 中断回调（由 hk32f030m_it.c 调用） */
void     AUDIO_OnADCEOC(void);         /* ADC 转换完成：录音时存 FIFO */
void     AUDIO_OnTIM6Tick(void);       /* TIM6 8kHz 节拍：录音触发 ADC / 播放取样本 / 提示音输出 */
int16_t  AUDIO_GetPlaySample(void);    /* 从 FIFO 取播放样本（8kHz 调用） */
extern volatile int16_t g_play_current;  /* 当前播放样本（TIM6 更新，TIM1 使用） */

#endif /* __BSP_AUDIO_H */
