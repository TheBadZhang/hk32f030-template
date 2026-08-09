/**
  ******************************************************************************
  * @file    bsp_internal_eeprom.c
  * @author  HK32F030M_SDK
  * @brief   内部 EEPROM 读写 + UID 读取测试源码
  * @note    依据《HK32F030M 用户手册 V1.5》
  *          3.4  EEPROM：按字节擦除（EEPROM_EraseByte）/ 按字节编程（EEPROM_ProgramByte）
  *          3.5.9 Flash 控制寄存器 2（FLASH_ECR）：EEPROM_ER / EEPROM_BPG
  *          22.1 唯一设备 ID 寄存器（64 位，基地址 0x1FFF_F838）
  *          ⚠️ 擦除后为随机值（非 0xFF）；编程前必须先擦除
  ******************************************************************************
  */

#include "bsp_internal_eeprom.h"
#include "bsp_usart.h"

/**
  * @brief  内部 EEPROM 读写测试：擦除 → 编程 → 回读校验
  * @param  无
  * @retval PASSED/FAILED
  */
int InternalEEPROM_Test(void)
{
  uint32_t i = 0;
  uint8_t  wdata = 0;
  uint8_t  rdata = 0;
  FLASH_Status status = FLASH_COMPLETE;
  TestStatus result = PASSED;

  /* 1. 解锁 Flash（EEPROM 操作同样需要 FLASH_KEYR 解锁） */
  FLASH_Unlock();

  /* 2. 擦除测试区（按字节擦除，擦除后为随机值） */
  printf("擦除测试区 0x%08X ~ 0x%08X ...\r\n", (unsigned int)EEPROM_TEST_ADDR,
         (unsigned int)(EEPROM_TEST_ADDR + EEPROM_TEST_LEN));
  for (i = 0; (i < EEPROM_TEST_LEN) && (status == FLASH_COMPLETE); i++)
  {
    status = EEPROM_EraseByte(EEPROM_TEST_ADDR + i);
  }
  if (status != FLASH_COMPLETE)
  {
    printf("EEPROM 擦除失败！status=%d\r\n", (int)status);
    FLASH_Lock();
    return FAILED;
  }

  /* 3. 编程测试区（写递增数据 0x00~0x3F） */
  printf("编程测试区（写入递增数据 0x00~0x3F）...\r\n");
  status = FLASH_COMPLETE;
  for (i = 0; (i < EEPROM_TEST_LEN) && (status == FLASH_COMPLETE); i++)
  {
    wdata = (uint8_t)i;
    status = EEPROM_ProgramByte(EEPROM_TEST_ADDR + i, wdata);
  }
  if (status != FLASH_COMPLETE)
  {
    printf("EEPROM 编程失败！status=%d\r\n", (int)status);
    FLASH_Lock();
    return FAILED;
  }

  FLASH_Lock();

  /* 4. 回读校验 */
  for (i = 0; (i < EEPROM_TEST_LEN) && (result != FAILED); i++)
  {
    rdata = *(__IO uint8_t *)(EEPROM_TEST_ADDR + i);
    if (rdata != (uint8_t)i)
    {
      printf("校验失败 @0x%08X：期望 0x%02X 实际 0x%02X\r\n",
             (unsigned int)(EEPROM_TEST_ADDR + i), (unsigned int)i, (unsigned int)rdata);
      result = FAILED;
    }
  }

  if (result == PASSED)
  {
    printf("EEPROM 测试通过。前 16 字节内容：\r\n  ");
    for (i = 0; i < 16; i++)
    {
      printf("%02X ", (unsigned int)(*(__IO uint8_t *)(EEPROM_TEST_ADDR + i)));
    }
    printf("\r\n");
  }
  return result;
}

/**
  * @brief  读取 64 位唯一设备 ID（UID）并打印
  * @param  无
  * @retval PASSED（UID 恒可读）
  */
int InternalUID_Test(void)
{
  uint32_t uid[2] = {0, 0};

  /* 读取 64 位 UID（基地址 0x1FFF_F838） */
  Sys_GetDevice64BitUID(uid);

  printf("\r\n========== 64 位唯一设备 ID（UID） ==========\r\n");
  printf("  UID_High = 0x%08X\r\n", (unsigned int)uid[1]);
  printf("  UID_Low  = 0x%08X\r\n", (unsigned int)uid[0]);
  printf("=============================================\r\n");
  return PASSED;
}
