/**
	******************************************************************************
	* @file    main.c
	* @author  HK32F030M_SDK
	* @version V1.0
	* @brief   迷你录音机（分段录音）：4 个独立 GPIO 按键 + Σ-Δ DAC 播放
	* @note    进入 main 时系统时钟已由 SystemInit 配置为 HSI 32MHz
	*          按键（低电平有效，内部上拉，按下=0）：
  *            PA1 = KEY1 向后选择（上一段）    PC6 = KEY2 录制（开始/结束）
  *            PC5 = KEY3 播放/暂停（长按=循环） PC4 = KEY4 向前选择（下一段）
	*          录音数据分段存 SPI Flash（段间扇区对齐、可变长，见 bsp_audio.h）
	******************************************************************************
	*/

#include "main.h"
#include "bsp_usart.h"
#include "bsp_delay.h"
#include "bsp_sd_dac.h"
#include "bsp_audio.h"
#include "bsp_led_ui.h"
#include "log.h"

/* ============================ 低功耗（Stop 模式） ======================== */
/* 30s 无按键操作 → 进入 Stop（关 CPU/外设，保留 RAM）；
   任意按键（EXTI 下降沿）唤醒 → 重新初始化外设 */
#define IDLE_TIMEOUT_MS     30000   /* 无操作进入 Stop 的超时 */
static uint32_t s_last_activity_ms = 0;  /* 最后按键活动时间戳 */
volatile uint8_t g_wakeup_pending = 0;   /* 唤醒标志（EXTI 中断置位，it.c 引用） */
static uint8_t  s_sleeping = 0;      /* 1=已进入 Stop（防重入） */

/* ============================ ADC 测试模式 ============================= */
/* 1=上电后直接启动 ADC，将原始值（0~4095）以 %d\n 格式经串口打印（8kHz）；
   0=正常录音机。可用编译宏 -DADC_TEST_MODE=0 切换 */
#ifndef ADC_TEST_MODE
#define ADC_TEST_MODE  0
#endif

/* ============================ RAM 测试模式 ============================= */
/* 1=上电直接测试 2KB 之后的 RAM 是否物理存在（探测芯片真实 SRAM 容量）；
   0=正常功能。用法：xmake f -DRAM_TEST_MODE=1 后编译烧录 */
#ifndef RAM_TEST_MODE
#define RAM_TEST_MODE  0
#endif

#if RAM_TEST_MODE
/**
	* @brief  RAM 容量探测：测试 0x20000800(2K 边界) 之后是否物理存在
	* @note   若芯片只有 2KB SRAM，访问 0x20000800+ 会回绕到 0x20000000
	*         （地址线截断），写高地址会覆盖低地址数据。
	*         方法：保存低区值 → 写高区唯一值 → 读回验证 + 验证低区未被改
	*         → 恢复低区。全程关中断防干扰。
	* @param  无
	* @retval 无
	*/
static void RAM_Test(void)
{
	volatile uint32_t *low  = (volatile uint32_t *)0x20000000;   /* 低区(物理2K内) */
	volatile uint32_t *hi   = (volatile uint32_t *)0x20000800;   /* 2K 边界 */
	volatile uint32_t *hi2  = (volatile uint32_t *)0x20000FFC;   /* 4K 边界(若存在) */
	uint32_t saved_low;
	uint32_t saved_low2;
	uint32_t ok2k = 0, ok4k = 0;

	printf("\r\n=== RAM Test: SRAM @0x20000000 ===\r\n");

	/* ---- 测 0x20000800(第 2K 起始) ---- */
	__disable_irq();
	saved_low = *low;              /* 保存低区(防回绕破坏) */
	*hi = 0x5AA55AA5;              /* 写高区唯一值 */
	ok2k = (*hi == 0x5AA55AA5) && (*low != 0x5AA55AA5);
	*low = saved_low;              /* 恢复低区 */
	__enable_irq();

	printf("0x20000800: %s\r\n", ok2k ? "OK (RAM >= 2K+)" : "MIRROR/absent (RAM = 2K)");

	/* ---- 若第 2K 存在，继续测 4K 边界 ---- */
	if (ok2k)
	{
		__disable_irq();
		saved_low2 = *low;
		*hi2 = 0x3CC33CC3;         /* 写 4K 边界 */
		ok4k = (*hi2 == 0x3CC33CC3) && (*low != 0x3CC33CC3);
		*low = saved_low2;
		__enable_irq();

		printf("0x20000FFC: %s\r\n", ok4k ? "OK (RAM >= 4K)" : "MIRROR/absent (RAM < 4K)");
	}

	printf("=== RAM Test done ===\r\n");

	/* 停在测试结果，避免跑正常功能 */
	while (1)
	{
	}
}
#endif /* RAM_TEST_MODE */

/* ============================ 按键定义 ================================= */
/* 引脚：KEY1=PA1  KEY2=PC6  KEY3=PC5  KEY4=PC4 */
#define KEY1_GPIO_CLK     RCC_AHBPeriph_GPIOA
#define KEY1_GPIO_PORT    GPIOA
#define KEY1_GPIO_PIN     GPIO_Pin_1
#define KEY2_GPIO_CLK     RCC_AHBPeriph_GPIOC
#define KEY2_GPIO_PORT    GPIOC
#define KEY2_GPIO_PIN     GPIO_Pin_6
#define KEY3_GPIO_CLK     RCC_AHBPeriph_GPIOC
#define KEY3_GPIO_PORT    GPIOC
#define KEY3_GPIO_PIN     GPIO_Pin_5
#define KEY4_GPIO_CLK     RCC_AHBPeriph_GPIOC
#define KEY4_GPIO_PORT    GPIOC
#define KEY4_GPIO_PIN     GPIO_Pin_4

/* 按键按下 = 低电平（上拉输入，按键接地） */
#define KEY_PRESSED(port, pin)  (GPIO_ReadInputDataBit((port), (pin)) == Bit_RESET)

#define KEY_DEBOUNCE_MS    15    /* 去抖延时（仅按下沿触发） */
#define KEY_LONG_PRESS_MS  3000  /* 长按阈值（KEY3 循环播放） */

/* 工厂擦除（双击 KEY2 后长按）参数 */
#define KEY2_DOUBLE_MS     500   /* 双击判定窗口（两次按下间隔） */
#define KEY2_HOLD_MS       5000  /* 双击后长按确认时长 */
#define KEY2_TONE_MS       3000  /* 擦除前 1kHz 提示音时长 */
#define KEY2_TONE_HZ       1000  /* 擦除前提示音频率 */

/* WAV dump（双击 KEY3 后长按）参数 */
#define KEY3_DOUBLE_MS     500   /* 双击判定窗口 */
#define KEY3_DUMP_HOLD_MS  3000  /* 双击后长按确认时长（dump 当前段 WAV） */

/* 按键事件标志（Keys_Scan 置位，main 处理后清除） */
static volatile uint8_t g_key_press[4] = {0, 0, 0, 0};

/* KEY2 双击 / 工厂擦除确认状态 */
static uint32_t s_k2_last_ms = 0;       /* KEY2 最近一次按下时刻 */
static uint8_t  s_k2_wait_double = 0;   /* 双击窗口内等待第二次按下 */
static uint8_t  s_factory_armed = 0;    /* 双击已确认，等待长按 5s */

/* KEY3 双击 / WAV dump 确认状态 */
static uint32_t s_k3_last_ms = 0;       /* KEY3 最近一次按下时刻 */
static uint8_t  s_k3_wait_double = 0;   /* 双击窗口内等待第二次按下 */
static uint8_t  s_k3_dump_armed = 0;    /* 双击已确认，等待长按 3s dump */

/**
	* @brief  4 个 GPIO 按键初始化（输入上拉）
	* @param  无
	* @retval 无
	*/
static void Keys_GPIO_Config(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;

	/* 开启 GPIOA/GPIOC 端口时钟 */
	RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOA | RCC_AHBPeriph_GPIOC, ENABLE);

	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IN;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_10MHz;
	GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_UP;   /* 上拉：按下接地=低 */

	/* KEY1 = PA1 */
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1;
	GPIO_Init(GPIOA, &GPIO_InitStructure);
	/* KEY2 = PC6 */
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6;
	GPIO_Init(GPIOC, &GPIO_InitStructure);
	/* KEY3 = PC5 */
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_5;
	GPIO_Init(GPIOC, &GPIO_InitStructure);
	/* KEY4 = PC4 */
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4;
	GPIO_Init(GPIOC, &GPIO_InitStructure);
}

/**
	* @brief  读取指定按键原始电平（1=按下）
	* @param  idx：0=KEY1 1=KEY2 2=KEY3 3=KEY4
	* @retval 1=按下 0=释放
	*/
static uint8_t KeyRead(uint8_t idx)
{
	switch (idx)
	{
	case 0:  return KEY_PRESSED(KEY1_GPIO_PORT, KEY1_GPIO_PIN);
	case 1:  return KEY_PRESSED(KEY2_GPIO_PORT, KEY2_GPIO_PIN);
	case 2:  return KEY_PRESSED(KEY3_GPIO_PORT, KEY3_GPIO_PIN);
	default: return KEY_PRESSED(KEY4_GPIO_PORT, KEY4_GPIO_PIN);
	}
}

/**
	* @brief  按键扫描：边沿检测 + 去抖（每次主循环调用）
	* @note   仅在按下沿做 15ms 延时去抖，避免阻塞主循环
	* @param  无
	* @retval 无
	*/
static void Keys_Scan(void)
{
	static uint8_t prev[4] = {0, 0, 0, 0};
	uint8_t raw[4];
	uint8_t i;

	for (i = 0; i < 4; i++)
	{
		raw[i] = KeyRead(i);

		/* 按下沿（释放→按下） */
		if (raw[i] && !prev[i])
		{
			delay_ms(KEY_DEBOUNCE_MS);      /* 去抖 */
			if (KeyRead(i))
			{
				g_key_press[i] = 1;         /* 确认按下，置事件 */
				s_last_activity_ms = hal_get_tick();  /* 刷新活动时间戳 */
			}
		}
		prev[i] = raw[i];
	}
}

/**
	* @brief  配置 4 个按键为 EXTI 下降沿唤醒（Stop 模式）
	* @note   按键低电平有效（按下=低），用下降沿触发唤醒：
	*         KEY1=PA1→EXTI1(PA)  KEY2=PC6→EXTI6(PC)
	*         KEY3=PC5→EXTI5(PC)  KEY4=PC4→EXTI4(PC)
	* @param  无
	* @retval 无
	*/
static void Keys_EXTI_Wakeup_Config(void)
{
	NVIC_InitTypeDef NVIC_InitStructure;

	/* ★ 必须先开 SYSCFG 时钟，EXTICR 才能写入（EXTI 端口映射配置） */
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_SYSCFG, ENABLE);

	/* EXTI4(KEY4=PC4)：端口 PC（EXTICR[1] 管理 EXTI4~7） */
	SYSCFG->EXTICR[1] = (SYSCFG->EXTICR[1] & ~SYSCFG_EXTICR2_EXTI4) | SYSCFG_EXTICR2_EXTI4_PC;
	EXTI->FTSR |= EXTI_FTSR_FT4;    /* 下降沿 */
	EXTI->IMR  |= EXTI_IMR_IM4;

	/* EXTI5(KEY3=PC5)：端口 PC */
	SYSCFG->EXTICR[1] = (SYSCFG->EXTICR[1] & ~SYSCFG_EXTICR2_EXTI5) | SYSCFG_EXTICR2_EXTI5_PC;
	EXTI->FTSR |= EXTI_FTSR_FT5;
	EXTI->IMR  |= EXTI_IMR_IM5;

	/* EXTI6(KEY2=PC6)：端口 PC */
	SYSCFG->EXTICR[1] = (SYSCFG->EXTICR[1] & ~SYSCFG_EXTICR2_EXTI6) | SYSCFG_EXTICR2_EXTI6_PC;
	EXTI->FTSR |= EXTI_FTSR_FT6;
	EXTI->IMR  |= EXTI_IMR_IM6;

	/* EXTI1(KEY1=PA1)：端口 PA（EXTICR[0] 管理 EXTI0~3） */
	SYSCFG->EXTICR[0] = (SYSCFG->EXTICR[0] & ~SYSCFG_EXTICR1_EXTI1) | SYSCFG_EXTICR1_EXTI1_PA;
	EXTI->FTSR |= EXTI_FTSR_FT1;
	EXTI->IMR  |= EXTI_IMR_IM1;

	/* NVIC：EXTI1/4/5/6 使能 */
	NVIC_InitStructure.NVIC_IRQChannelPriority = 3;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;

	NVIC_InitStructure.NVIC_IRQChannel = EXTI1_IRQn;
	NVIC_Init(&NVIC_InitStructure);
	NVIC_InitStructure.NVIC_IRQChannel = EXTI4_IRQn;
	NVIC_Init(&NVIC_InitStructure);
	NVIC_InitStructure.NVIC_IRQChannel = EXTI5_IRQn;
	NVIC_Init(&NVIC_InitStructure);
	NVIC_InitStructure.NVIC_IRQChannel = EXTI6_IRQn;
	NVIC_Init(&NVIC_InitStructure);
}

/**
	* @brief  进 Stop 前关闭所有 GPIO 输出（降低漏电）
	* @note   保留 4 个唤醒按键（PA1/PC4/PC5/PC6）为输入上拉（EXTI 唤醒需要）；
	*         其余引脚设模拟模式（高阻，无漏电）：
	*           PD1=串口TX  PD2/PB4=喇叭H桥  PD6=ADC输入  PD3=H桥使能
	*           PA2/PA3/PC7=SPI Flash  PC3=LED
	* @param  无
	* @retval 无
	*/
static void System_GPIO_Shutdown(void)
{
	GPIO_InitTypeDef gpio;

	/* 1. 串口 TX=PD1：普通输出拉低（关驱动） */
	gpio.GPIO_Pin   = GPIO_Pin_1;
	gpio.GPIO_Mode  = GPIO_Mode_OUT;
	gpio.GPIO_OType = GPIO_OType_PP;
	gpio.GPIO_Speed = GPIO_Speed_2MHz;
	gpio.GPIO_PuPd  = GPIO_PuPd_NOPULL;
	GPIO_Init(GPIOD, &gpio);
	GPIO_ResetBits(GPIOD, GPIO_Pin_1);

	/* 2. 喇叭 H 桥 PD2（CH2）+ PB4（CH2N）：输出拉低 */
	gpio.GPIO_Pin   = GPIO_Pin_2;
	GPIO_Init(GPIOD, &gpio);
	GPIO_ResetBits(GPIOD, GPIO_Pin_2);

	gpio.GPIO_Pin   = GPIO_Pin_4;
	GPIO_Init(GPIOB, &gpio);
	GPIO_ResetBits(GPIOB, GPIO_Pin_4);

	/* 3. H 桥使能 PD3：拉低（关桥） */
	gpio.GPIO_Pin   = GPIO_Pin_3;
	GPIO_Init(GPIOD, &gpio);
	GPIO_ResetBits(GPIOD, GPIO_Pin_3);

	/* 4. ADC 输入 PD6：模拟（高阻，无漏电） */
	gpio.GPIO_Pin   = GPIO_Pin_6;
	gpio.GPIO_Mode  = GPIO_Mode_AN;
	gpio.GPIO_PuPd  = GPIO_PuPd_NOPULL;
	GPIO_Init(GPIOD, &gpio);

	/* 5. SPI Flash：PA2(SCK)/PA3(CS)/PC7(MISO)/PD4(MOSI)：模拟（高阻） */
	gpio.GPIO_Pin   = GPIO_Pin_2 | GPIO_Pin_3;
	gpio.GPIO_Mode  = GPIO_Mode_AN;
	GPIO_Init(GPIOA, &gpio);

	gpio.GPIO_Pin   = GPIO_Pin_4;
	GPIO_Init(GPIOD, &gpio);

	gpio.GPIO_Pin   = GPIO_Pin_7;
	GPIO_Init(GPIOC, &gpio);

	/* 6. LED PC3：由 LED_UI_RecordMute 已处理（输出拉高 = 灭，低电平点亮） */

	/* 7. 保留唤醒按键为输入上拉：PA1/PC4/PC5/PC6
	   （EXTI 下降沿需要输入模式 + 上拉，不能改） */
}

/**
	* @brief  进入 Stop 模式（30s 无操作后调用）
	* @note   先停播放/录音/提示音，关闭 LED 输出，再进 Stop：
	*         仅保留 RAM，CPU 与外设时钟全停；
	*         按键 EXTI 下降沿唤醒，唤醒后由 System_Wakeup_Reinit 恢复
	* @param  无
	* @retval 无
	*/
static void System_EnterStop(void)
{
	/* ★ 保持 STOP 模式下的调试时钟（DBGMCU_CR.DBGM_STOP，等价于
	   DBGMCU_Config(DBGMCU_STOP, ENABLE)）：
	   STOP 默认会停 HCLK/FCLK，此时 SWD 的 AHB-AP 无法访问内存，
	   pyocd 连接会报 "FAULT ACK" / "No cores were discovered"，芯片
	   表现为"锁死"，只能按唤醒键或加 -M under-reset 才能再次烧录。
	   置位后调试口在 STOP 下依然可用（本函数幂等，重复进入无影响）。
	   @note 量产追求 STOP 最低漏电时可注释掉本行 */
	DBGMCU->CR |= DBGMCU_CR_DBG_STOP;

	/* 停止音频活动（播放/录音/提示音） */
	if (AUDIO_GetState() == AUDIO_PLAYING)
	{
		AUDIO_Pause();
	}
	else if (AUDIO_GetState() == AUDIO_RECORDING)
	{
		AUDIO_StopRecord();
	}

	/* 关闭 LED（反相 → 亮度 0 = CCR 最大 = 灭），并停 TIM2 PWM */
	LED_SetBrightness(0);
	LED_UI_RecordMute();     /* 停 TIM2 + PC3 拉低 */

	/* ★ 关闭所有非必要 GPIO 输出（保留唤醒按键），降低 Stop 漏电 */
	System_GPIO_Shutdown();

	/* ★ 关闭外设时钟（Stop 下全部外设时钟关，仅保留 PWR/EXTI 相关） */
	/* TIM1/TIM6/ADC/USART/SPI 等由唤醒后 Reinit 重新配置 */

	/* ★ 开 PWR 时钟：PWR_EnterStopMode 写 PWR->CR(LPDS) 必须有时钟 */
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_PWR, ENABLE);

	/* 配置 4 键 EXTI 唤醒（幂等） */
	Keys_EXTI_Wakeup_Config();

	/* 清可能残留的 EXTI 挂起 */
	EXTI->PR = EXTI_PR_PR1 | EXTI_PR_PR4 | EXTI_PR_PR5 | EXTI_PR_PR6;
	g_wakeup_pending = 0;

	/* 进入 Stop（LPDS 低功耗调节器 + WFI） */
	s_sleeping = 1;
	printf("Entering Stop mode...\r\n");
	__disable_irq();                       /* 关全局中断,确保 WFI 真正睡眠 */
	PWR_EnterStopMode(PWR_Regulator_LowPower, PWR_Entry_WFI);
	__enable_irq();                        /* 唤醒后恢复中断 */

	/* 唤醒后返回这里：EXTI ISR 已置 g_wakeup_pending=1，主循环据此重初始化 */
	s_sleeping = 0;
}

/**
	* @brief  唤醒后重新初始化外设为默认状态
	* @note   Stop 模式 SRAM/寄存器保留，但外设需重新配置；
	*         重新初始化串口/SD_DAC/音频/LED 并回 IDLE 呼吸
	* @param  无
	* @retval 无
	*/
static void System_Wakeup_Reinit(void)
{
	g_wakeup_pending = 0;
	s_last_activity_ms = hal_get_tick();   /* 唤醒也算一次活动 */

	printf("Wakeup! Reinit peripherals...\r\n");

	/* 重新初始化串口（Stop 后 USART 需重配） */
	USART_Config();
	/* 重新初始化 Sigma-Delta DAC（ADC/TIM6/TIM1） */
	SD_DAC_Init();
	/* 重新初始化音频模块（SPI Flash + 段表） */
	AUDIO_Init();
	/* 重新初始化 LED PWM（TIM2） */
	LED_PWM_Init();
	LED_UI_SetMode(LED_UI_IDLE);

	/* ★ 禁用 EXTI 唤醒中断：唤醒已完成，平时按键走 Keys_Scan 轮询，
	   不再触发 EXTI（避免普通按键误触发 wakeup 重初始化） */
	NVIC_DisableIRQ(EXTI1_IRQn);
	NVIC_DisableIRQ(EXTI4_IRQn);
	NVIC_DisableIRQ(EXTI5_IRQn);
	NVIC_DisableIRQ(EXTI6_IRQn);
	EXTI->IMR &= ~(EXTI_IMR_IM1 | EXTI_IMR_IM4 | EXTI_IMR_IM5 | EXTI_IMR_IM6);
}

/**
	* @brief  主函数
	* @param  无
	* @retval 无
	*/
int main(void)
{
	/* 系统时钟已配置为 32MHz（SystemInit 完成） */

	/* 串口初始化（TX=PD1，波特率由 DEBUG_USART_BAUDRATE 决定 = 1Mbps） */
	USART_Config();
	/* SysTick 毫秒时基（1ms 中断，HAL 风格 tick） */
	hal_tick_init();

#if RAM_TEST_MODE
	/* ==================== RAM 容量探测 ==================== */
	RAM_Test();
	while (1)
	{
	}
#endif /* RAM_TEST_MODE */

#if ADC_TEST_MODE
	/* ==================== ADC 测试模式 ====================
	      上电后直接启动 ADC（TIM6 8kHz 触发，PD6/AIN1），
	      原始 12-bit 值（0~4095）以 %d\n 格式经串口打印 */
	SD_DAC_Init();              /* 含 ADC(PD6) + TIM6 8kHz 节拍初始化 */
	AUDIO_TestADC_Start();
	printf("ADC test: %d Hz, values 0~4095\r\n", (int)SD_SAMPLE_RATE);

	while (1)
	{
		/* 有新样本则打印原始 ADC 值（%d + 换行） */
		if (g_adc_test_new)
		{
			g_adc_test_new = 0;
			printf("%d\n", (int)g_adc_test_raw);
		}
	}
}
#else
	/* 4 个 GPIO 按键初始化（PA1/PC6/PC5/PC4，上拉输入） */
	Keys_GPIO_Config();

	/* PC3 LED UI 初始化（TIM2_CH1 PWM）+ 上电自检渐亮渐灭 */
	LED_PWM_Init();
	LED_UI_SelfTest();
	LED_UI_SetMode(LED_UI_IDLE);

	log_info("UID:%x%x", UID->uid0, UID->uid1);

	/* Sigma-Delta DAC 初始化（TIM1 互补 PWM PD2/PB4，默认关闭 H 桥） */
	SD_DAC_Init();

#if SD_USE_SINE_TEST
	/* 正弦测试模式：上电直接播放（无需按键）
	   TIM1 无条件调制 ToneGen 正弦，需先开启调制输出再拉高 PD3 */
	SD_DAC_Enable();
	GPIO_SetBits(GPIOD, GPIO_Pin_3);
	printf("\r\nSine test: 440Hz playing (auto-start, H-bridge ON)\r\n");
#else
	/* 录音/播放模块初始化（SPI Flash + 扫描分段表） */
	AUDIO_Init();

	printf("\r\nHK32F030M Audio Recorder/Player (segments, TX=PD1)\r\n");
	printf("  KEY1=上一段(长按=第一)  KEY2=录音  KEY3=播放(长按循环)  KEY4=下一段(长按=最后)\r\n");
	printf("  双击+长按：KEY2=擦除全部  KEY3=dump当前段WAV\r\n");
#endif

	/* 无限循环：按键状态机 + 音频进程轮询 */
	while (1)
	{
		/* LED UI 状态机（呼吸/闪烁/进度刷新） */
		LED_UI_Process();

		/* 按键扫描（边沿检测 + 去抖） */
		Keys_Scan();

#if SD_USE_SINE_TEST
		/* 正弦测试模式：仅保留 KEY3 播放控制 */
		if (g_key_press[2])
		{
			g_key_press[2] = 0;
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
		/* ---- KEY2 (PC6)：单击=录制（开始/结束）；双击后长按 5s=擦除全部 ---- */
		if (g_key_press[1])
		{
			uint32_t now = hal_get_tick();

			g_key_press[1] = 0;

			/* ★ 录音中再按：立即停止（不走双击检测，避免 500ms 延迟） */
			if (AUDIO_GetState() == AUDIO_RECORDING)
			{
				AUDIO_StopRecord();
				LED_UI_SetMode(LED_UI_IDLE);
				s_k2_wait_double = 0;
			}
			/* 双击检测：500ms 内第二次按下（仅非录音时） */
			else if (s_k2_wait_double && ((now - s_k2_last_ms) <= KEY2_DOUBLE_MS))
			{
				s_k2_wait_double = 0;
				s_factory_armed = 1;
				LED_UI_Blink(3);   /* 双击确认：快闪 3 次 */
				printf("Double-click! Hold KEY2 %us to erase ALL data...\r\n",
							 (unsigned int)(KEY2_HOLD_MS / 1000));
			}
			else
			{
				/* 记录第一次按下，等双击窗口超时后作为单击处理 */
				s_k2_wait_double = 1;
				s_k2_last_ms = now;
			}
		}

		/* 单击确认：双击窗口超时 → 开始录音 */
		if (s_k2_wait_double && ((hal_get_tick() - s_k2_last_ms) > KEY2_DOUBLE_MS))
		{
			s_k2_wait_double = 0;
			LED_UI_RecordMute();        /* 录音前静默 LED PWM（防干扰 ADC） */
			AUDIO_StartRecord();
			LED_UI_SetMode(LED_UI_RECORD);   /* 录音呼吸灯（PWM 已停，实际不亮） */
			printf("Recording... (8kHz, 16-bit)\r\n");
		}

		/* 工厂擦除确认：双击后长按 KEY2 5s
		   → 喇叭 1kHz 提示音 3s → 擦除 flash + EEPROM 段表 */
		if (s_factory_armed)
		{
			uint32_t hold_ms = 0;
			uint32_t t0;

			s_factory_armed = 0;
			printf("Press & hold KEY2 %us to erase ALL...\r\n",
						 (unsigned int)(KEY2_HOLD_MS / 1000));

			/* 等 KEY2 按下（双击后已按住则直接通过），最长等 5s */
			t0 = hal_get_tick();
			while (!KeyRead(1) && ((hal_get_tick() - t0) < KEY2_HOLD_MS))
			{
				delay_ms(10);
			}

			/* 按住累计 5s 确认（LED 进度渐亮显示） */
			while ((hold_ms < KEY2_HOLD_MS) && KeyRead(1))
			{
				delay_ms(20);
				hold_ms += 20;
				/* 进度：0~100% → 亮度 0~255 */
				LED_UI_Progress((uint8_t)(hold_ms * 100 / KEY2_HOLD_MS));
			}

			if (hold_ms >= KEY2_HOLD_MS)
			{
				printf("Erase confirmed! 1kHz tone %us...\r\n",
							 (unsigned int)(KEY2_TONE_MS / 1000));
				AUDIO_PlayTone(KEY2_TONE_MS, KEY2_TONE_HZ);
				AUDIO_EraseAllFlash();
				LED_UI_Blink(3);   /* 擦除完成：闪 3 次 */
				printf("ALL data erased (flash + EEPROM)\r\n");
			}
			else
			{
				LED_UI_SetMode(LED_UI_IDLE);   /* 取消：回空闲 */
				printf("Erase cancelled\r\n");
			}
		}

		/* ---- KEY3 (PC5)：单击=播放/暂停；长按=循环播放；双击后长按 3s=dump 当前段 WAV ---- */
		if (g_key_press[2])
		{
			uint32_t now = hal_get_tick();

			g_key_press[2] = 0;

			/* 双击检测：500ms 内第二次按下 → 进入 dump 确认 */
			if (s_k3_wait_double && ((now - s_k3_last_ms) <= KEY3_DOUBLE_MS))
			{
				s_k3_wait_double = 0;
				s_k3_dump_armed = 1;
				printf("Double-click! Hold KEY3 %us to dump current WAV...\r\n",
							 (unsigned int)(KEY3_DUMP_HOLD_MS / 1000));
			}
			else
			{
				/* 记录第一次按下，等双击窗口超时后作为单击处理 */
				s_k3_wait_double = 1;
				s_k3_last_ms = now;
			}
		}

		/* KEY3 单击确认：双击窗口超时 → 播放/暂停/长按循环 */
		if (s_k3_wait_double && ((hal_get_tick() - s_k3_last_ms) > KEY3_DOUBLE_MS))
		{
			s_k3_wait_double = 0;

			/* 播放中再按：暂停 */
			if (AUDIO_GetState() == AUDIO_PLAYING)
			{
				AUDIO_Pause();
				LED_UI_SetMode(LED_UI_PAUSE);   /* 暂停：常亮 30% */
				printf("Playback paused (H-bridge off)\r\n");
			}
			else if (AUDIO_GetState() != AUDIO_RECORDING)
			{
				/* 长按检测：按住 ≥3s → 循环播放；短按 → 播放一次 */
				uint32_t hold_ms = 0;

				while ((hold_ms < KEY_LONG_PRESS_MS) && KeyRead(2))
				{
					delay_ms(20);
					hold_ms += 20;
				}

				if (hold_ms >= KEY_LONG_PRESS_MS)
				{
					AUDIO_StartPlayLoop();
					if (AUDIO_GetState() == AUDIO_PLAYING)
					{
						LED_UI_SetMode(LED_UI_PLAY);   /* 播放：常亮 80% */
						printf("Playing (loop)...\r\n");
					}
					else
					{
						LED_UI_Blink(5);   /* 无录音：错误闪 5 次 */
						printf("No recording found, please record first\r\n");
					}
				}
				else
				{
					AUDIO_StartPlayOnce();
					if (AUDIO_GetState() == AUDIO_PLAYING)
					{
						LED_UI_SetMode(LED_UI_PLAY);   /* 播放：常亮 80% */
						printf("Playing segment %u once...\r\n",
									 (unsigned int)AUDIO_SegCurrent());
					}
					else
					{
						LED_UI_Blink(5);
						printf("No recording found, please record first\r\n");
					}
				}
			}
		}

		/* WAV dump 确认：双击 KEY3 后长按 3s → 导出当前段 WAV 到串口 */
		if (s_k3_dump_armed)
		{
			uint32_t hold_ms = 0;
			uint32_t t0;

			s_k3_dump_armed = 0;
			printf("Press & hold KEY3 %us to dump WAV...\r\n",
						 (unsigned int)(KEY3_DUMP_HOLD_MS / 1000));

			/* 等 KEY3 按下（双击后已按住则直接通过），最长等 3s */
			t0 = hal_get_tick();
			while (!KeyRead(2) && ((hal_get_tick() - t0) < KEY3_DUMP_HOLD_MS))
			{
				delay_ms(10);
			}

			/* 按住累计 3s 确认 */
			while ((hold_ms < KEY3_DUMP_HOLD_MS) && KeyRead(2))
			{
				delay_ms(20);
				hold_ms += 20;
			}

			if (hold_ms >= KEY3_DUMP_HOLD_MS)
			{
				// printf("Dumping current segment WAV...\r\n");
				AUDIO_DumpWav();
				LED_UI_Blink(2);   /* dump 完成：闪 2 次 */
			}
			else
			{
				LED_UI_SetMode(LED_UI_IDLE);
				printf("Dump cancelled\r\n");
			}
		}

		/* ---- KEY1 (PA1)：短按=上一段；长按=跳到第一段 ---- */
		if (g_key_press[0])
		{
			int8_t idx = AUDIO_SegCurrent();
			uint32_t hold_ms = 0;

			g_key_press[0] = 0;

			/* 长按检测：按住 ≥1s → 跳到第一段 */
			while ((hold_ms < 1000) && KeyRead(0))
			{
				delay_ms(20);
				hold_ms += 20;
			}

			if (hold_ms >= 1000)
			{
				/* 长按：跳到第一段 */
				AUDIO_SegSelectFirst();
				if ((AUDIO_SegCurrent() != idx) && (AUDIO_SegCurrent() >= 0))
				{
					LED_UI_Blink((uint8_t)(AUDIO_SegCurrent() + 1));
				}
			}
			else
			{
				/* 短按：上一段 */
				AUDIO_SegSelectPrev();
				if (AUDIO_SegCurrent() != idx)
				{
					LED_UI_Blink((uint8_t)(AUDIO_SegCurrent() + 1));
				}
			}
		}

		/* ---- KEY4 (PC4)：短按=下一段；长按=跳到最后一段 ---- */
		if (g_key_press[3])
		{
			int8_t idx = AUDIO_SegCurrent();
			uint32_t hold_ms = 0;

			g_key_press[3] = 0;

			/* 长按检测：按住 ≥1s → 跳到最后一段 */
			while ((hold_ms < 1000) && KeyRead(3))
			{
				delay_ms(20);
				hold_ms += 20;
			}

			if (hold_ms >= 1000)
			{
				/* 长按：跳到最后一段 */
				AUDIO_SegSelectLast();
				if ((AUDIO_SegCurrent() != idx) && (AUDIO_SegCurrent() >= 0))
				{
					LED_UI_Blink((uint8_t)(AUDIO_SegCurrent() + 1));
				}
			}
			else
			{
				/* 短按：下一段 */
				AUDIO_SegSelectNext();
				if (AUDIO_SegCurrent() != idx)
				{
					LED_UI_Blink((uint8_t)(AUDIO_SegCurrent() + 1));
				}
			}
		}
#endif

		/* 音频进程：录音缓冲满写 flash / 播放缓冲空读 flash
		   （SINE_TEST 模式无音频状态机，无需轮询） */
#if !SD_USE_SINE_TEST
		AUDIO_Process();

		/* LED VU：仅播放时进入音量跟随模式
		   （录音保持呼吸灯；暂停/空闲/闪烁由各自操作点设置的模式不被覆盖） */
		if (AUDIO_GetState() == AUDIO_PLAYING)
		{
			int16_t v = g_play_current;
			uint16_t level = (v < 0) ? (uint16_t)(-v) : (uint16_t)v;

			LED_UI_VU_Update(level);
			LED_UI_SetMode(LED_UI_VU);
		}

		/* 低功耗：唤醒后重新初始化外设 */
		if (g_wakeup_pending)
		{
			System_Wakeup_Reinit();
		}

		/* 低功耗：30s 无按键操作 → 进入 Stop 模式
		   （仅空闲/暂停时进入，避免打断录音/播放） */
		if (!s_sleeping && (AUDIO_GetState() != AUDIO_RECORDING) &&
			(hal_get_tick() - s_last_activity_ms >= IDLE_TIMEOUT_MS))
		{
			System_EnterStop();
		}
#endif
	}
}
#endif /* ADC_TEST_MODE */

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
