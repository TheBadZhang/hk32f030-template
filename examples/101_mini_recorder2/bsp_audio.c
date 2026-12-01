/**
	******************************************************************************
	* @file    bsp_audio.c
	* @author  HK32F030M_SDK
	* @brief   录音/播放板级支持包源码（分段录音）
	* @note    录音：TIM6 8kHz 节拍触发 ADC → EOC 中断读 12-bit → 16-bit 左对齐
	*                → RAM 缓冲（512B）→ 满则页写 SPI Flash（当前段数据区）
	*          播放：主循环从 Flash 读 256B 到缓冲 → TIM6 节拍取样本
	*                → Σ-Δ 调制 → 互补 PWM（PD2/PB4）→ H 桥
	*          存储：分段（扇区对齐，可变长），段头记录采样率/位深/长度
	*          状态机：IDLE / RECORDING / PLAYING
	******************************************************************************
	*/

#include "bsp_audio.h"
#include "bsp_sd_dac.h"
#include "sigma_delta.h"
#include "bsp_delay.h"
#include "bsp_usart.h"   /* Usart_SendByte：WAV 二进制导出 */
#include "bsp_led_ui.h"  /* 录音静默：LED PWM 防干扰 ADC */
#include "tone_gen.h"    /* 提示音正弦波 */
#include <string.h>      /* memset */

/* ============================ 全局状态 ================================= */
static volatile AudioState s_state = AUDIO_IDLE;

/* Flash 读写状态 */
static uint32_t s_flash_addr;       /* 当前读写地址 */
static uint32_t s_data_len;         /* 录音数据总长度（字节） */

/* ============================ 分段存储 ================================= */
/* 每段 = 标准 WAV 头（44B，段首）+ PCM 数据（紧接其后）
   判断段有效性：段首 "RIFF" 魔数；data_len 从 WAV 头偏移 40 读取 */
static AudioSeg s_segs[AUDIO_MAX_SEGMENTS];   /* RAM 段表 */
static uint8_t  s_seg_cnt = 0;                /* 段数量 */
static int8_t   s_seg_cur = -1;               /* 当前选中段（-1=无） */
static uint32_t s_seg_base;                   /* 当前录音段起始地址 */
static uint32_t s_flash_size = AUDIO_FLASH_SIZE_MAX;  /* 实际 flash 容量（按 JEDEC 校正） */
static uint32_t s_erased_end = 0;             /* 已擦除区高水位（<此地址已擦除，录音免擦优化） */
static uint8_t  s_orphan_pending = 0;         /* 段表末尾存在掉电残留扇区（录音前需补擦） */

/* 调试诊断：录音期间 ADC EOC 中断计数（0 字节录音时定位用） */
static volatile uint32_t s_dbg_eoc_cnt = 0;
/* 调试诊断：TIM6 节拍触发 ADC 计数（区分 TIM6 未触发 vs ADC 无 EOC） */
static volatile uint32_t s_dbg_tick_cnt = 0;
/* 调试诊断：录音 FIFO 溢出计数（FIFO 满导致样本被丢弃，正常应恒为 0） */
static volatile uint32_t s_dbg_ovf_cnt = 0;

/* ============================ FIFO（录音/播放共用） ===================== */
/* 录音与播放不会同时进行，共用同一 FIFO：
	 录音：ADC 中断写，main 循环读（→ flash）
	 播放：main 循环写（← flash），TIM6 节拍读（→ 样本输出） */
static uint8_t  s_fifo_pool[AUDIO_FIFO_SIZE];
static fifo_t   s_fifo;

/* 全局共享暂存缓冲（256B）：AUDIO_Process / AUDIO_StopRecord / AUDIO_DumpWav
   不会同时执行，共用一块，省 RAM */
static uint8_t s_tmp[256];

/* 播放状态 */
static uint32_t s_play_total;                   /* 播放总样本数 */
static uint32_t s_play_pos;                     /* 已播字节数（按字节精确计数） */
volatile int16_t g_play_current = 0;            /* 当前播放样本（TIM6 8kHz 更新，TIM1 使用） */

/* 播放模式：0=单次（播完自动停止），1=循环 */
static uint8_t s_play_loop = 0;

/* 播放音量（fade-in 用）：0~100，每 8kHz 节拍从 0 升到 SD_PLAY_VOLUME */
static volatile uint16_t s_play_vol = 0;

/* 提示音模式：TIM6 节拍输出 ToneGen 正弦（工厂擦除确认音等） */
static volatile uint8_t s_tone_active = 0;

/* 播放连续读会话：CS 保持拉低连续读 flash（W25Q 地址自动递增），
   仅在播放完毕回开头时才重新发命令+起始地址 */
static uint8_t s_rd_session = 0;                /* 1=突发读会话已激活（CS 拉低且已发命令+地址） */
static void AUDIO_EndReadSession(void);          /* 前向声明 */

/* ADC 采样状态 */
static volatile uint8_t s_adc_ready = 0;        /* 新样本就绪标志 */
static volatile uint8_t s_warmup_cnt = 0;       /* ADC 预热剩余样本数（丢弃） */
static uint32_t s_record_start_ms = 0;          /* 录音开始时间戳（hal_get_tick，ms） */

/* ADC 测试模式（main 打印原始值排查录音问题） */
volatile int16_t g_adc_test_raw = 0;   /* 最新 12-bit 原始 ADC 值 */
volatile uint8_t  g_adc_test_new = 0;   /* 新样本标志 */
static volatile uint8_t s_test_mode = 0; /* 测试模式使能 */

/* ============================ WAV 头辅助 =============================== */
/**
	* @brief  构建标准 PCM WAV 头（44 字节）
	* @param  buf：输出缓冲（≥44 字节）
	* @param  data_len：音频数据字节数
	* @retval 无
	*/
static void AUDIO_WavHeaderBuild(uint8_t *buf, uint32_t data_len)
{
	uint32_t byte_rate = AUDIO_SAMPLE_RATE * AUDIO_NUM_CHANNELS * AUDIO_BYTES_PER_SAMPLE;
	uint32_t block_align = AUDIO_NUM_CHANNELS * AUDIO_BYTES_PER_SAMPLE;
	uint32_t riff_size = 36 + data_len;

	/* RIFF/WAVE 头 */
	buf[0] = 'R'; buf[1] = 'I'; buf[2] = 'F'; buf[3] = 'F';
	buf[4] = (uint8_t)(riff_size & 0xFF);
	buf[5] = (uint8_t)((riff_size >> 8) & 0xFF);
	buf[6] = (uint8_t)((riff_size >> 16) & 0xFF);
	buf[7] = (uint8_t)((riff_size >> 24) & 0xFF);
	buf[8] = 'W'; buf[9] = 'A'; buf[10] = 'V'; buf[11] = 'E';

	/* fmt 块：PCM 16 字节 */
	buf[12] = 'f'; buf[13] = 'm'; buf[14] = 't'; buf[15] = ' ';
	buf[16] = 16; buf[17] = 0; buf[18] = 0; buf[19] = 0;   /* Subchunk1Size=16 */
	buf[20] = 1; buf[21] = 0;                               /* AudioFormat=PCM(1) */
	buf[22] = (uint8_t)AUDIO_NUM_CHANNELS; buf[23] = 0;     /* NumChannels=1 */
	buf[24] = (uint8_t)(AUDIO_SAMPLE_RATE & 0xFF);
	buf[25] = (uint8_t)((AUDIO_SAMPLE_RATE >> 8) & 0xFF);
	buf[26] = (uint8_t)((AUDIO_SAMPLE_RATE >> 16) & 0xFF);
	buf[27] = (uint8_t)((AUDIO_SAMPLE_RATE >> 24) & 0xFF);
	buf[28] = (uint8_t)(byte_rate & 0xFF);
	buf[29] = (uint8_t)((byte_rate >> 8) & 0xFF);
	buf[30] = (uint8_t)((byte_rate >> 16) & 0xFF);
	buf[31] = (uint8_t)((byte_rate >> 24) & 0xFF);
	buf[32] = (uint8_t)(block_align & 0xFF); buf[33] = (uint8_t)(block_align >> 8);
	buf[34] = (uint8_t)(AUDIO_BITS_PER_SAMPLE & 0xFF);
	buf[35] = (uint8_t)(AUDIO_BITS_PER_SAMPLE >> 8);

	/* data 块 */
	buf[36] = 'd'; buf[37] = 'a'; buf[38] = 't'; buf[39] = 'a';
	buf[40] = (uint8_t)(data_len & 0xFF);
	buf[41] = (uint8_t)((data_len >> 8) & 0xFF);
	buf[42] = (uint8_t)((data_len >> 16) & 0xFF);
	buf[43] = (uint8_t)((data_len >> 24) & 0xFF);
}

/* ============================ 分段辅助 ================================= */
/** 地址上取整到 4KB 扇区边界 */
static uint32_t AUDIO_AlignSector(uint32_t addr)
{
	return (addr + 4095) & ~4095UL;
}

/* 前向声明：已擦除高水位计算（AUDIO_SegScan 调用，定义见 EEPROM 持久化节） */
static void AUDIO_CalcErasedEnd(uint32_t from);

/** 判断扇区是否已擦除（前 64B 全 0xFF）；返回 1=已擦除
    段头/数据总是从扇区起始写入，故只需检查起始 64 字节（比读整扇区快 64 倍） */
static uint8_t AUDIO_SectorErased(uint32_t addr)
{
	uint8_t  buf[64];
	uint32_t j;

	SPI_FLASH_BufferRead(buf, addr, 64);
	for (j = 0; j < 64; j++)
	{
		if (buf[j] != 0xFF)
		{
			return 0;
		}
	}
	return 1;
}

/**
	* @brief  从段首读 WAV 头，解析数据长度
	* @param  addr：段起始地址（flash）
	* @retval 数据长度（字节）；段无效返回 0
	* @note   ★ 除 RIFF/WAVE 魔数外，还需校验 data 长度合理
	*         （0<len≤单段上限），否则空白区残留的 RIFF 字样会被误判为有效段，
	*         产生 0xFFFFFFFF 长度 → 地址溢出 → 段表错乱
	*/
static uint32_t AUDIO_SegGetDataLen(uint32_t addr)
{
	uint8_t wav_hdr[AUDIO_WAV_HEADER_LEN];
	uint32_t len;

	SPI_FLASH_BufferRead(wav_hdr, addr, AUDIO_WAV_HEADER_LEN);

	/* 校验 RIFF/WAVE 魔数，判断段有效性 */
	if ((wav_hdr[0] != 'R') || (wav_hdr[1] != 'I') || (wav_hdr[2] != 'F') || (wav_hdr[3] != 'F') ||
		(wav_hdr[8] != 'W') || (wav_hdr[9] != 'A') || (wav_hdr[10] != 'V') || (wav_hdr[11] != 'E'))
	{
		return 0;
	}

	/* data 块 Subchunk2Size（偏移 40） */
	len = (uint32_t)wav_hdr[40]
			| ((uint32_t)wav_hdr[41] << 8)
			| ((uint32_t)wav_hdr[42] << 16)
			| ((uint32_t)wav_hdr[43] << 24);

	/* ★ 长度合理性检查：0 或超过单段上限视为无效（空白区残留） */
	if ((len == 0) || (len > AUDIO_SEG_MAX_BYTES))
	{
		return 0;
	}
	return len;
}

/**
	* @brief  打印段信息（时长）
	* @param  idx：段索引
	* @retval 无
	*/
static void AUDIO_SegPrintInfo(int8_t idx)
{
	uint32_t samples = s_segs[idx].data_len / AUDIO_BYTES_PER_SAMPLE;

	printf("seg%u: %u.%03u s (0x%06X, %u B)\r\n",
		(unsigned int)idx,
		(unsigned int)(samples / AUDIO_SAMPLE_RATE),
		(unsigned int)(samples % AUDIO_SAMPLE_RATE) * 1000 / AUDIO_SAMPLE_RATE,
		(unsigned int)s_segs[idx].data_addr,
		(unsigned int)s_segs[idx].data_len);
}

/**
	* @brief  扫描 flash 重建段表 + 统计已擦除区边界
	* @note   段首 "RIFF" 魔数 → 有效段；无魔数且全 0xFF → 段表结束；
	*         无魔数但有数据（掉电残留）→ 跳过该扇区继续找
	* @param  无
	* @retval 无
	*/
void AUDIO_SegScan(void)
{
	uint32_t addr = 0;

	s_seg_cnt = 0;
	s_seg_cur = -1;
	s_orphan_pending = 0;

	/* 1. 遍历有效段 */
	while ((addr + AUDIO_SEG_HEADER_LEN <= s_flash_size) && (s_seg_cnt < AUDIO_MAX_SEGMENTS))
	{
		uint32_t len;

		/* 读段首 WAV 头解析长度；无效（无 RIFF 魔数）返回 0 */
		len = AUDIO_SegGetDataLen(addr);
		if (len > 0)
		{
			if (len > AUDIO_SEG_MAX_BYTES)
			{
				len = 0;   /* 异常头：按空数据处理 */
			}
			s_segs[s_seg_cnt].data_addr = addr + AUDIO_SEG_HEADER_LEN;
			s_segs[s_seg_cnt].data_len  = len;
			s_seg_cnt++;
			addr = AUDIO_AlignSector(addr + AUDIO_SEG_HEADER_LEN + len);
		}
		else if (AUDIO_SectorErased(addr))
		{
			break;        /* 空扇区 → 段表结束 */
		}
		else
		{
			s_orphan_pending = 1; /* 掉电残留数据：跳过该扇区继续（录音前补擦） */
			addr += 4096;
		}
	}

	/* 2. 统计已擦除区边界（录音免擦除优化）
	   只扫到「最后段末尾 + 单段最大预留」即可：录音最多在此范围内新增数据，
	   无需把 8MB flash 全部扫完（否则上电等待数秒） */
	AUDIO_CalcErasedEnd(addr);
}

/* ============================ 段表 EEPROM 持久化 ======================= */
/**
	* @brief  计算已擦除高水位：从 from 起向后扫连续已擦扇区
	* @note   上限 = from + 单段最大预留（录音最多新增这么多），避免扫完整颗 8MB
	* @param  from：起始地址（段表末尾 / 最后一段数据末尾对齐）
	* @retval 无
	*/
static void AUDIO_CalcErasedEnd(uint32_t from)
{
	uint32_t scan_end;

	s_erased_end = from;
	scan_end = from + AUDIO_SEG_HEADER_LEN + AUDIO_SEG_MAX_BYTES;
	if (scan_end > s_flash_size)
	{
		scan_end = s_flash_size;
	}
	while ((s_erased_end + 4096 <= scan_end) && AUDIO_SectorErased(s_erased_end))
	{
		s_erased_end += 4096;
	}
}
/**
	* @brief  保存段表到片内 EEPROM（录音停止/擦除全部后调用）
	* @note   ⚠️ EEPROM 擦除后为随机值（非 0xFF），须先整体擦除再写入；
	*         整块 140B 擦除 ≈ 0.56s、编程 ≈ 4.2ms，在按键处理中可接受。
	*         校验：魔数 "HKST" + 版本 + 16 位求和（CRC4 存低 16 位）
	* @param  无
	* @retval 无
	*/
static void AUDIO_SegTableSave(void)
{
	/* 用全局共享 s_tmp 作暂存（140B，小于 256B） */
	uint8_t  *buf = s_tmp;
	uint32_t i;
	uint32_t crc = 0;

	/* 组装缓冲区 */
	buf[0] = AUDIO_EEPROM_MAGIC_0;
	buf[1] = AUDIO_EEPROM_MAGIC_1;
	buf[2] = AUDIO_EEPROM_MAGIC_2;
	buf[3] = AUDIO_EEPROM_MAGIC_3;
	buf[4] = AUDIO_EEPROM_VER;
	buf[5] = s_seg_cnt;
	buf[6] = 0;
	buf[7] = 0;
	for (i = 0; i < AUDIO_MAX_SEGMENTS; i++)
	{
		uint32_t off = AUDIO_EEPROM_HEADER + i * AUDIO_EEPROM_SEG_SIZE;

		buf[off + 0] = (uint8_t)(s_segs[i].data_addr);
		buf[off + 1] = (uint8_t)(s_segs[i].data_addr >> 8);
		buf[off + 2] = (uint8_t)(s_segs[i].data_addr >> 16);
		buf[off + 3] = (uint8_t)(s_segs[i].data_addr >> 24);
		buf[off + 4] = (uint8_t)(s_segs[i].data_len);
		buf[off + 5] = (uint8_t)(s_segs[i].data_len >> 8);
		buf[off + 6] = (uint8_t)(s_segs[i].data_len >> 16);
		buf[off + 7] = (uint8_t)(s_segs[i].data_len >> 24);
	}
	for (i = 0; i < AUDIO_EEPROM_HEADER + AUDIO_MAX_SEGMENTS * AUDIO_EEPROM_SEG_SIZE; i++)
	{
		crc += buf[i];
	}
	buf[AUDIO_EEPROM_TOTAL - 4] = (uint8_t)(crc);
	buf[AUDIO_EEPROM_TOTAL - 3] = (uint8_t)(crc >> 8);
	buf[AUDIO_EEPROM_TOTAL - 2] = 0;
	buf[AUDIO_EEPROM_TOTAL - 1] = 0;

	/* 解锁 → 整体擦除 → 写入 → 上锁 */
	FLASH_Unlock();
	for (i = 0; i < AUDIO_EEPROM_TOTAL; i++)
	{
		EEPROM_EraseByte(AUDIO_EEPROM_BASE + i);
	}
	for (i = 0; i < AUDIO_EEPROM_TOTAL; i++)
	{
		EEPROM_ProgramByte(AUDIO_EEPROM_BASE + i, buf[i]);
	}
	FLASH_Lock();
}

/**
	* @brief  从片内 EEPROM 加载段表（上电优先，免扫描）
	* @note   魔数/版本/CRC 任一不符即判定无效，返回 0
	* @param  无
	* @retval 1=加载成功 0=无有效段表
	*/
static uint8_t AUDIO_SegTableLoad(void)
{
	/* 复用全局 s_tmp（140B ≤ 256B），避免栈上大数组 */
	uint8_t  *buf = s_tmp;
	uint32_t i;
	uint32_t crc = 0;

	/* 读 EEPROM（直接内存映射读） */
	for (i = 0; i < AUDIO_EEPROM_TOTAL; i++)
	{
		buf[i] = *(__IO uint8_t *)(AUDIO_EEPROM_BASE + i);
	}

	/* 校验魔数 + 版本 */
	if (buf[0] != AUDIO_EEPROM_MAGIC_0 || buf[1] != AUDIO_EEPROM_MAGIC_1 ||
		buf[2] != AUDIO_EEPROM_MAGIC_2 || buf[3] != AUDIO_EEPROM_MAGIC_3)
	{
		return 0;
	}
	if (buf[4] != AUDIO_EEPROM_VER)
	{
		return 0;
	}
	if (buf[5] > AUDIO_MAX_SEGMENTS)
	{
		return 0;
	}

	/* 校验 CRC（求和低 16 位） */
	for (i = 0; i < AUDIO_EEPROM_HEADER + AUDIO_MAX_SEGMENTS * AUDIO_EEPROM_SEG_SIZE; i++)
	{
		crc += buf[i];
	}
	if (buf[AUDIO_EEPROM_TOTAL - 4] != (uint8_t)(crc) ||
		buf[AUDIO_EEPROM_TOTAL - 3] != (uint8_t)(crc >> 8))
	{
		return 0;
	}

	/* 载入段表 */
	s_seg_cnt = buf[5];
	for (i = 0; i < s_seg_cnt; i++)
	{
		uint32_t off = AUDIO_EEPROM_HEADER + i * AUDIO_EEPROM_SEG_SIZE;

		s_segs[i].data_addr = (uint32_t)buf[off + 0]
							| ((uint32_t)buf[off + 1] << 8)
							| ((uint32_t)buf[off + 2] << 16)
							| ((uint32_t)buf[off + 3] << 24);
		s_segs[i].data_len  = (uint32_t)buf[off + 4]
							| ((uint32_t)buf[off + 5] << 8)
							| ((uint32_t)buf[off + 6] << 16)
							| ((uint32_t)buf[off + 7] << 24);

		/* ★ 每段长度合理性校验：损坏数据（0 或超上限）→ 整表作废重扫 */
		if ((s_segs[i].data_len == 0) || (s_segs[i].data_len > AUDIO_SEG_MAX_BYTES))
		{
			return 0;
		}
	}
	s_seg_cur = (int8_t)(s_seg_cnt - 1);

	/* 恢复已擦除高水位：从最后一段末尾起向后扫连续已擦扇区，
	   避免下次录音从 0 开始擦破坏已有段 */
	if (s_seg_cnt > 0)
	{
		AUDIO_CalcErasedEnd(AUDIO_AlignSector(
			s_segs[s_seg_cnt - 1].data_addr + s_segs[s_seg_cnt - 1].data_len));
	}
	else
	{
		AUDIO_CalcErasedEnd(0);
	}
	return 1;
}

/**
	* @brief  初始化录音播放模块
	* @note   初始化 SPI Flash + 按 JEDEC 容量字节校正 flash 大小 + 扫描分段
	* @param  无
	* @retval 无
	*/
void AUDIO_Init(void)
{
	uint32_t id;
	uint8_t  cap;

	SPI_FLASH_Init();
	s_state = AUDIO_IDLE;
	s_data_len = 0;

	/* 初始化录音/播放共用 FIFO（大小 512B，2 的幂） */
	fifo_init(&s_fifo, s_fifo_pool, AUDIO_FIFO_SIZE);

	/* 读 JEDEC ID 验证 Flash 连接 */
	id = SPI_FLASH_ReadID();
	printf("SPI Flash JEDEC ID = 0x%06X\r\n", (unsigned int)id);

	/* 判断：0xFFFFFF 或 0x000000 表示未连接/未响应 */
	if ((id == 0xFFFFFF) || (id == 0x000000))
	{
		printf("  [WARN] Flash not detected! Check SPI wiring (CS=PA3 SCK=PA2 MISO=PC7 MOSI=PD4)\r\n");
		s_flash_size = AUDIO_FLASH_SIZE_MAX;
	}
	else
	{
		/* 制造商字节（高 8 位）：0x1C = HK/Micron, 0xEF = Winbond, 0xC2 = Macronix */
		printf("  Manufacturer: 0x%02X, Device: 0x%02X%02X\r\n",
					 (unsigned int)((id >> 16) & 0xFF),
					 (unsigned int)((id >> 8) & 0xFF),
					 (unsigned int)(id & 0xFF));

		/* 容量字节 0x10~0x17 = 1~128Mbit：校正实际 flash 大小 */
		cap = (uint8_t)(id & 0xFF);
		if ((cap >= 0x10) && (cap <= 0x17))
		{
			s_flash_size = (1UL << (cap - 0x10)) * 128UL * 1024UL;
			if (s_flash_size > AUDIO_FLASH_SIZE_MAX)
			{
				s_flash_size = AUDIO_FLASH_SIZE_MAX;
			}
		}
		printf("  Flash size: %u KB (%u sectors)\r\n",
					 (unsigned int)(s_flash_size / 1024),
					 (unsigned int)(s_flash_size / 4096));
	}

	/* 优先从片内 EEPROM 加载段表（免扫描，毫秒级上电）；
	   无有效段表（首次使用/EEPROM 损坏）才扫描 SPI flash 重建 */
	if (AUDIO_SegTableLoad())
	{
		printf("Segments loaded from EEPROM: %u\r\n", (unsigned int)s_seg_cnt);
		if (s_seg_cnt > 0)
		{
			printf("  ");
			AUDIO_SegPrintInfo(s_seg_cur);
		}
		else
		{
			printf("  No recordings yet (KEY2 to record)\r\n");
		}
	}
	else
	{
		AUDIO_SegScan();
		printf("Segments found (scan): %u\r\n", (unsigned int)s_seg_cnt);
		if (s_seg_cnt > 0)
		{
			/* 默认选中最后一段（最新录音） */
			s_seg_cur = (int8_t)(s_seg_cnt - 1);
			printf("  ");
			AUDIO_SegPrintInfo(s_seg_cur);
		}
		else
		{
			printf("  No recordings yet (KEY2 to record)\r\n");
		}
	}
}

/**
	* @brief  获取当前状态
	* @retval AudioState
	*/
uint8_t AUDIO_GetState(void)
{
	return (uint8_t)s_state;
}

/* ============================ 分段 API ================================= */

/** @brief 段数量 */
uint8_t AUDIO_SegCount(void)
{
	return s_seg_cnt;
}

/** @brief 当前选中段索引（-1=无） */
int8_t AUDIO_SegCurrent(void)
{
	return s_seg_cur;
}

/** @brief 指定段数据长度（字节），索引无效返回 0 */
uint32_t AUDIO_SegLen(int8_t idx)
{
	if ((idx < 0) || (idx >= (int8_t)s_seg_cnt))
	{
		return 0;
	}
	return s_segs[idx].data_len;
}

/**
	* @brief  向前选择：下一段（KEY1，回绕到第一段）
	* @param  无
	* @retval 无
	*/
void AUDIO_SegSelectNext(void)
{
	if (s_seg_cnt == 0)
	{
		printf("No recordings yet (KEY2 to record)\r\n");
		return;
	}
	if (s_state == AUDIO_RECORDING)
	{
		return;   /* 录音中不允许切换 */
	}
	AUDIO_Pause();

	s_seg_cur++;
	if (s_seg_cur >= (int8_t)s_seg_cnt)
	{
		s_seg_cur = 0;
	}
	printf("Select next -> ");
	AUDIO_SegPrintInfo(s_seg_cur);
}

/**
	* @brief  向后选择：上一段（KEY4，回绕到最后一段）
	* @param  无
	* @retval 无
	*/
void AUDIO_SegSelectPrev(void)
{
	if (s_seg_cnt == 0)
	{
		printf("No recordings yet (KEY2 to record)\r\n");
		return;
	}
	if (s_state == AUDIO_RECORDING)
	{
		return;   /* 录音中不允许切换 */
	}
	AUDIO_Pause();

	s_seg_cur--;
	if (s_seg_cur < 0)
	{
		s_seg_cur = (int8_t)(s_seg_cnt - 1);
	}
	printf("Select prev -> ");
	AUDIO_SegPrintInfo(s_seg_cur);
}

/**
	* @brief  跳到第一段（KEY1 长按）
	* @param  无
	* @retval 无
	*/
void AUDIO_SegSelectFirst(void)
{
	if (s_seg_cnt == 0)
	{
		printf("No recordings yet (KEY2 to record)\r\n");
		return;
	}
	if (s_state == AUDIO_RECORDING)
	{
		return;   /* 录音中不允许切换 */
	}
	AUDIO_Pause();

	s_seg_cur = 0;
	printf("Select first -> ");
	AUDIO_SegPrintInfo(s_seg_cur);
}

/**
	* @brief  跳到最后一段（KEY4 长按）
	* @param  无
	* @retval 无
	*/
void AUDIO_SegSelectLast(void)
{
	if (s_seg_cnt == 0)
	{
		printf("No recordings yet (KEY2 to record)\r\n");
		return;
	}
	if (s_state == AUDIO_RECORDING)
	{
		return;   /* 录音中不允许切换 */
	}
	AUDIO_Pause();

	s_seg_cur = (int8_t)(s_seg_cnt - 1);
	printf("Select last -> ");
	AUDIO_SegPrintInfo(s_seg_cur);
}

/**
	* @brief  擦除全部已用段（开发/调试用）
	* @note   只擦段数据占用的区域（[0, 已擦除边界)），已擦除扇区跳过，
	*         避免在全新 8MB flash 上白等 90 秒
	* @param  无
	* @retval 无
	*/
void AUDIO_EraseAllFlash(void)
{
	uint32_t end;
	uint32_t a;
	uint8_t  b[16];
	uint32_t k;

	/* 停止播放（若有）并关闭 PWM/H 桥 */
	AUDIO_Pause();
	AUDIO_EndReadSession();

	end = s_erased_end;
	if (end > s_flash_size)
	{
		end = s_flash_size;
	}
	if (end == 0)
	{
		printf("Flash already empty\r\n");
		/* 段表也要清空并同步 EEPROM（工厂擦除场景） */
		s_seg_cnt = 0;
		s_seg_cur = -1;
		s_orphan_pending = 0;
		AUDIO_SegTableSave();
		return;
	}

	printf("Erasing used flash (%u KB)...\r\n", (unsigned int)(end / 1024));
	for (a = 0; a < end; a += 4096)
	{
		SPI_FLASH_BufferRead(b, a, 16);
		for (k = 0; k < 16; k++)
		{
			if (b[k] != 0xFF)
			{
				break;
			}
		}
		if (k == 16)
		{
			continue;   /* 已擦除扇区，跳过 */
		}
		SPI_FLASH_SectorErase(a);
		if ((((a / 4096) + 1) % 32 == 0) || (a + 4096 >= end))
		{
			printf("  %u%%\r\n", (unsigned int)((a + 4096) * 100 / end));
		}
	}

	s_seg_cnt = 0;
	s_seg_cur = -1;
	s_orphan_pending = 0;
	s_erased_end = 0;   /* 已全部擦除，高水位归零 */
	printf("All segments erased (%u KB)\r\n", (unsigned int)(end / 1024));

	/* 段表已清空：同步到 EEPROM */
	AUDIO_SegTableSave();
}

/**
	* @brief  开始录音（KEY2 第一次按下）
	* @note   在段表末尾开新段（扇区对齐、可变长）：
	*         新段位置 = 最后一段数据末尾的下一个扇区
	*         若已擦除区不足以覆盖单段最大长度，先阻塞擦除补齐
	*         （录音中不做扇区擦除——45ms 阻塞会溢出 512B FIFO 造成破音）
	* @param  无
	* @retval 无
	*/
void AUDIO_StartRecord(void)
{
	uint32_t seg_addr;
	uint32_t need_end;
	uint32_t a;

	/* 若测试模式开启，先关闭（测试模式会截获 ADC 样本，干扰录音） */
	if (s_test_mode)
	{
		s_test_mode = 0;
	}

	/* 录音要写 flash：先结束可能的播放连续读会话（CS 复位） */
	AUDIO_EndReadSession();

	/* 录音期间 TIM1 必须关闭（防止 PWM 干扰 ADC 采样） */
	SD_DAC_Disable();

	/* ---- 新段位置：段表末尾（扇区对齐） ---- */
	if (s_seg_cnt >= AUDIO_MAX_SEGMENTS)
	{
		printf("Too many segments (%u), erase flash to free space\r\n",
					 (unsigned int)AUDIO_MAX_SEGMENTS);
		return;
	}
	if (s_seg_cnt > 0)
	{
		seg_addr = AUDIO_AlignSector(s_segs[s_seg_cnt - 1].data_addr + s_segs[s_seg_cnt - 1].data_len);
	}
	else
	{
		seg_addr = 0;
	}

	/* ---- 确保 [seg_addr, need_end) 已擦除 ---- */
	need_end = AUDIO_AlignSector(seg_addr + AUDIO_SEG_HEADER_LEN + AUDIO_SEG_MAX_BYTES);
	if (need_end > s_flash_size)
	{
		need_end = s_flash_size;
	}

	/* 新段超出已擦除区：从高水位擦到 need_end（该区必为旧数据/非空白） */
	if (need_end > s_erased_end)
	{
		uint32_t cnt = 0;

		printf("Erasing flash for new segment (%u KB)...\r\n",
					 (unsigned int)((need_end - s_erased_end) / 1024));
		for (a = s_erased_end; a < need_end; a += 4096)
		{
			SPI_FLASH_SectorErase(a);
			cnt++;
			if ((cnt % 8 == 0) || (a + 4096 >= need_end))
			{
				printf("  %u%%\r\n",
							 (unsigned int)((a + 4096 - s_erased_end) * 100 / (need_end - s_erased_end)));
			}
		}
		s_erased_end = need_end;
	}

	/* 段表末尾有掉电残留：补擦 [seg_addr, s_erased_end) 中未擦除的扇区 */
	if (s_orphan_pending)
	{
		for (a = seg_addr; a < s_erased_end; a += 4096)
		{
			if (!AUDIO_SectorErased(a))
			{
				SPI_FLASH_SectorErase(a);
			}
		}
		s_orphan_pending = 0;
	}

	/* ---- 重新使能 ADC 与 EOC 中断（上次 StopRecord 已全部关闭）并等待就绪 ---- */
	ADC_ITConfig(ADC1, ADC_IT_EOC, ENABLE);   /* ★ 必须重新使能，否则 EOC 中断永久关闭、录不到数据 */
	ADC_Cmd(ADC1, ENABLE);

	/* 等待 ADC 就绪（ADRDY）。带超时保护：若上次 ADDIS 尚未清（禁用未完成）
	   或硬件异常，绝不阻塞死循环，超时打印错误后放弃本次录音 */
	{
		uint32_t tout = 100000;

		while ((!(ADC1->ISR & ADC_ISR_ADRDY)) && (tout > 0))
		{
			tout--;
		}
		if (tout == 0)
		{
			printf("ADC ready timeout: CR=0x%X ISR=0x%X state=%u\r\n",
						 (unsigned int)ADC1->CR, (unsigned int)ADC1->ISR, (unsigned int)s_state);
			return;
		}
	}

	/* ---- 初始化录音状态 ---- */
	s_seg_base   = seg_addr;
	s_flash_addr = seg_addr + AUDIO_SEG_HEADER_LEN;   /* 数据从段头后开始 */
	s_data_len   = 0;
	s_adc_ready  = 0;
	s_dbg_eoc_cnt = 0;
	s_dbg_tick_cnt = 0;
	s_dbg_ovf_cnt = 0;
	fifo_reset(&s_fifo);
	s_state = AUDIO_RECORDING;

	/* ⚠️ 不在此写段头占位！flash 只能 1→0：StopRecord 一次性写完整段头 */

	/* 丢弃前 16 个样本（ADC 启动稳定时间），避免首部异常波形 */
	s_warmup_cnt = AUDIO_WARMUP_SAMPLES;

	/* 记录录音开始时间（用于打印录制时长） */
	s_record_start_ms = hal_get_tick();

	/* 触发首次 ADC 转换（后续由 TIM6 8kHz 节拍触发） */
	ADC_StartOfConversion(ADC1);
}

/**
	* @brief  停止录音（KEY2 第二次按下）
	* @note   将 FIFO 剩余数据写 flash → 在段首写段头 → 入段表并自动选中
	* @param  无
	* @retval 无
	*/
void AUDIO_StopRecord(void)
{
	/* 全局共享 s_tmp(256B) 作暂存：先当 tmp 写数据，后用前 44B 当 wav_hdr
	   （两阶段不同时用，复用同一块省 RAM/栈） */
	uint8_t *tmp     = s_tmp;
	uint8_t *wav_hdr = s_tmp;   /* 复用同一缓冲 */
	uint32_t n;

	/* 写 flash 前结束可能的播放读会话 */
	AUDIO_EndReadSession();

	/* ★ 必须先停止采样，再清 FIFO！
		 否则 ADC 中断持续写 FIFO，清 FIFO 循环永不退出（死循环卡死） */
	/* 1. 关闭 ADC 中断与转换 */
	ADC_ITConfig(ADC1, ADC_IT_EOC, DISABLE);
	ADC_Cmd(ADC1, DISABLE);
	/* 等待禁用完成（硬件清零 ADDIS）：禁止在禁用过程中重新使能（ADEN 写入无效） */
	{
		uint32_t tout = 10000;

		while ((ADC1->CR & ADC_CR_ADDIS) && (tout > 0))
		{
			tout--;
		}
	}
	/* 2. 状态切回 IDLE，停止 TIM6 触发 ADC */
	s_state = AUDIO_IDLE;

	/* 录音结束：恢复 LED PWM 输出（录音期间静默防干扰 ADC） */
	LED_UI_RecordUnmute();

	/* 3. 将 FIFO 中剩余数据全部写入 flash（此时 ADC 已停止，无新数据） */
	while ((n = fifo_read(&s_fifo, tmp, sizeof(s_tmp))) > 0)
	{
		/* flash 已满：丢弃剩余，避免 24 位地址回绕覆盖已有段 */
		if (s_flash_addr >= s_flash_size)
		{
			printf("  [WARN] flash full, %u B dropped\r\n", (unsigned int)fifo_get_used(&s_fifo));
			break;
		}
		if (s_flash_addr + n > s_flash_size)
		{
			n = s_flash_size - s_flash_addr;
		}
		SPI_FLASH_BufferWrite(tmp, s_flash_addr, (uint16_t)n);
		s_flash_addr += n;
		s_data_len += n;
	}

	/* 调试诊断：0 字节录音时打印关键计数与状态
	   EOC 为 0 但 tick 增长 → ADC 触发不产生中断（使能/寄存器问题）
	   tick 也为 0 → TIM6 未走录音分支（s_state 状态问题） */
	if (s_data_len == 0)
	{
		printf("Nothing recorded (0 bytes): EOC=%u tick=%u fifo=%u state=%u CR=0x%X ISR=0x%X\r\n",
					 (unsigned int)s_dbg_eoc_cnt,
					 (unsigned int)s_dbg_tick_cnt,
					 (unsigned int)fifo_get_used(&s_fifo),
					 (unsigned int)s_state,
					 (unsigned int)ADC1->CR,
					 (unsigned int)ADC1->ISR);
		return;
	}

	/* 5. 在段首写标准 WAV 头（该区域录音前已擦除，只写一次） */
	AUDIO_WavHeaderBuild(wav_hdr, s_data_len);
	SPI_FLASH_BufferWrite(wav_hdr, s_seg_base, AUDIO_WAV_HEADER_LEN);

	/* 6. 更新段表，自动选中新段 */
	s_segs[s_seg_cnt].data_addr = s_seg_base + AUDIO_SEG_HEADER_LEN;
	s_segs[s_seg_cnt].data_len  = s_data_len;
	s_seg_cnt++;
	s_seg_cur = (int8_t)(s_seg_cnt - 1);

	/* 7. 段表写片内 EEPROM（上电免扫描） */
	AUDIO_SegTableSave();

	/* 8. 打印录制时长（s_data_len 字节 → 采样数 → 秒） */
	printf("Recorded seg%u: %u samples = %u.%03u s\r\n",
				 (unsigned int)s_seg_cur,
				 (unsigned int)(s_data_len / AUDIO_BYTES_PER_SAMPLE),
				 (unsigned int)((s_data_len / AUDIO_BYTES_PER_SAMPLE) / AUDIO_SAMPLE_RATE),
				 (unsigned int)((s_data_len / AUDIO_BYTES_PER_SAMPLE) % AUDIO_SAMPLE_RATE) * 1000 / AUDIO_SAMPLE_RATE);

	/* 9. 诊断：FIFO 溢出量（dropped>0 表示录音丢样本 → 会断续失真）
	   EOC = ADC 采到的样本数；dropped = 因 FIFO 满被丢弃的样本数 */
	if (s_dbg_ovf_cnt != 0)
	{
		printf("  [WARN] FIFO overflow: %u/%u samples dropped\r\n",
					 (unsigned int)s_dbg_ovf_cnt,
					 (unsigned int)s_dbg_eoc_cnt);
	}
}

/**
	* @brief  导出 WAV 数据块：读 flash 指定地址的数据经串口发送（KEY4 用）
	* @note   直接发原始字节（不经 printf 格式化），电脑端串口工具
	*         接收保存为 .wav 即可播放
	* @param  buf：接收缓冲
	* @param  addr：flash 读取地址
	* @param  len：字节数
	* @retval 无
	*/
void AUDIO_ExportWavBlock(uint8_t *buf, uint32_t addr, uint16_t len)
{
	SPI_FLASH_BufferRead(buf, addr, len);
	Usart_SendData(DEBUG_USARTx, buf, len);
}

/**
	* @brief  导出 WAV 文件（当前选中段）
	* @note   flash 中每段就是标准 WAV（44B 头 + PCM），直接原样发送
	*         （段起始 = data_addr - 44 字节头），无需重新构建。
	*         ⚠️ 二进制输出走 USART（1Mbps），大段需较长时间；
	*         电脑端需用串口工具（如 XCOM/PuTTY）以原始二进制模式接收。
	* @param  无
	* @retval 无
	*/
void AUDIO_DumpWav(void)
{
	/* 用全局共享 s_tmp 作暂存（256B 分块读，栈上不放大数组） */
	uint8_t *buf = s_tmp;
	uint32_t seg_addr;
	uint32_t addr;
	uint32_t total;
	uint32_t remain;

	if ((s_seg_cur < 0) || (s_seg_cur >= (int8_t)s_seg_cnt))
	{
		printf("\r\n--- NO RECORDING ---\r\n");
		return;
	}

	/* 段起始 = 数据地址 - 44 字节 WAV 头；总长 = 44 + data_len */
	seg_addr = s_segs[s_seg_cur].data_addr - AUDIO_WAV_HEADER_LEN;
	total = AUDIO_WAV_HEADER_LEN + s_segs[s_seg_cur].data_len;

	/* 原样发送整段（WAV 头 + 数据） */
	addr = seg_addr;
	remain = total;
	while (remain > 0)
	{
		uint16_t chunk = (remain >= AUDIO_FIFO_SIZE) ? AUDIO_FIFO_SIZE : (uint16_t)remain;
		AUDIO_ExportWavBlock(buf, addr, chunk);
		addr += chunk;
		remain -= chunk;
	}
}

/**
	* @brief  播放初始化（选中当前段 + 设模式）
	* @param  loop：1=循环播放，0=播放一次
	* @retval 无
	*/
static void AUDIO_PlayInit(uint8_t loop)
{
	/* 结束可能残留的读会话（上次播放被中断等情况），CS 复位 */
	AUDIO_EndReadSession();

	/* 无选中段则无法播放 */
	if ((s_seg_cur < 0) || (s_seg_cur >= (int8_t)s_seg_cnt))
	{
		s_data_len = 0;
		return;
	}

	/* 从段表取当前段参数（无需读 flash） */
	s_data_len = s_segs[s_seg_cur].data_len;
	if (s_data_len == 0)
	{
		return;
	}

	/* 初始化播放状态 */
	s_play_loop = loop;
	s_flash_addr = s_segs[s_seg_cur].data_addr;
	s_play_total = s_data_len / AUDIO_BYTES_PER_SAMPLE;   /* 样本总数 */
	s_play_pos = 0;
	fifo_reset(&s_fifo);

	/* 播放软启动：音量从 0 开始，fade-in 期间逐步升到 SD_PLAY_VOLUME
	   （避免 H 桥瞬间满幅电流冲击电源） */
	s_play_vol = 0;

	/* 开启 TIM1 调制输出 + H 桥（PD3 高） */
	SD_DAC_Enable();

	s_state = AUDIO_PLAYING;
}

/**
	* @brief  开始播放（KEY3 短按）：播放一次，播完自动停止
	* @param  无
	* @retval 无
	*/
void AUDIO_StartPlayOnce(void)
{
	AUDIO_PlayInit(0);
}

/**
	* @brief  开始循环播放（KEY3 长按）：播完回开头继续
	* @param  无
	* @retval 无
	*/
void AUDIO_StartPlayLoop(void)
{
	AUDIO_PlayInit(1);
}

/**
	* @brief  暂停播放（播放中按 KEY1）
	* @note   关闭 PD3（H 桥）和 PWM 输出，保证 ADC 采样质量
	* @param  无
	* @retval 无
	*/
void AUDIO_Pause(void)
{
	/* 关闭 TIM1 调制输出（计数器/中断/主输出全停，非 PLAYING 不开） */
	/* 关闭 H 桥（PD3 低） */
	SD_DAC_Disable();

	/* 结束播放连续读会话（CS 拉高） */
	AUDIO_EndReadSession();

	s_state = AUDIO_IDLE;
}

/**
	* @brief  结束播放连续读会话（CS 拉高，复位会话标志）
	* @note   录音/擦除/暂停/切换状态前调用，避免 CS 长期拉低干扰其他 SPI 操作
	* @param  无
	* @retval 无
	*/
static void AUDIO_EndReadSession(void)
{
	if (s_rd_session)
	{
		SPI_FLASH_BurstReadStop();
		s_rd_session = 0;
	}
}

/**
	* @brief  主循环轮询：处理 Flash 读写
	* @note   录音：缓冲满 256B 时页写；播放：缓冲空时读下一块
	* @param  无
	* @retval 无
	*/
void AUDIO_Process(void)
{
	/* 用全局共享 s_tmp(256B) 作暂存 */
	uint8_t *tmp = s_tmp;
	uint32_t n;

	/* ---- 录音：FIFO 有数据则读并写 flash ---- */
	if (s_state == AUDIO_RECORDING)
	{
		/* 每次最多搬 256B（一页）到 flash
		   ⚠️ 必须用 sizeof(s_tmp)（=256）而非 sizeof(tmp)——tmp 是指针，
		   sizeof 指针只有 4 字节，会导致每次只搬 4B：SPI Flash 页编程
		   的开销（tPP≈0.7ms，与数据量无关）远大于搬 4B 耗时，写入吞吐
		   掉到 ~5.7KB/s，撑不住 8kHz×2B=16KB/s → FIFO 持续溢出丢样本
		   → 录音断续/失真（而正弦测试不经此路径，所以听起来正常） */
		n = fifo_read(&s_fifo, tmp, sizeof(s_tmp));
		if (n > 0)
		{
			/* flash 已写满：自动停止（避免地址回绕覆盖已有段） */
			if (s_flash_addr + n > s_flash_size)
			{
				printf("Flash full, recording stopped\r\n");
				AUDIO_StopRecord();
				return;
			}
			SPI_FLASH_BufferWrite(tmp, s_flash_addr, (uint16_t)n);
			s_flash_addr += n;
			s_data_len += n;

			/* 达到单段最大容量则自动停止 */
			if (s_data_len >= AUDIO_SEG_MAX_BYTES)
			{
				printf("Segment reached max capacity (%u s)\r\n",
							 (unsigned int)AUDIO_DURATION_S);
				AUDIO_StopRecord();
			}
		}
	}
	/* ---- 播放：FIFO 有空间则从 flash 读入 ---- */
	else if (s_state == AUDIO_PLAYING)
	{
		uint32_t remain_bytes;
		uint32_t total_bytes;

		/* 总字节数 = 样本总数 × 每样本字节数 */
		total_bytes = s_play_total * AUDIO_BYTES_PER_SAMPLE;

		/* 只要有 ≥1 页（256B）空间就连续填充，尽量保持 FIFO 满载，
		   避免 8kHz 消费把 FIFO 读空（underflow） */
		while (fifo_get_free(&s_fifo) >= 256)
		{
			/* ★ s_play_pos 按字节精确计数，remain = 总字节 - 已播字节 */
			remain_bytes = total_bytes - s_play_pos;

			/* 播放完毕 */
			if (remain_bytes == 0)
			{
				if (s_play_loop)
				{
					/* 循环：结束会话回当前段开头（下一次循环重新发命令+地址） */
					AUDIO_EndReadSession();
					s_play_pos = 0;
					s_flash_addr = s_segs[s_seg_cur].data_addr;
					remain_bytes = total_bytes;
				}
				else
				{
					/* 单次播放：播完自动停止（关 H 桥/PWM，回 IDLE） */
					AUDIO_Pause();
					LED_UI_SetMode(LED_UI_IDLE);   /* 播放结束：LED 回空闲呼吸 */
					printf("Playback finished (seg%u, %u.%03u s)\r\n",
								 (unsigned int)s_seg_cur,
								 (unsigned int)(s_play_total / AUDIO_SAMPLE_RATE),
								 (unsigned int)(s_play_total % AUDIO_SAMPLE_RATE) * 1000 / AUDIO_SAMPLE_RATE);
					return;
				}
			}

			/* 本块大小：一页（256B）或剩余量 */
			n = (remain_bytes > 256) ? 256 : remain_bytes;

			/* 会话未激活：开始连续读（CS 拉低 + 0x03 命令 + 起始地址） */
			if (!s_rd_session)
			{
				SPI_FLASH_BurstReadStart(s_flash_addr);
				s_rd_session = 1;
			}

			/* 连续读 n 字节（CS 保持低，地址自动递增）→ 写入播放 FIFO */
			SPI_FLASH_BurstReadBytes(tmp, (uint16_t)n);
			fifo_write(&s_fifo, tmp, n);

			s_flash_addr += n;
			s_play_pos += n;   /* ★ 按字节计数，杜绝整除丢字节 */
		}
	}
}

/**
	* @brief  开启 ADC 测试模式：TIM6 8kHz 触发 ADC，EOC 存原始值
	* @note   仅用于排查录音问题：main 循环打印 g_adc_test_raw
	* @param  无
	* @retval 无
	*/
void AUDIO_TestADC_Start(void)
{
	s_test_mode = 1;
	g_adc_test_new = 0;
	g_adc_test_raw = 0;
	/* 使能 ADC EOC 中断与 ADC */
	ADC_ITConfig(ADC1, ADC_IT_EOC, ENABLE);
	ADC_Cmd(ADC1, ENABLE);
	/* 触发首次转换（后续由 TIM6 8kHz 节拍触发） */
	ADC_StartOfConversion(ADC1);
}

/**
	* @brief  关闭 ADC 测试模式
	* @param  无
	* @retval 无
	*/
void AUDIO_TestADC_Stop(void)
{
	s_test_mode = 0;
	ADC_ITConfig(ADC1, ADC_IT_EOC, DISABLE);
	ADC_Cmd(ADC1, DISABLE);
}

/**
	* @brief  ADC 转换完成中断回调（录音时调用）
	* @note   硬件左对齐：ADC 已配置 ALIGN=1，读回值 = 12-bit<<4（0x0000~0xFFF0），
	*         直接作为 16-bit 左对齐样本存入录音缓冲（无需软件移位）
	* @param  无
	* @retval 无
	*/
void AUDIO_OnADCEOC(void)
{
	uint16_t adc_val;
	int16_t  s16;

	/* ADC 原始 12-bit 值（0~4095），中心 2048 = 静音 */
	adc_val = (uint16_t)ADC_GetConversionValue(ADC1);

	/* ADC 测试模式：保存偏移后的值供 main 打印（-2048~+2047） */
	if (s_test_mode)
	{
		g_adc_test_raw = (int16_t)adc_val - 2048;
		g_adc_test_new = 1;
		return;
	}

	if (s_state == AUDIO_RECORDING) {
		/* 预热期：丢弃样本（ADC 启动稳定） */
		if (s_warmup_cnt > 0) {
			s_warmup_cnt--;
		} else {
			s_dbg_eoc_cnt++;
#if (AUDIO_BITS_PER_SAMPLE == 16)
			/* ★ 12-bit ADC → 16-bit 有符号 i16（标准 WAV PCM）：
			   s16 = (adc << 4) - 0x8000
			   → 静音(2048) = 0，满量程 ±32768，双极性 */
			s16 = (int16_t)(((int32_t)adc_val << 4) - 0x8000);
			if (fifo_write(&s_fifo, &s16, 2) != 2)
			{
				s_dbg_ovf_cnt++;   /* FIFO 满：样本被丢弃（应恒为 0） */
			}
#else  /* 8-bit */
			uint8_t s8 = (uint8_t)(((int32_t)adc_val >> 4) - 128);   /* 8-bit 双极性 */
			if (fifo_write(&s_fifo, &s8, 1) != 1)
			{
				s_dbg_ovf_cnt++;
			}
#endif
		}
	}
	s_adc_ready = 0;
}

/**
	* @brief  TIM6 8kHz 节拍回调（由 hk32f030m_it.c 的 TIM6_IRQHandler 调用）
	* @note   按状态分发：
	*         提示音模式：输出 ToneGen 正弦样本到 g_play_current
	*         录音/测试：触发 ADC 转换（EOC 中断存样本）
	*         播放：从 FIFO 取样本到 g_play_current + fade-in 音量爬升
	* @param  无
	* @retval 无
	*/
void AUDIO_OnTIM6Tick(void)
{
	if (s_tone_active)
	{
		/* 提示音：ToneGen 正弦 → g_play_current（TIM1 调制直接使用） */
		g_play_current = (int16_t)(((int32_t)ToneGen_NextSample() * SD_PLAY_VOLUME) / 100);
	}
	else if (s_test_mode || (s_state == AUDIO_RECORDING))
	{
		/* 录音/测试：触发 ADC 转换（EOC 中断负责存样本） */
		s_dbg_tick_cnt++;   /* 诊断：TIM6 触发计数 */
		ADC_StartOfConversion(ADC1);
	}
	else if (s_state == AUDIO_PLAYING)
	{
		/* 播放：从 FIFO 取样本存入 g_play_current（TIM1 调制中断使用）
		   无条件更新：不能过滤 0（静音样本=0 是合法值，过滤会错误保持旧值） */
		g_play_current = AUDIO_GetPlaySample();

		/* 播放软启动：音量按 8kHz 节拍从 0 线性升到 SD_PLAY_VOLUME，
		   约 SD_FADE_IN_MS 毫秒爬升，缓解 H 桥启动电流冲击 */
		if (s_play_vol < SD_PLAY_VOLUME)
		{
			s_play_vol++;
		}
	}
}

/**
	* @brief  提示音播放中标志（TIM1 调制中断判断用）
	* @retval 1=提示音播放中
	*/
uint8_t AUDIO_ToneActive(void)
{
	return s_tone_active;
}

/**
	* @brief  喇叭播放正弦提示音（阻塞 ms 毫秒）
	* @note   通过 ToneGen 输出指定频率正弦波，走 Σ-Δ 调制 → H 桥。
	*         音量用 SD_PLAY_VOLUME（与播放一致），避免电流冲击复位。
	*         用于工厂擦除确认音等。
	* @param  ms：播放时长（毫秒，阻塞）
	* @param  freq_hz：频率（如 1000 = 1kHz）
	* @retval 无
	*/
void AUDIO_PlayTone(uint32_t ms, uint16_t freq_hz)
{
	/* 结束可能的播放连续读会话 + 关闭 H 桥（复位输出状态） */
	AUDIO_EndReadSession();
	SD_DAC_Disable();

	/* 设置频率并进入提示音模式（TIM6 节拍开始输出 ToneGen 样本） */
	ToneGen_SetFreq(freq_hz);
	ToneGen_Reset();
	s_tone_active = 1;

	/* 开启 TIM1 调制 + H 桥 */
	SD_DAC_Enable();

	/* 阻塞播放（中断继续运行，驱动喇叭） */
	delay_ms(ms);

	/* 停止输出 */
	SD_DAC_Disable();
	s_tone_active = 0;
}

/**
	* @brief  TIM1 调制中断取当前播放样本
	* @note   由 TIM6 8kHz 节拍预先取出样本（g_play_current），
	*         TIM1 调制中断（Σ-Δ 250kHz / 直接 PWM 8kHz）直接使用该值，
	*         无需访问 FIFO（避免速率不匹配）
	* @param  无
	* @retval 当前 16-bit 播放样本
	*/
int16_t AUDIO_GetPlaySample(void)
{
	if (s_state == AUDIO_PLAYING)
	{
#if (AUDIO_BITS_PER_SAMPLE == 16)
		int16_t s16;
		/* 从播放 FIFO 直接读 2 字节（小端 16-bit） */
		if (fifo_read(&s_fifo, &s16, 2) == 2)
		{
			/* ★ flash 存的就是 16-bit 有符号 i16（静音=0，双极性），
			   无需转换，直接作为 Q15 播放样本 */
			int32_t s = (int32_t)s16;
			/* ★ 音量衰减（s_play_vol 0~SD_PLAY_VOLUME，fade-in + 全局音量） */
			s = (s * s_play_vol) / SD_PLAY_VOLUME;
			return (int16_t)s;
		}
#else  /* 8-bit */
		uint8_t s8;
		/* 从播放 FIFO 读 1 字节（8-bit 双极性样本，静音=0） */
		if (fifo_read(&s_fifo, &s8, 1) == 1)
		{
			int32_t s = ((int32_t)(int8_t)s8) << 8;   /* 双极性 8-bit → Q15 */
			/* 音量衰减 */
			s = (s * s_play_vol) / SD_PLAY_VOLUME;
			return (int16_t)s;
		}
#endif
		/* ⚠️ 不在 8kHz 中断内打印 underflow：阻塞式 printf 会占用大量
		   CPU，导致 main 循环来不及填充 FIFO，反而加重下溢。
		   短暂静音由 FIFO 缓冲吸收，main 循环会及时补充 */
	}
	return 0;
}

/*********************************************END OF FILE**********************/
