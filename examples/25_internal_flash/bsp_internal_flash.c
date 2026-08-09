/**
  ******************************************************************************
  * @file    bsp_internal_flash.c
  * @author  HK32F030M_SDK
  * @brief   内部 FLASH 读写测试源码
  * @note    根据官方例程 "25 读写内部FLASH" 移植
  ******************************************************************************
  */

#include "bsp_internal_flash.h"
#include "bsp_usart.h"

/**
  * @brief  按字节写测试：对内部 FLASH 进行读写测试
  * @param  无
  * @retval PASSED/FAILED
  */
int InternalFlash_Test1(void)
{
  uint32_t EraseCounter = 0x00;     /* 记录要擦除多少页 */
  uint32_t Address = 0x00;          /* 记录写入的地址 */
  uint8_t Data = 0x5A;              /* 记录写入的数据 */
  uint32_t NbrOfPage = 0x00;        /* 记录写入多少页 */
  uint32_t Read_Data = 0x00;

  FLASH_Status FLASHStatus = FLASH_COMPLETE;      /* 记录每次擦除的结果 */
  TestStatus MemoryProgramStatus = PASSED;        /* 记录整个测试结果 */

  /* 解锁 */
  FLASH_Unlock();

  /* 计算要擦除多少页 */
  NbrOfPage = (WRITE_END_ADDR - WRITE_START_ADDR) / FLASH_PAGE_SIZE;

  /* 清空所有标志位 */
  FLASH_ClearFlag(FLASH_FLAG_EOP | FLASH_FLAG_BSY | FLASH_FLAG_WRPERR);

  /* 按页擦除 */
  for (EraseCounter = 0; (EraseCounter < NbrOfPage) && (FLASHStatus == FLASH_COMPLETE); EraseCounter++)
  {
    FLASHStatus = FLASH_ErasePage(WRITE_START_ADDR + (FLASH_PAGE_SIZE * EraseCounter));
  }

  /* 向内部 FLASH 写入数据 */
  Address = WRITE_START_ADDR;

  while ((Address < WRITE_END_ADDR) && (FLASHStatus == FLASH_COMPLETE))
  {
    FLASHStatus = FLASH_ProgramByte(Address, Data);
    Address++;
  }

  FLASH_Lock();

  /* 检查写入的数据是否正确 */
  Address = WRITE_START_ADDR;

  while ((Address < WRITE_END_ADDR) && (MemoryProgramStatus != FAILED))
  {
    Read_Data = *(__IO uint32_t*)Address;

    if ((Read_Data & 0xFF) != Data)
    {
      MemoryProgramStatus = FAILED;
      return MemoryProgramStatus;
    }

    if (((Read_Data & 0xFF00) >> 8) != Data)
    {
      MemoryProgramStatus = FAILED;
      return MemoryProgramStatus;
    }

    if (((Read_Data & 0xFF0000) >> 16) != Data)
    {
      MemoryProgramStatus = FAILED;
      return MemoryProgramStatus;
    }

    if (((Read_Data & 0xFF000000) >> 24) != Data)
    {
      MemoryProgramStatus = FAILED;
      return MemoryProgramStatus;
    }

    Address += 4;
  }
  return MemoryProgramStatus;
}

/**
  * @brief  按半字写测试：对内部 FLASH 进行读写测试
  * @param  无
  * @retval PASSED/FAILED
  */
int InternalFlash_Test2(void)
{
  uint32_t EraseCounter = 0x00;     /* 记录要擦除多少页 */
  uint32_t Address = 0x00;          /* 记录写入的地址 */
  uint16_t Data = 0x1234;           /* 记录写入的数据 */
  uint32_t NbrOfPage = 0x00;        /* 记录写入多少页 */
  uint32_t Read_Data = 0x00;

  FLASH_Status FLASHStatus = FLASH_COMPLETE;      /* 记录每次擦除的结果 */
  TestStatus MemoryProgramStatus = PASSED;        /* 记录整个测试结果 */

  /* 解锁 */
  FLASH_Unlock();

  /* 计算要擦除多少页 */
  NbrOfPage = (WRITE_END_ADDR - WRITE_START_ADDR) / FLASH_PAGE_SIZE;

  /* 清空所有标志位 */
  FLASH_ClearFlag(FLASH_FLAG_EOP | FLASH_FLAG_BSY | FLASH_FLAG_WRPERR);

  /* 按页擦除 */
  for (EraseCounter = 0; (EraseCounter < NbrOfPage) && (FLASHStatus == FLASH_COMPLETE); EraseCounter++)
  {
    FLASHStatus = FLASH_ErasePage(WRITE_START_ADDR + (FLASH_PAGE_SIZE * EraseCounter));
  }

  /* 向内部 FLASH 写入数据 */
  Address = WRITE_START_ADDR;

  while ((Address < WRITE_END_ADDR) && (FLASHStatus == FLASH_COMPLETE))
  {
    FLASHStatus = FLASH_ProgramHalfWord(Address, Data);
    Address = Address + 2;
  }

  FLASH_Lock();

  /* 检查写入的数据是否正确 */
  Address = WRITE_START_ADDR;

  while ((Address < WRITE_END_ADDR) && (MemoryProgramStatus != FAILED))
  {
    Read_Data = *(__IO uint32_t*)Address;

    if ((Read_Data & 0xFFFF) != Data)
    {
      MemoryProgramStatus = FAILED;
      return MemoryProgramStatus;
    }

    if (((Read_Data & 0xFFFF0000) >> 16) != Data)
    {
      MemoryProgramStatus = FAILED;
      return MemoryProgramStatus;
    }

    Address += 4;
  }
  return MemoryProgramStatus;
}
