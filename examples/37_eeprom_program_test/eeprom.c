/**
  ******************************************************************************
  * @file    eeprom.c
  * @brief   HK32F030M 内部 EEPROM 按字节读写实现
  * @note    移植自原厂例程：
  *          reference/app_hk32-master/app_hk32f030m/project/
  *          5 E2 program_Erase Test/EEPROM/1_EEPROM_WriteAndRead_byte/src/eeprom.c
  *          API 保持原样（EEPROM_EraseByte/EEPROM_ProgramByte 由 SDK
  *          sdk/hklib/src/hk32f030m_flash.c 提供）。
  ******************************************************************************
  */

#include "eeprom.h"

/**
  * @brief  按偏移地址向 EEPROM 写入 1 字节（先擦后写并回读校验）
  * @param  address: 相对 EEPROM 起始地址的偏移，0 <= address < HK32F030M_EE_SIZE
  * @param  data_in: 待写入数据
  * @retval 0 写入失败，1 写入成功
  * @example EEPROM_WriteByte(2, 0x45); 将数据写入 HK32F030M_EE_BEGIN+2
  */
uint8_t EEPROM_WriteByte(uint32_t address, uint8_t data_in)
{
    if ((uint32_t)HK32F030M_EE_SIZE <= address)
    {
        return 0;
    }

    FLASH_Unlock();
    EEPROM_EraseByte(address + HK32F030M_EE_BEGIN);
    EEPROM_ProgramByte(address + HK32F030M_EE_BEGIN, data_in);
    FLASH_Lock();

    if ((*(uint8_t *)(address + HK32F030M_EE_BEGIN)) != data_in)
    {
        return 0;
    }
    return 1;
}

/**
  * @brief  按偏移地址从 EEPROM 读出 1 字节
  * @param  address: 相对 EEPROM 起始地址的偏移，0 <= address < HK32F030M_EE_SIZE
  * @param  data_out: 读出数据的缓存指针
  * @retval 0 读取失败，1 读取成功
  * @example uint8_t dataR; EEPROM_ReadByte(2, &dataR);
  */
uint8_t EEPROM_ReadByte(uint32_t address, uint8_t *data_out)
{
    if ((uint32_t)HK32F030M_EE_SIZE <= address)
    {
        return 0;
    }

    *data_out = (*((uint8_t *)(address + HK32F030M_EE_BEGIN)));
    return 1;
}
