/**
  ******************************************************************************
  * @file    main.c
  * @author  HK32F030M_SDK
  * @brief   例程 31：Sigma-Delta DAC（2 阶调制 + SD_OSR 倍过采样，可切换）
  * @note    用 PD6(AIN1) 的 ADC 以 8kHz 采样模拟信号，经 2 阶 Σ-Δ 调制器
  *          以 SD_OSR×8kHz（PWM 频率）转换为 1-bit 流，通过 TIM1_CH2(PD2) +
  *          CH2N(PB4) 互补 PWM 输出（0%/100%，1 bit 分辨率），经 RC 低通
  *          滤波即可恢复原信号（差分 ±3.3V）。
  *
  *          SPI Flash 驱动：已添加（bsp_spi_flash.c/h，引脚 PA2/PA3/PC7/PD4），
  *          启动时自测一次（读 ID + 扇区写读校验），暂未接入 PWM 数据流。
  *
  *          过采样率切换：修改 bsp_sd_dac.h 中的 SD_OSR 宏（4/8/16/32/64）
  *
  *          硬件连接：
  *            - PD6  ← 模拟信号输入（0 ~ 3.3V）
  *            - PD2 / PB4 → RC 低通（或差分放大器）→ 恢复的模拟输出
  *
  *          串口打印：每 500ms 输出 ADC 采样值 + Σ-Δ 输出位流占空比
  *          （占空比应 ≈ ADC 值 / 4096，用于验证调制器工作正确）
  ******************************************************************************
  */

#include "main.h"
#include "bsp_usart.h"
#include "bsp_sd_dac.h"
#include "bsp_spi_flash.h"
#include "sigma_delta.h"

#if SD_USE_SINE_TEST
#include "tone_gen.h"
#endif

/* 占空比统计计数（TIM1 调制中断内累加，见 hk32f030m_it.c） */
extern volatile uint32_t g_sd_ones;
extern volatile uint32_t g_sd_total;

/* SPI Flash 自测缓冲区（写读校验用，128 字节） */
static uint8_t spi_test_buf[128];
static uint8_t spi_read_buf[128];

/**
  * @brief  SPI Flash 驱动自测：读 ID + 扇区写读校验
  * @note   只在启动时执行一次；使用最后一个扇区（0x7F000），不碰用户数据区
  * @retval 无
  */
static void SPI_Flash_SelfTest(void)
{
  uint32_t id;
  uint16_t i;
  uint8_t ok = 1;

  SPI_FLASH_Init();
  id = SPI_FLASH_ReadID();
  printf("SPI Flash ID = 0x%06X\r\n", (unsigned int)id);

  /* 写读校验：最后一个 4KB 扇区（0x7F000），填充 128 字节测试数据 */
  for (i = 0; i < sizeof(spi_test_buf); i++)
  {
    spi_test_buf[i] = (uint8_t)(i * 3 + 1);
  }

  SPI_FLASH_SectorErase(0x7F000);
  SPI_FLASH_BufferWrite(spi_test_buf, 0x7F000, sizeof(spi_test_buf));
  SPI_FLASH_BufferRead(spi_read_buf, 0x7F000, sizeof(spi_read_buf));

  for (i = 0; i < sizeof(spi_test_buf); i++)
  {
    if (spi_read_buf[i] != spi_test_buf[i])
    {
      ok = 0;
      break;
    }
  }

  printf("SPI Flash write/read test: %s\r\n", ok ? "PASS" : "FAIL");
}

/**
  * @brief  主函数
  * @param  无
  * @retval 无
  */
int main(void)
{
  /* USART 115200 8-N-1（调试输出） */
  USART_Config();

  /* SPI Flash 驱动自测（独立于 PWM，仅验证驱动可用） */
  SPI_Flash_SelfTest();

  /* Sigma-Delta DAC 初始化：ADC(PD6) + TIM6(8kHz) + TIM1 互补PWM(PD2/PB4) */
  SD_DAC_Init();

#if SD_USE_SINE_TEST
  /* 测试信号源：440Hz 查表正弦（旁路 ADC） */
  ToneGen_Reset();
  printf("\r\n===== Sigma-Delta DAC (2nd-order, OSR=%d) =====\r\n", (int)SD_OSR);
  printf("  Source  : INTERNAL 440Hz sine (LUT, bypass ADC)\r\n");
  printf("  PWM out : TIM1_CH2=PD2 / TIM1_CH2N=PB4, %d Hz complementary\r\n",
         (int)(32000000 / (SD_PWM_PERIOD + 1)));
  printf("  Modulator: 2nd-order Sigma-Delta, 1-bit, %dx oversampling\r\n\r\n", (int)SD_OSR);
#else
  printf("\r\n===== Sigma-Delta DAC (2nd-order, OSR=%d) =====\r\n", (int)SD_OSR);
  printf("  ADC in  : PD6 (AIN1), %d Hz sampling\r\n", (int)SD_SAMPLE_RATE);
  printf("  PWM out : TIM1_CH2=PD2 / TIM1_CH2N=PB4, %d Hz complementary\r\n",
         (int)(32000000 / (SD_PWM_PERIOD + 1)));
  printf("  Modulator: 2nd-order Sigma-Delta, 1-bit, %dx oversampling\r\n\r\n", (int)SD_OSR);
#endif

  while (1)
  {
    /* 500ms = 采样率×OSR/2 个调制周期 */
    if (g_sd_total >= (uint32_t)(SD_SAMPLE_RATE * SD_OSR / 2))
    {
      /* 占空比 = ones/total × 10000‰（整数运算，万分比含两位小数） */
      uint32_t duty_x1e4 = g_sd_ones * 10000 / g_sd_total;
      /* 期望占空比 = adc/256 × 10000‰ */
      uint32_t expect_x1e4 = (uint32_t)g_sd_adc_value * 10000 / 256;

      printf("ADC=0x%02X (%3d)  SD duty=%ld.%02ld%%  (期望 %ld.%02ld%%)\r\n",
             (unsigned int)g_sd_adc_value,
             (int)g_sd_adc_value,
             (long)(duty_x1e4 / 100), (long)(duty_x1e4 % 100),
             (long)(expect_x1e4 / 100), (long)(expect_x1e4 % 100));
      g_sd_ones = 0;
      g_sd_total = 0;
    }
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
  while (1)
  {
  }
}
#endif /* USE_FULL_ASSERT */
