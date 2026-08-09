/**
  ******************************************************************************
  * @file    hk32f030m_conf.h
  * @brief   HK32F030M_SDK 配置文件
  * @note    基于官方 hk32f030m_conf.h 整理，时钟参数与模块包含在此统一管理
  ******************************************************************************
  */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __HK32F030M_CONF_H
#define __HK32F030M_CONF_H

#ifdef __cplusplus
 extern "C" {
#endif

/* Exported types ------------------------------------------------------------*/
/* Exported constants --------------------------------------------------------*/

/* ########################## System Clock Source ########################### */
/**
  * @brief 系统时钟源选择（可选，默认 HSI 32MHz）
  *        取消注释以下任意一行可切换系统主频：
  *        SYSCLK_SRC_HSI8M / SYSCLK_SRC_HSI16M / SYSCLK_SRC_HSI32M
  *        SYSCLK_SRC_LSI / SYSCLK_SRC_EXTCLK_IO
  * @note  修改后 SystemCoreClock 会自动跟随，SysTick 延时等无需改动
  */
/* #define SYSCLK_SOURCE  SYSCLK_SRC_HSI8M  */
/* #define SYSCLK_SOURCE  SYSCLK_SRC_HSI16M */
/* #define SYSCLK_SOURCE  SYSCLK_SRC_HSI32M */
/* #define SYSCLK_SOURCE  SYSCLK_SRC_LSI    */
/* #define SYSCLK_SOURCE  SYSCLK_SRC_EXTCLK_IO */

/* ########################## HSE/HSI Values adaptation ##################### */
/**
  * @brief 外部高速振荡器（HSE）频率，供 RCC 模块计算系统频率
  */
#define EXTCLK_VALUE  ((uint32_t)32000000) /*!< Value of the External oscillator in Hz */

/**
  * @brief 内部高速振荡器（HSI）频率，供 RCC 模块计算系统频率
  */
#define HSI_VALUE     ((uint32_t)32000000) /*!< Value of the Internal oscillator in Hz */

/**
  * @brief HSI 启动超时时间
  */
#define STARTUP_TIMEOUT ((uint32_t)0xFFFF) /*!< Time out for start up */

/**
  * @brief 内部低速振荡器（LSI）频率
  */
#define LSI_VALUE     ((uint32_t)128000)   /*!< Value of the Internal Low Speed oscillator in Hz */

/* Includes ------------------------------------------------------------------*/
/**
  * @brief 各外设模块头文件统一在此包含，可按需裁剪以减少编译时间
  */
#include "hk32f030m_rcc.h"
#include "hk32f030m_crc.h"
#include "hk32f030m_exti.h"
#include "hk32f030m_flash.h"
#include "hk32f030m_gpio.h"
#include "hk32f030m_misc.h"
#include "hk32f030m_adc.h"
#include "hk32f030m_syscfg.h"
#include "hk32f030m_def.h"
#include "hk32f030m_i2c.h"
#include "hk32f030m_iwdg.h"
#include "hk32f030m_pwr.h"
#include "hk32f030m_spi.h"
#include "hk32f030m_tim.h"
#include "hk32f030m_usart.h"
#include "hk32f030m_wwdg.h"
#include "hk32f030m_awu.h"
#include "hk32f030m_beep.h"

/* Exported macro ------------------------------------------------------------*/
/* ########################## Assert Selection ############################## */
/**
  * @brief 取消注释下面一行可启用固件库参数断言检查（需实现 assert_failed）
  */
/* #define USE_FULL_ASSERT  (1U) */

#ifdef  USE_FULL_ASSERT
/**
  * @brief assert_param 宏：表达式为假时调用 assert_failed
  */
  #define assert_param(expr) ((expr) ? (void)0U : assert_failed((char *)__FILE__, __LINE__))
/* Exported functions ------------------------------------------------------- */
  void assert_failed(char* file, uint32_t line);
#else
  #define assert_param(expr) ((void)0U)
#endif /* USE_FULL_ASSERT */

#ifdef __cplusplus
}
#endif

#endif /* __HK32F030M_CONF_H */

/************************ (C) COPYRIGHT HK32F030M_SDK *****END OF FILE****/
