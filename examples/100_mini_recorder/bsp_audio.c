/**
	******************************************************************************
	* @file    bsp_audio.c
	* @author  HK32F030M_SDK
	* @brief   录音/播放板级支持包源码
	* @note    录音：TIM6 8kHz 节拍触发 ADC → EOC 中断读 12-bit → 16-bit 左对齐
	*                → RAM 缓冲（256B）→ 满则页写 SPI Flash
	*          播放：主循环从 Flash 读 256B 到缓冲 → TIM1 调制中断按节拍取样本
	*                → Σ-Δ 调制 → 互补 PWM（PD2/PB4）→ H 桥
	*          状态机：IDLE / RECORDING / PLAYING
	******************************************************************************
	*/

#include "bsp_audio.h"
#include "bsp_sd_dac.h"
#include "sigma_delta.h"
#include "bsp_delay.h"
#include "bsp_usart.h"   /* Usart_SendByte：WAV 二进制导出 */

/* ============================ 全局状态 ================================= */
static volatile AudioState s_state = AUDIO_IDLE;

/* Flash 读写状态 */
static uint32_t s_flash_addr;       /* 当前读写地址 */
static uint32_t s_data_len;         /* 录音数据总长度（字节） */

/* ============================ FIFO（录音/播放共用） ===================== */
/* 录音与播放不会同时进行，共用同一 FIFO：
	 录音：ADC 中断写，main 循环读（→ flash）
	 播放：main 循环写（← flash），TIM1 中断读（→ 样本输出） */
static uint8_t  s_fifo_pool[AUDIO_FIFO_SIZE];
static fifo_t   s_fifo;

/* 播放状态 */
static uint32_t s_play_total;                   /* 播放总样本数 */
static uint32_t s_play_pos;                     /* 已播样本数 */
volatile int16_t g_play_current = 0;            /* 当前播放样本（TIM6 8kHz 更新，TIM1 使用） */

/* 播放模式：0=单次（播完自动停止），1=循环 */
static uint8_t s_play_loop = 0;

/* 播放连续读会话：CS 保持拉低连续读 flash（W25Q 地址自动递增），
   仅在播放完毕回开头时才重新发命令+起始地址 */
static uint8_t s_rd_session = 0;                /* 1=突发读会话已激活（CS 拉低且已发命令+地址） */
static void AUDIO_EndReadSession(void);          /* 前向声明 */

/* ADC 采样状态 */
static volatile uint8_t s_adc_ready = 0;        /* 新样本就绪标志 */
static volatile uint8_t s_warmup_cnt = 0;       /* ADC 预热剩余样本数（丢弃） */
static uint32_t s_record_start_ms = 0;          /* 录音开始时间戳（hal_get_tick，ms） */

/* ADC 测试模式（main 打印原始值排查录音问题） */
volatile uint16_t g_adc_test_raw = 0;   /* 最新 12-bit 原始 ADC 值 */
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

/**
	* @brief  从 WAV 头解析音频数据长度（字节）
	* @note   读 flash 前 44 字节，取 data 块 Subchunk2Size（偏移 40）
	* @param  len_buf：已读出的 44 字节头
	* @retval 数据长度（字节）
	*/
static uint32_t AUDIO_WavGetDataLen(const uint8_t *len_buf)
{
	/* 校验 RIFF/WAVE 标记，防止读出垃圾 */
	if (len_buf[0] != 'R' || len_buf[8] != 'W' || len_buf[12] != 'f' || len_buf[36] != 'd')
	{
		return 0;
	}
	return (uint32_t)len_buf[40]
			| ((uint32_t)len_buf[41] << 8)
			| ((uint32_t)len_buf[42] << 16)
			| ((uint32_t)len_buf[43] << 24);
}

/**
	* @brief  初始化录音播放模块
	* @note   初始化 SPI Flash 并打印 JEDEC ID，判断 Flash 是否连接正常
	* @param  无
	* @retval 无
	*/
void AUDIO_Init(void)
{
	uint32_t id;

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
	}
	else
	{
		/* 制造商字节（高 8 位）：0x1C = HK/Micron, 0xEF = Winbond, 0xC2 = Macronix */
		printf("  Manufacturer: 0x%02X, Device: 0x%02X%02X\r\n",
					 (unsigned int)((id >> 16) & 0xFF),
					 (unsigned int)((id >> 8) & 0xFF),
					 (unsigned int)(id & 0xFF));
		printf("  Flash OK\r\n");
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

/**
	* @brief  擦除录音区（KEY1）
	* @note   只擦已录音数据占用的扇区，节约时间：
	*         读长度头 → 数据长度 → 占用扇区数 = ceil(数据/4KB) + 1（长度头扇区）
	* @param  无
	* @retval 无
	*/
void AUDIO_EraseFlash(void)
{
	uint8_t  wav_hdr[AUDIO_WAV_HEADER_LEN];
	uint32_t data_len;
	uint32_t sectors;
	uint32_t i;

	/* 停止播放（若有）并关闭 PWM/H 桥 */
	AUDIO_Pause();

	/* 读 WAV 头解析数据长度 */
	SPI_FLASH_BufferRead(wav_hdr, 0, AUDIO_WAV_HEADER_LEN);
	data_len = AUDIO_WavGetDataLen(wav_hdr);

	/* 未录音（无有效 WAV 头）→ 无扇区可擦 */
	if (data_len == 0 || data_len >= AUDIO_MAX_BYTES)
	{
		printf("No recording to erase\r\n");
		return;
	}

	/* 占用扇区 = WAV 头所在的扇区 0 起，到数据末尾所在扇区：
	       数据起始 0x00002C，结束 0x00002C+data_len
	       扇区数 = (数据起始 + 数据长度 + 4095) / 4096 */
	sectors = (AUDIO_DATA_ADDR + data_len + 4095) / 4096;
	printf("Erasing %u sector(s) for %u KB recording...\r\n",
		(unsigned int)sectors, (unsigned int)((data_len + 1023) / 1024));

	/* 只擦录音占用的扇区（从 0 开始，4KB 对齐），每 8 个扇区打印进度 */
	for (i = 0; i < sectors; i++)
	{
		SPI_FLASH_SectorErase((uint32_t)i * 4096);
		if ((i + 1) % 8 == 0 || (i + 1) == sectors)
		{
			printf("  Erase %u/%u (%u%%)\r\n",
				(unsigned int)(i + 1), (unsigned int)sectors,
				(unsigned int)((i + 1) * 100 / sectors));
		}
	}

	printf("Flash erased, ready to record (press KEY2 to start)\r\n");
}

/**
	* @brief  擦除全部音频数据（KEY1 长按）
	* @note   擦除整个录音区（79 扇区 = 320KB+4B），无论是否录过音
	*         用时较长（SPI Flash 4KB 扇区擦除约 45ms × 79 ≈ 3.6s），
	*         擦除期间阻塞，每 16 扇区打印进度
	* @param  无
	* @retval 无
	*/
void AUDIO_EraseAllFlash(void)
{
	uint32_t i;

	/* 停止播放（若有）并关闭 PWM/H 桥 */
	AUDIO_Pause();

	printf("Erasing ALL %u sectors (%u KB)...\r\n",
		(unsigned int)AUDIO_SECTOR_CNT, (unsigned int)(AUDIO_MAX_BYTES / 1024));

	/* 擦除全部 79 扇区，每 16 扇区打印进度（RTT 缓冲仅 256B，打印精简） */
	for (i = 0; i < AUDIO_SECTOR_CNT; i++)
	{
		SPI_FLASH_SectorErase((uint32_t)i * 4096);
		if ((i + 1) % 16 == 0 || (i + 1) == AUDIO_SECTOR_CNT)
		{
			printf("  %u/%u (%u%%)\r\n",
				(unsigned int)(i + 1), (unsigned int)AUDIO_SECTOR_CNT,
				(unsigned int)((i + 1) * 100 / AUDIO_SECTOR_CNT));
		}
	}

	printf("ALL flash erased (%u sectors)\r\n", (unsigned int)AUDIO_SECTOR_CNT);
}

/**
	* @brief  开始录音（KEY2 第一次按下）
	* @note   需先执行 AUDIO_EraseFlash；初始化录音地址，开始 ADC 采样
	* @param  无
	* @retval 无
	*/
void AUDIO_StartRecord(void)
{
	/* 若测试模式开启，先关闭（测试模式会截获 ADC 样本，干扰录音） */
	if (s_test_mode)
	{
		s_test_mode = 0;
	}

	/* 录音要写 flash：先结束可能的播放连续读会话（CS 复位） */
	AUDIO_EndReadSession();

	/* 录音期间 TIM1 必须关闭（防止 PWM 干扰 ADC 采样） */
	SD_DAC_Disable();

	/* 重新使能 ADC 与 EOC 中断（上次 StopRecord 已全部关闭）并等待就绪 */
	ADC_ITConfig(ADC1, ADC_IT_EOC, ENABLE);   /* ★ 必须重新使能，否则 EOC 中断永久关闭、录不到数据 */
	ADC_Cmd(ADC1, ENABLE);
	while (!(ADC1->ISR & ADC_ISR_ADRDY));   /* 等待 ADC 就绪 */

	/* 初始化录音状态 */
	s_flash_addr = AUDIO_DATA_ADDR;
	s_data_len = 0;
	s_adc_ready = 0;
	fifo_reset(&s_fifo);
	s_state = AUDIO_RECORDING;

	/* ⚠️ 不在此写 WAV 头占位！
	   SPI Flash 只能 1→0 不能 0→1：先写 data_len=0 的占位头，
	   StopRecord 回写真实长度时 0 无法变成非 0，头就写坏了。
	   录音前已擦除（全 0xFF），StopRecord 一次性写完整头即可 */

	/* 丢弃前 16 个样本（ADC 启动稳定时间），避免首部异常波形 */
	s_warmup_cnt = AUDIO_WARMUP_SAMPLES;

	/* 记录录音开始时间（用于打印录制时长） */
	s_record_start_ms = hal_get_tick();

	/* 触发首次 ADC 转换（后续由 TIM6 8kHz 节拍触发） */
	ADC_StartOfConversion(ADC1);
}

/**
	* @brief  停止录音（KEY2）
	* @note   回写 WAV 头（RIFF/data size），关闭 ADC 中断
	* @param  无
	* @retval 无
	*/
void AUDIO_StopRecord(void)
{
	uint8_t wav_hdr[AUDIO_WAV_HEADER_LEN];
	uint8_t tmp[256];
	uint32_t n;

	/* 写 flash 前结束可能的播放读会话 */
	AUDIO_EndReadSession();

	/* ★ 必须先停止采样，再清 FIFO！
		 否则 ADC 中断持续写 FIFO，清 FIFO 循环永不退出（死循环卡死） */
	/* 1. 关闭 ADC 中断与转换 */
	ADC_ITConfig(ADC1, ADC_IT_EOC, DISABLE);
	ADC_Cmd(ADC1, DISABLE);
	/* 2. 状态切回 IDLE，停止 TIM6 触发 ADC */
	s_state = AUDIO_IDLE;

	/* 3. 将 FIFO 中剩余数据全部写入 flash（此时 ADC 已停止，无新数据） */
	while ((n = fifo_read(&s_fifo, tmp, sizeof(tmp))) > 0)
	{
		SPI_FLASH_BufferWrite(tmp, s_flash_addr, (uint16_t)n);
		s_flash_addr += n;
		s_data_len += n;
	}

	/* 4. 回写 WAV 头（更新 RIFF size 与 data size） */
	AUDIO_WavHeaderBuild(wav_hdr, s_data_len);
	SPI_FLASH_BufferWrite(wav_hdr, 0, AUDIO_WAV_HEADER_LEN);

	/* 5. 打印录制时长（s_data_len 字节 → 采样数 → 秒） */
	printf("Recorded %u samples = %u.%03u s\r\n",
				 (unsigned int)(s_data_len / AUDIO_BYTES_PER_SAMPLE),
				 (unsigned int)((s_data_len / AUDIO_BYTES_PER_SAMPLE) / AUDIO_SAMPLE_RATE),
				 (unsigned int)((s_data_len / AUDIO_BYTES_PER_SAMPLE) % AUDIO_SAMPLE_RATE) * 1000 / AUDIO_SAMPLE_RATE);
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
	* @brief  导出 WAV 文件（KEY4）
	* @note   将 flash 中完整 WAV（44 字节头 + 音频数据）按原始二进制经串口
	*         发送到电脑，直接保存为 .wav 即可播放（无需转换）。
	*         ⚠️ 二进制输出走 USART（波特率 115200），320KB 约需 28 秒；
	*         电脑端需用串口工具（如 XCOM/PuTTY）以原始二进制模式接收。
	* @param  无
	* @retval 无
	*/
void AUDIO_DumpWav(void)
{
	uint8_t  buf[AUDIO_FIFO_SIZE];
	uint8_t  wav_hdr[AUDIO_WAV_HEADER_LEN];
	uint32_t addr;
	uint32_t remain;
	uint32_t total;

	/* 从 WAV 头解析数据长度 */
	SPI_FLASH_BufferRead(wav_hdr, 0, AUDIO_WAV_HEADER_LEN);
	total = AUDIO_WavGetDataLen(wav_hdr);
	if (total == 0)
	{
		printf("\r\n--- NO RECORDING ---\r\n");
		return;
	}

	// printf("\r\n--- WAV EXPORT: %u bytes (%u samples, %u Hz %u-bit) ---\r\n",
	// 		(unsigned int)(AUDIO_WAV_HEADER_LEN + total),
	// 		(unsigned int)(total / AUDIO_BYTES_PER_SAMPLE),
	// 		(unsigned int)AUDIO_SAMPLE_RATE,
	// 		(unsigned int)AUDIO_BITS_PER_SAMPLE);

	/* 先发 44 字节 WAV 头 */
	AUDIO_ExportWavBlock(buf, 0, AUDIO_WAV_HEADER_LEN);

	/* 再发音频数据（从 AUDIO_DATA_ADDR 起） */
	addr = AUDIO_DATA_ADDR;
	remain = total;
	while (remain > 0)
	{
		uint16_t chunk = (remain >= AUDIO_FIFO_SIZE) ? AUDIO_FIFO_SIZE : (uint16_t)remain;
		AUDIO_ExportWavBlock(buf, addr, chunk);
		addr += chunk;
		remain -= chunk;
	}

	// printf("\r\n--- WAV EXPORT DONE ---\r\n");
}

/**
	* @brief  开始循环播放（KEY3）
	* @note   读取长度头，初始化播放地址与缓冲
	* @param  无
	* @retval 无
	*/
/**
	* @brief  播放初始化（读长度头 + 设模式）
	* @param  loop：1=循环播放，0=播放一次
	* @retval 无
	*/
static void AUDIO_PlayInit(uint8_t loop)
{
	uint8_t wav_hdr[AUDIO_WAV_HEADER_LEN];

	/* 结束可能残留的读会话（上次播放被中断等情况），CS 复位 */
	AUDIO_EndReadSession();

	/* 读 WAV 头解析数据长度 */
	SPI_FLASH_BufferRead(wav_hdr, 0, AUDIO_WAV_HEADER_LEN);
	s_data_len = AUDIO_WavGetDataLen(wav_hdr);

	/* 无录音数据则不播放：长度 0（无有效 WAV 头/已擦除） */
	if (s_data_len == 0 || s_data_len >= AUDIO_MAX_BYTES)
	{
		return;
	}

	/* 初始化播放状态 */
	s_play_loop = loop;
	s_flash_addr = AUDIO_DATA_ADDR;
	s_play_total = s_data_len / AUDIO_BYTES_PER_SAMPLE;   /* 样本总数 */
	s_play_pos = 0;
	fifo_reset(&s_fifo);

	/* 使能 H 桥（PD3 高） */
	GPIO_SetBits(GPIOD, GPIO_Pin_3);

	/* 开启 TIM1 调制输出（仅 PLAYING 状态 TIM1 运行） */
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
	SD_DAC_Disable();

	/* 关闭 H 桥（PD3 低） */
	GPIO_ResetBits(GPIOD, GPIO_Pin_3);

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
	uint8_t tmp[256];
	uint32_t n;

	/* ---- 录音：FIFO 有数据则读并写 flash ---- */
	if (s_state == AUDIO_RECORDING)
	{
		/* 每次最多搬 256B（一页）到 flash */
		n = fifo_read(&s_fifo, tmp, sizeof(tmp));
		if (n > 0)
		{
			SPI_FLASH_BufferWrite(tmp, s_flash_addr, (uint16_t)n);
			s_flash_addr += n;
			s_data_len += n;

			/* 达到最大容量则自动停止 */
			if (s_data_len >= AUDIO_MAX_BYTES)
			{
				printf("Recording reached max capacity (%u s)\r\n",
							 (unsigned int)AUDIO_DURATION_S);
				AUDIO_StopRecord();
			}
		}
	}
	/* ---- 播放：FIFO 有空间则从 flash 读入 ---- */
	else if (s_state == AUDIO_PLAYING)
	{
		uint32_t remain_bytes;

		/* 只要有 ≥1 页（256B）空间就连续填充，尽量保持 FIFO 满载，
		   避免 8kHz 消费把 FIFO 读空（underflow） */
		while (fifo_get_free(&s_fifo) >= 256)
		{
			remain_bytes = s_play_total * AUDIO_BYTES_PER_SAMPLE - s_play_pos * AUDIO_BYTES_PER_SAMPLE;

			/* 播放完毕 */
			if (remain_bytes == 0)
			{
				if (s_play_loop)
				{
					/* 循环：结束会话回开头（下一次循环重新发命令+地址） */
					AUDIO_EndReadSession();
					s_play_pos = 0;
					s_flash_addr = AUDIO_DATA_ADDR;
					remain_bytes = s_play_total * AUDIO_BYTES_PER_SAMPLE;
				}
				else
				{
					/* 单次播放：播完自动停止（关 H 桥/PWM，回 IDLE） */
					AUDIO_Pause();
					printf("Playback finished\r\n");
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
			s_play_pos += n / AUDIO_BYTES_PER_SAMPLE;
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
	uint16_t raw;

	/* 硬件左对齐：12-bit 数据已在高 12 位（0x0000~0xFFF0），无需 <<4 */
	raw = (uint16_t)ADC_GetConversionValue(ADC1);
	raw <<= 4;

	if (s_state == AUDIO_RECORDING) {
		/* 预热期：丢弃样本（ADC 启动稳定） */
		if (s_warmup_cnt > 0) {
			s_warmup_cnt--;
		} else {
#if (AUDIO_BITS_PER_SAMPLE == 16)
			fifo_write(&s_fifo, &raw, 2);   /* 16-bit：12-bit 左对齐直接存 */
#else  /* 8-bit */
			uint8_t s8 = (uint8_t)(raw >> 8);   /* 8-bit：取高 8 位 */
			fifo_write(&s_fifo, &s8, 1);
#endif
		}
	}
	s_adc_ready = 0;
}

/**
	* @brief  TIM6 8kHz 节拍中断回调
	* @note   录音：触发 ADC 转换；播放：从 FIFO 取样本（供 TIM1 调制）
	* @param  无
	* @retval 无
	*/
void AUDIO_OnTIM6Tick(void)
{
#if SD_USE_SINE_TEST
  /* 正弦测试模式：触发 ADC → EOC 中断产生正弦样本（g_play_current） */
  ADC_StartOfConversion(ADC1);
#else
  if (s_test_mode || (s_state == AUDIO_RECORDING))
  {
    ADC_StartOfConversion(ADC1);
  }
  else if (s_state == AUDIO_PLAYING)
  {
    /* 8kHz 取样本存入当前播放样本（TIM1 调制中断使用）
       无条件更新：不能过滤 0（静音样本=0 是合法值，过滤会错误保持旧值） */
    g_play_current = AUDIO_GetPlaySample();
  }
#endif
}

/**
	* @brief  TIM1 调制中断取当前播放样本
	* @note   由 TIM6 8kHz 节拍预先取出样本（g_play_current），
	 *         TIM1 250kHz 直接使用该值，无需访问 FIFO（避免速率不匹配）
	* @param  无
	* @retval 当前 16-bit 播放样本
	*/
int16_t AUDIO_GetPlaySample(void)
{
	if (s_state == AUDIO_PLAYING)
	{
#if (AUDIO_BITS_PER_SAMPLE == 16)
		uint16_t s16;
		/* 从播放 FIFO 直接读 2 字节（小端 16-bit） */
		if (fifo_read(&s_fifo, &s16, 2) == 2)
		{
			/* ★ 单极性 → 双极性：录音存储为 12-bit 左对齐（0x0000~0xFFF0，
			   静音 ≈ 0x8000），Σ-Δ 需要双极性 Q15（0=静音）。
			   不转换则静音变成 -32768（负满量程）→ 信号折叠到负半轴 → 杂音 */
			return (int16_t)((int32_t)s16 - 0x8000);
		}
#else  /* 8-bit */
		uint8_t s8;
		/* 从播放 FIFO 读 1 字节（8-bit 样本） */
		if (fifo_read(&s_fifo, &s8, 1) == 1)
		{
			/* 单极性 8-bit（0~255，静音≈128）→ 双极性 Q15（0=静音） */
			return (int16_t)(((int32_t)s8 - 128) << 8);
		}
#endif
		/* ⚠️ 不在 8kHz 中断内打印 underflow：阻塞式 printf 会占用大量
		   CPU，导致 main 循环来不及填充 FIFO，反而加重下溢。
		   短暂静音由 FIFO 缓冲吸收，main 循环会及时补充 */
	}
	return 0;
}

/*********************************************END OF FILE**********************/
