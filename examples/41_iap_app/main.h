/**
  ******************************************************************************
  * @file    main.h
  * @author  HK32F030M_SDK
  * @brief   例程 41：IAP APP（12KB 用户区）主头文件
  * @note    双区布局（16KB FLASH / 2KB SRAM 器件）：
  *            BOOT 0x08000000 ~ 0x08000FFF  4KB   （examples/40_iap_boot）
  *            APP  0x08001000 ~ 0x08003FFF  12KB  <- 本工程（链接脚本 hk32f030m_iap_app.ld）
  *            SRAM 0x20000000 ~ 0x200007FF  2KB   （boot/app 共用）
  *          APP 必须在 main() 开头把 FLASH->INT_VEC_OFFSET 置为 0x1000
  *          （Cortex-M0 无 VTOR），否则中断会取到 0x08000000 处 BOOT 的向量表。
  ******************************************************************************
  */
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* USER CODE BEGIN Includes */
#include "hk32f030m.h"
#include "define.h"
/* USER CODE END Includes */

/* USER CODE BEGIN Private defines */
/*------------------------ IAP 双区布局 ------------------------*/
#define IAP_APP_BASE            ((uint32_t)0x08001000U)   /* APP 复位向量基址 */
#define IAP_APP_SIZE            ((uint32_t)(12U * 1024U)) /* APP 区 12KB */
#define IAP_APP_END             (IAP_APP_BASE + IAP_APP_SIZE)
#define IAP_APP_VECTOR_OFFSET   ((uint32_t)0x1000U)       /* FLASH->INT_VEC_OFFSET */

#define IAP_BOOT_BASE           ((uint32_t)0x08000000U)   /* BOOT 复位向量基址 */
#define IAP_BOOT_SIZE           ((uint32_t)0x1000U)       /* BOOT 区 4KB */
#define IAP_BOOT_END            (IAP_BOOT_BASE + IAP_BOOT_SIZE)
#define IAP_BOOT_VECTOR_OFFSET  ((uint32_t)0x0000U)       /* BOOT 的 IVT 偏移 */

#define IAP_RAM_BASE            ((uint32_t)0x20000000U)
#define IAP_RAM_END             ((uint32_t)0x20000800U)   /* 2KB SRAM 末尾 = 栈顶 */

/*------------------------ 升级请求标志（硬件 EEPROM） ------------------------*/
#define IAP_EEPROM_FLAG_ADDR    ((uint32_t)0x0C000000U)
#define IAP_EEPROM_FLAG_LEN     ((uint32_t)4U)

/*------------------------ 串口单字符命令 ------------------------*/
#define IAP_CMD_UPGRADE_CH      ((uint8_t)'U')  /* 写 EEPROM 标志 + 软复位进 BOOT 升级 */
#define IAP_CMD_BOOT_CH         ((uint8_t)'B')  /* 直接跳转 BOOT（不写标志） */
#define IAP_CMD_INFO_CH         ((uint8_t)'I')  /* 打印 APP 内存/向量表信息 */
#define IAP_CMD_HELP_CH         ((uint8_t)'H')  /* 打印命令帮助 */
/* USER CODE END Private defines */

/* USER CODE BEGIN Prototypes */

/* USER CODE END Prototypes */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
