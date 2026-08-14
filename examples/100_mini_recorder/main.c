/**
	******************************************************************************
	* @file    main.c
	* @author  HK32F030M_SDK
	* @version V1.0
	* @brief   应用主函数：PC4 高低电平变换 + CH455G 键盘/LED 驱动
	* @note    参考例程 01_led_blink（GPIO 输出 + SysTick 延时）
	*          进入 main 时系统时钟已由 SystemInit 配置为 HSI 32MHz
	*          CH455G：SCL=PC6 SDA=PC5，SEG7 按键中断 -> PC3(EXTI3)，
	*                  7 键公共端 DIG0，28 颗 LED 4×7 阵列
	******************************************************************************
	*/

#include "main.h"
#include "bsp_usart.h"
#include "bsp_delay.h"
#include "bsp_ch455g.h"
#include "bsp_sd_dac.h"
#include "bsp_audio.h"

/* 占空比统计计数（TIM1 调制中断内累加，见 hk32f030m_it.c） */
extern volatile uint32_t g_sd_ones;
extern volatile uint32_t g_sd_total;

/**
	* @brief  PC4 输出初始化（参考 bsp_led.c 中 LED_GPIO_Config）
	* @param  无
	* @retval 无
	*/
static void PC4_GPIO_Config(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;

	/* 开启 GPIOC 端口时钟 */
	RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOC, ENABLE);

	/* 配置 PC4：推挽输出 */
	GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_4;
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_OUT;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_10MHz;
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_NOPULL;
	GPIO_Init(GPIOC, &GPIO_InitStructure);

	/* 初始状态：低电平（上电默认） */
	GPIO_SetBits(GPIOC, GPIO_Pin_4);
}

/**
	* @brief  PD3 输出初始化（控制 H 桥使能，高电平工作）
	* @param  无
	* @retval 无
	*/
static void PD3_GPIO_Config(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;

	/* 开启 GPIOD 端口时钟 */
	RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOD, ENABLE);

	/* 配置 PD3：推挽输出 */
	GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_3;
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_OUT;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_10MHz;
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_NOPULL;
	GPIO_Init(GPIOD, &GPIO_InitStructure);

	/* 初始状态：低电平（上电默认，H 桥关闭） */
	GPIO_ResetBits(GPIOD, GPIO_Pin_3);
}

/**
	* @brief  打印按键事件（通过按键代码识别按下的是哪个键）
	* @param  key：按键代码（位 6=1 按下）
	* @retval 无
	*/
static void CH455G_KeyReport(uint8_t key)
{
	/* 公共端 DIG0 × 独立端 SEG0~SEG6 的按下代码 */
	if (key == CH455G_KEY_SEG0)
	{
		printf("CH455G: KEY7 (SEG0) pressed\r\n");
	}
	else if (key == CH455G_KEY_SEG1)
	{
		printf("CH455G: KEY5 (SEG1) pressed\r\n");
	}
	else if (key == CH455G_KEY_SEG2)
	{
		printf("CH455G: KEY6 (SEG2) pressed\r\n");
	}
	else if (key == CH455G_KEY_SEG3)
	{
		printf("CH455G: KEY1 (SEG3) pressed\r\n");
	}
	else if (key == CH455G_KEY_SEG4)
	{
		printf("CH455G: KEY2 (SEG4) pressed\r\n");
	}
	else if (key == CH455G_KEY_SEG5)
	{
		printf("CH455G: KEY3 (SEG5) pressed\r\n");
	}
	else if (key == CH455G_KEY_SEG6)
	{
		printf("CH455G: KEY4 (SEG6) pressed\r\n");
	}
	else
	{
		printf("CH455G: unknown key code 0x%02X\r\n", key);
	}
}

/**
	* @brief  主函数
	* @param  无
	* @retval 无
	*/
int main(void)
{
	uint8_t key;

	/* 系统时钟已配置为 32MHz（SystemInit 完成） */

	/* PC4 输出初始化（上电默认低） */
	PC4_GPIO_Config();
	/* PD3 输出初始化（上电默认低，H 桥关闭） */
	PD3_GPIO_Config();
	/* 串口初始化（TX=PD1，RX=PD6，115200-8-N-1） */
	USART_Config();
	/* SysTick 毫秒时基（1ms 中断，HAL 风格 tick） */
	hal_tick_init();

	/* 等待 CH455G 上电稳定（约 50ms）。若省略，MCU 复位后立即发命令
	   可能在上电不稳期丢失，导致键盘扫描未使能、按键无响应 */
	delay_ms(100);

	/* CH455G 初始化（7 段模式 + 亮度 8/8 + 使能） */
	CH455G_Init();
	/* PC3 EXTI 下降沿中断（SEG7 按键中断） */
	CH455G_INT_Config();

	/* CH455G 自检：LED 写链路 + 按键读链路循环测试（阻塞约 8s） */
	/* CH455G_SelfTest();   // 自检：需要时取消注释 */

	/* Sigma-Delta DAC 初始化（TIM1 互补 PWM PD2/PB4） */
	SD_DAC_Init();

#if SD_USE_SINE_TEST
	/* 正弦测试模式：上电直接播放（无需按键）
	   TIM1 无条件调制 ToneGen 正弦，需先开启调制输出再拉高 PD3 */
	SD_DAC_Enable();
	GPIO_SetBits(GPIOD, GPIO_Pin_3);
	printf("\r\nSine test: 440Hz playing (auto-start, H-bridge ON)\r\n");
#else
	// while(1) {}   /* 调试：卡在此处，仅观察 PWM 输出，跳过录音播放 */
	/* 录音/播放模块初始化（SPI Flash） */
	AUDIO_Init();

	printf("\r\nHK32F030M Audio Recorder/Player (TX=PD1)\r\n");
	printf("  KEY1=擦除   KEY2=开始/结束录音   KEY3=播放/暂停   KEY4=打印数据\r\n");
#endif

	/* 无限循环：按键状态机 + 音频进程轮询 + ADC 原始值打印 */
	while (1)
	{
		/* ADC 测试：打印原始值（有新样本时） */
		// if (g_adc_test_new)
		// {
		// 	g_adc_test_new = 0;
		// 	printf("0x%X\r\n", (unsigned int)g_adc_test_raw);
		// }

		/* 处理按键中断事件（每次循环都检查，保证快速响应） */
		key = CH455G_GetKeyEvent();
		if (key != 0)
		{
#if SD_USE_SINE_TEST
			/* 正弦测试模式：仅保留 KEY3 播放控制，其余按键（录音/擦除）不参与 */
			if (key == CH455G_KEY_SEG5)  /* KEY3 */
			{
				/* 直接播放/停止 ToneGen 正弦（无需 flash 录音数据）
				   TIM1 已无条件调制，只需开关 H 桥（PD3）即可控制输出 */
				if (GPIO_ReadOutputDataBit(GPIOD, GPIO_Pin_3) == Bit_SET)
				{
					GPIO_ResetBits(GPIOD, GPIO_Pin_3);   /* 关 H 桥 → 静音 */
					printf("Sine stopped\r\n");
				}
				else
				{
					GPIO_SetBits(GPIOD, GPIO_Pin_3);    /* 开 H 桥 → 播放正弦 */
					printf("Sine playing...\r\n");
				}
			}
#else
			if (key == CH455G_KEY_SEG3)      /* KEY1 */
			{
				/* 长按（≥3s）擦除全部音频数据；短按擦除已录音区
				   轮询读按键状态：位6=1 且仍是 KEY1 → 持续按住中 */
				uint32_t hold_ms = 0;
				uint8_t  cur;
				uint8_t  is_long = 0;

				while (hold_ms < 3000)
				{
					delay_ms(20);
					hold_ms += 20;
					cur = CH455G_ReadKey();
					if (!(cur & 0x40) || (cur != CH455G_KEY_SEG3))
					{
						break;   /* 已释放 → 短按 */
					}
				}
				is_long = (hold_ms >= 3000);

				if (is_long)
				{
					/* 长按：擦除全部音频数据 */
					if (AUDIO_GetState() != AUDIO_RECORDING)
					{
						printf("KEY1 long-press: erase ALL audio data\r\n");
						AUDIO_EraseAllFlash();
					}
				}
				else
				{
					/* 短按：仅擦除已录音区 */
					if (AUDIO_GetState() != AUDIO_RECORDING)
					{
						AUDIO_EraseFlash();
					}
				}
			}
			else if (key == CH455G_KEY_SEG4)  /* KEY2 */
			{
				/* 第一次按：开始录音；第二次按：结束录音 */
				if (AUDIO_GetState() == AUDIO_RECORDING)
				{
					AUDIO_StopRecord();
					printf("Recording stopped\r\n");
				}
				else if (AUDIO_GetState() != AUDIO_RECORDING)
				{
					AUDIO_StartRecord();
					printf("Recording... (8kHz, 16-bit)\r\n");
				}
			}
			else if (key == CH455G_KEY_SEG5)  /* KEY3 */
			{
				/* 播放中再按：暂停 */
				if (AUDIO_GetState() == AUDIO_PLAYING)
				{
					AUDIO_Pause();
					printf("Playback paused (H-bridge off)\r\n");
				}
				else if (AUDIO_GetState() != AUDIO_RECORDING)
				{
					/* 长按（≥3s）循环播放；短按播放一次 */
					uint32_t hold_ms = 0;
					uint8_t  cur;
					uint8_t  is_long = 0;

					while (hold_ms < 3000)
					{
						delay_ms(20);
						hold_ms += 20;
						cur = CH455G_ReadKey();
						if (!(cur & 0x40) || (cur != CH455G_KEY_SEG5))
						{
							break;   /* 已释放 → 短按 */
						}
					}
					is_long = (hold_ms >= 3000);

					if (is_long)
					{
						AUDIO_StartPlayLoop();
						if (AUDIO_GetState() == AUDIO_PLAYING)
						{
							printf("Playing (loop)...\r\n");
						}
						else
						{
							printf("No recording found, please record first\r\n");
						}
					}
					else
					{
						AUDIO_StartPlayOnce();
						if (AUDIO_GetState() == AUDIO_PLAYING)
						{
							printf("Playing once...\r\n");
						}
						else
						{
							printf("No recording found, please record first\r\n");
						}
					}
				}
			}
			else if (key == CH455G_KEY_SEG6)  /* KEY4 */
			{
				/* 导出 WAV 二进制：经串口发送完整 WAV 文件（头+数据），
				   电脑端接收直接保存为 .wav 即可播放 */
				if (AUDIO_GetState() != AUDIO_RECORDING)
				{
					// printf("Exporting WAV over UART...\r\n");
					AUDIO_DumpWav();
				}
			}
#endif
		}

		/* 音频进程：录音缓冲满写 flash / 播放缓冲空读 flash
		   （SINE_TEST 模式无音频状态机，无需轮询） */
#if !SD_USE_SINE_TEST
		AUDIO_Process();
#endif
	}
}

#ifdef  USE_FULL_ASSERT
/**
	* @brief  报告 assert_param 错误发生的文件和行号
	* @param  file：源文件名
	* @param  line：出错行号
	* @retval 无
	*/
void assert_failed(char* file, uint32_t line)
{
	/* 用户可添加自己的实现，例如：
		 printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
	while (1)
	{
	}
}
#endif /* USE_FULL_ASSERT */
