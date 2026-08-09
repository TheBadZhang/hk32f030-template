/**
  ******************************************************************************
  * @file    bsp_readWriteProtect.c
  * @author  HK32F030M_SDK
  * @brief   内部 FLASH 读写保护与解除源码
  * @note    根据官方例程 "26 设置FLASH的读写保护与解除" 移植
  ******************************************************************************
  */

#include "bsp_readWriteProtect.h"
#include "bsp_usart.h"

/**
  * @brief  反转写保护的配置，用于演示
  *         若芯片处于写保护状态，则解除；若不是写保护状态，则设置成写保护
  * @param  无
  * @retval 无
  */
void WriteProtect_Toggle(void)
{
  /* 获取写保护寄存器的值进行判断，寄存器位为 0 表示有保护，为 1 表示无保护 */
  /* 若不等于 0xFFFFFFFF，则说明有部分页被写保护了 */
  if (FLASH_OB_GetWRP() != 0xFFFFFFFF)
  {
    FLASH_DEBUG("芯片处于写保护状态，即将执行解保护过程...");

    /* 解除对 FLASH_CR 寄存器的访问限制 */
    FLASH_Unlock();
    FLASH_OB_Unlock();

    /* 对所有页解除 */
    FLASH_OB_WRPConfig(OB_WRP_None);

    FLASH_OB_Lock();
    FLASH_Lock();

    FLASH_DEBUG("配置完成，芯片将自动复位加载新配置，复位后芯片会解除写保护状态\r\n");

    /* 复位芯片，以使选项字节生效 */
    NVIC_SystemReset();
  }
  else /* 无写保护 */
  {
    FLASH_DEBUG("芯片处于无写保护状态，即将执行写保护过程...");

    /* 解除对 FLASH_CR 寄存器的访问限制 */
    FLASH_Unlock();
    FLASH_OB_Unlock();

    /* 对所有页进行写保护 */
    FLASH_OB_WRPConfig(OB_WRP_AllPages);

    FLASH_OB_Lock();
    FLASH_Lock();

    FLASH_DEBUG("配置完成，芯片将自动复位加载新配置，复位后芯片会处于写保护状态\r\n");

    /* 复位芯片，以使选项字节生效 */
    NVIC_SystemReset();
  }
}

/**
  * @brief  反转读保护的配置，用于演示
  *         若芯片处于读保护状态，则解除；若不是读保护状态，则设置成读保护
  * @param  无
  * @retval 无
  */
void ReadProtect_Toggle(void)
{
  if (FLASH_OB_GetRDP() == SET)
  {
    FLASH_DEBUG("芯片处于读保护状态\r\n");
    FLASH_DEBUG("请用JLINK + HK_Config去除读保护功能！\r\n");
  }
  else
  {
    FLASH_DEBUG("芯片处于无读保护状态，即将执行读保护过程...\r\n");

    /* 解除对 FLASH_CR 寄存器的访问限制 */
    FLASH_Unlock();
    FLASH_OB_Unlock();

    FLASH_OB_RDPConfig(OB_RDP_Level_1);

    FLASH_OB_Lock();
    FLASH_Lock();

    printf("芯片已被设置为读保护，复位后生效（上电复位或者按复位键复位都可以）\r\n");
    printf("处于保护状态下无法正常下载新程序，必须要先解除保护状态再下载\r\n");
  }
}
