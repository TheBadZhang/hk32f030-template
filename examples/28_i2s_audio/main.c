/**
  ******************************************************************************
  * @file    main.c
  * @author  HK32F030M_SDK
  * @brief   例程 28：I2S 音频输出
  * @note    移植自 hk32f030m-template-main 的 Examples/I2S/I2S_Audio_TX
  *          通过 SPI1 复用为 I2S 主发送模式播放 8kHz 语音（MAX98357A 功放）
  *
  *          HK32F030MF4P6       MAX98357A
  *          PD3(SPI1_SCK/I2S_CK) -> BCLK
  *          PD4(SPI1_MOSI/I2S_SD)-> DIN
  *          PA3(SPI1_NSS/I2S_WS) -> LRC
  *
  *          接线：GND->GND, VIN->3.3V, +/-->喇叭
  ******************************************************************************
  */

#include "main.h"
#include "bsp_delay.h"
#include "voice.h"

__IO uint16_t TxIdx = 0;
__IO uint8_t lr = 0;

/**
  * @brief  I2S GPIO 配置
  * @param  无
  * @retval 无
  */
static void I2Sx_GPIO_Config(void)
{
  GPIO_InitTypeDef GPIO_InitStructure;

  RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOA | RCC_AHBPeriph_GPIOB | RCC_AHBPeriph_GPIOD, ENABLE);

  /* PD3 BCK, PD4 SD, PB4 MCK, PA3 WS/LRCK */
  GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_3;
  GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF;
  GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
  GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_NOPULL;
  GPIO_InitStructure.GPIO_Schmit = GPIO_Schmit_Disable;
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_10MHz;
  GPIO_Init(GPIOD, &GPIO_InitStructure);
  /* PD4 SD */
  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4;
  GPIO_Init(GPIOD, &GPIO_InitStructure);
  /* PB4 MCK */
  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4;
  GPIO_Init(GPIOB, &GPIO_InitStructure);
  /* PA3 WS/LRCK */
  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_3;
  GPIO_Init(GPIOA, &GPIO_InitStructure);

  /* 复用功能 AF2 */
  GPIO_PinAFConfig(GPIOD, GPIO_PinSource3, GPIO_AF_2);   /* BCK */
  GPIO_PinAFConfig(GPIOD, GPIO_PinSource4, GPIO_AF_2);   /* SD */
  GPIO_PinAFConfig(GPIOB, GPIO_PinSource4, GPIO_AF_2);   /* MCK */
  GPIO_PinAFConfig(GPIOA, GPIO_PinSource3, GPIO_AF_2);   /* WS */
}

/**
  * @brief  I2S 配置（主发送模式，8kHz）
  * @param  无
  * @retval 无
  */
static void I2Sx_Config(void)
{
  I2S_InitTypeDef I2S_InitStructure;
  NVIC_InitTypeDef NVIC_InitStructure;

  RCC_APB2PeriphClockCmd(RCC_APB2Periph_SPI1, ENABLE);

  /* I2S 外设配置 */
  I2S_InitStructure.I2S_Standard = I2S_Standard_Phillips;
  I2S_InitStructure.I2S_DataFormat = I2S_DataFormat_16b;
  I2S_InitStructure.I2S_MCLKOutput = I2S_MCLKOutput_Disable;
  I2S_InitStructure.I2S_AudioFreq = I2S_AudioFreq_8k;  /* 8K 采样率 */
  I2S_InitStructure.I2S_CPOL = I2S_CPOL_Low;
  I2S_InitStructure.I2S_Mode = I2S_Mode_MasterTx;
  I2S_Init(SPI1, &I2S_InitStructure);

  /* SPI1 中断配置 */
  NVIC_InitStructure.NVIC_IRQChannel = SPI1_IRQn;
  NVIC_InitStructure.NVIC_IRQChannelPriority = 0;
  NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
  NVIC_Init(&NVIC_InitStructure);
}

/**
  * @brief  主函数
  * @param  无
  * @retval 无
  */
int main(void)
{
  delay_init();

  delay_ms(1000);

  I2Sx_GPIO_Config();
  I2Sx_Config();
  /* 使能 I2S */
  I2S_Cmd(SPI1, ENABLE);

  while (1)
  {
    /* 使能 I2S TX 中断，重新开始播放 */
    SPI_I2S_ITConfig(SPI1, SPI_I2S_IT_TXE, ENABLE);
    delay_ms(3000);
  }
}

#ifdef  USE_FULL_ASSERT
void assert_failed(char* file, uint32_t line)
{
  while (1)
  {
  }
}
#endif /* USE_FULL_ASSERT */
