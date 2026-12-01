/**
  ******************************************************************************
  * @file    eeprom.h
  * @brief   HK32F030M 内部 EEPROM 按字节读写接口
  * @note    移植自原厂例程：
  *          reference/app_hk32-master/app_hk32f030m/project/
  *          5 E2 program_Erase Test/EEPROM/1_EEPROM_WriteAndRead_byte/inc/eeprom.h
  *          原文件中文注释为 GBK 乱码，此处重写为 UTF-8，宏值/原型保持原样。
  ******************************************************************************
  */
#ifndef _eeprom_h
#define _eeprom_h

#ifdef __cplusplus
extern "C" {
#endif

#include "hk32f030m.h"
#include "hk32f030m_flash.h"

#define HK32F030M_EE_BEGIN    (0x0C000000ul)    /* HK32F030M 芯片 EEPROM 起始地址 */
#define HK32F030M_EE_END      (0x0C0001C0ul)    /* HK32F030M 芯片 EEPROM 结束地址 */
#define HK32F030M_EE_SIZE     (448)             /* HK32F030M 芯片 EEPROM 容量（字节） */

uint8_t EEPROM_WriteByte(uint32_t address, uint8_t data_in);
uint8_t EEPROM_ReadByte(uint32_t address, uint8_t *data_out);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* _eeprom_h */
