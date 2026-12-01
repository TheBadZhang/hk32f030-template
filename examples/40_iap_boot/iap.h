/**
  ******************************************************************************
  * @file    iap.h
  * @author  HK32F030M_SDK
  * @brief   IAP BOOT 核心：APP 校验/跳转、内部 FLASH 编程、串口升级协议
  * @note    双区布局（16KB FLASH / 2KB SRAM 器件）：
  *            BOOT 0x08000000 ~ 0x08000FFF  (4KB)  <- examples/40_iap_boot（本工程）
  *            APP  0x08001000 ~ 0x08003FFF  (12KB) <- examples/41_iap_app
  *            SRAM 0x20000000 ~ 0x200007FF  (2KB)   boot/app 共用
  *          Cortex-M0 无 VTOR，APP 向量表通过 FLASH->INT_VEC_OFFSET = 0x1000 重映射
  *          （BOOT 跳转前代设，APP main() 开头再设一次）。
  *
  *          升级请求标志（内部硬件 EEPROM，擦除后为随机值）：
  *            地址 0x0C000000 起 4 字节 = A5 5A 3C C3 表示"请求升级"
  *            BOOT 上电发现标志有效 -> 进入串口升级；升级成功后清标志。
  *
  *          串口升级协议（USART1，115200-8N1，TX=PA3 / RX=PD6，数据小端）：
  *            START 0x01 + len(u32) + crc16(u16)  -> 擦除 APP 区所需页，ACK/NAK
  *            DATA  0x02 + offset(u16) + n(u8) + n 字节 -> 顺序写 APP+offset，ACK/NAK
  *            END   0x03 + crc16(u16)             -> 校验长度 + FLASH 读回 CRC16，
  *                                                   成功则 ACK 后跳转 APP
  *            ABORT 0x04                          -> 放弃本次升级（ACK），继续等待
  *            应答：ACK=0x06，NAK=0x15（每帧仅 1 字节；帧内数据全部按小端）
  *          CRC16 算法：CCITT-FALSE（poly=0x1021，init=0xFFFF，不反转，无异或输出）
  *          约束：DATA 帧起点 offset 必须为偶数；非最后一帧 n 应为偶数；
  *                n 取值 1~IAP_DATA_MAX；镜像长度 <= 12KB。
  *          进入升级模式的条件（二选一）：
  *            1) 上电/复位后 IAP_WINDOW_MS 内从串口收到字符 'U' / 'u'；
  *            2) EEPROM 升级标志有效（供 APP 用软件复位请求升级）。
  ******************************************************************************
  */
#ifndef __IAP_H
#define __IAP_H

#ifdef __cplusplus
extern "C" {
#endif

#include "hk32f030m.h"
#include <stdint.h>

/*------------------------ APP 区定义 ------------------------*/
#define IAP_APP_BASE            ((uint32_t)0x08001000U)   /* APP 复位向量基址 */
#define IAP_APP_SIZE            ((uint32_t)(12U * 1024U)) /* APP 区 12KB */
#define IAP_APP_END             (IAP_APP_BASE + IAP_APP_SIZE)
#define IAP_APP_VECTOR_OFFSET   ((uint32_t)0x1000U)       /* FLASH->INT_VEC_OFFSET */

/*------------------------ BOOT 区 / SRAM 定义 ------------------------*/
#define IAP_BOOT_BASE           ((uint32_t)0x08000000U)
#define IAP_RAM_BASE            ((uint32_t)0x20000000U)
#define IAP_RAM_END             ((uint32_t)0x20000800U)   /* 2KB SRAM 末尾 = 栈顶 */

/*------------------------ 升级请求标志 ------------------------*/
#define IAP_EEPROM_FLAG_ADDR    ((uint32_t)0x0C000000U)
#define IAP_EEPROM_FLAG_LEN     ((uint32_t)4U)
#define IAP_EEPROM_FLAG_MAGIC0  ((uint8_t)0xA5U)
#define IAP_EEPROM_FLAG_MAGIC1  ((uint8_t)0x5AU)
#define IAP_EEPROM_FLAG_MAGIC2  ((uint8_t)0x3CU)
#define IAP_EEPROM_FLAG_MAGIC3  ((uint8_t)0xC3U)

/*------------------------ 串口升级参数 ------------------------*/
#define IAP_FLASH_PAGE_SIZE     ((uint32_t)0x80U)         /* 主 FLASH 页 = 128B */
#define IAP_UPGRADE_CMD         ((uint8_t)'U')
#define IAP_UPGRADE_CMD_LOWER   ((uint8_t)'u')
#define IAP_WINDOW_MS           ((uint32_t)2000U)         /* 上电升级窗口 */
#define IAP_BYTE_TIMEOUT_MS     ((uint32_t)1000U)         /* 帧内单字节超时 */
#define IAP_DATA_MAX            ((uint16_t)48U)           /* DATA 帧最大负载 */

/* 协议命令字 / 应答字 */
#define IAP_CMD_START           ((uint8_t)0x01U)
#define IAP_CMD_DATA            ((uint8_t)0x02U)
#define IAP_CMD_END             ((uint8_t)0x03U)
#define IAP_CMD_ABORT           ((uint8_t)0x04U)
#define IAP_ACK                 ((uint8_t)0x06U)
#define IAP_NAK                 ((uint8_t)0x15U)

/*------------------------ 类型定义 ------------------------*/
typedef enum
{
    IAP_APP_OK = 0,          /* APP 有效，可以跳转 */
    IAP_APP_ERR_BLANK,       /* APP 区为空（0xFFFFFFFF） */
    IAP_APP_ERR_STACK,       /* 初始 MSP 不在 2KB SRAM 内 */
    IAP_APP_ERR_ENTRY        /* Reset_Handler 不在 APP 区内 */
} iap_app_status_t;

typedef void (*iap_entry_t)(void);

/*------------------------ 接口函数 ------------------------*/
/* APP 镜像合法性检查（读 0x08001000 的初始 MSP / Reset_Handler） */
iap_app_status_t iap_app_check(void);
/* APP 初始 MSP / Reset_Handler（仅在 iap_app_check()==IAP_APP_OK 时有效） */
uint32_t iap_app_stack(void);
uint32_t iap_app_entry(void);
/* 校验通过后跳转 APP（不返回）；校验失败直接返回 */
void iap_jump_to_app(void);

/* EEPROM 升级请求标志：1=有效，0=无效；clear 成功返回 0 */
int iap_upgrade_flag_get(void);
int iap_upgrade_flag_clear(void);

/* 在 timeout_ms 内等待串口 'U'/'u'（同时丢弃其它字节），收到返回 1 */
int iap_wait_upgrade_cmd(uint32_t timeout_ms);
/* 进入串口升级模式：处理 START/DATA/END/ABORT，成功后跳转 APP（不返回） */
void iap_upgrade_mode(void);

/* 串口打印辅助（BOOT 不链接 printf，控制 4KB 体积；提示字符串保持最短） */
void iap_puts(const char *str);

#ifdef __cplusplus
}
#endif

#endif /* __IAP_H */
