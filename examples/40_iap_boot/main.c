/**
  ******************************************************************************
  * @file    main.c
  * @author  HK32F030M_SDK
  * @brief   例程 40：IAP 双区升级 —— BOOT（4KB 引导区）
  * @note    内存布局（16KB FLASH / 2KB SRAM 器件）：
  *            BOOT 0x08000000 ~ 0x08000FFF  4KB   <- 本工程（链接脚本 hk32f030m_iap_boot.ld）
  *            APP  0x08001000 ~ 0x08003FFF  12KB  <- examples/41_iap_app
  *            SRAM 0x20000000 ~ 0x200007FF  2KB   <- boot/app 共用
  *          BOOT 职责：
  *            1. 检查 EEPROM 升级标志，或上电后 2s 内等待串口 'U'，进入串口升级模式；
  *            2. 通过 USART1 接收 START/DATA/END 帧，用 hklib FLASH 库写 APP 区；
  *            3. END 帧长度+CRC 校验通过后，通过"函数指针 + 关中断 + 外设复位
  *               + 检查栈顶/复位入口"跳转到 APP（Cortex-M0 无 VTOR，
  *               用 FLASH->INT_VEC_OFFSET=0x1000 重映射中断向量表）。
  *          正常上电（无升级请求）直接跳转 APP。
  *
  * @note    BOOT 只有 4KB FLASH：不链接 printf/RTT，串口提示只用最短字符串
  *          （iap_puts 直接走 bsp_usart）；不使用 LED，以串口提示为准。
  *
  *          未实测说明：本移植仅完成代码/链接层面的适配，未在真实硬件上
  *          验证升级流程（见 NOTES.md）。
  ******************************************************************************
  */
#include "main.h"
#include "bsp_usart.h"
#include "bsp_delay.h"

/**
  * @brief  主函数
  * @param  无
  * @retval 无
  * @note   升级成功或找到有效 APP 时跳转、不返回；否则持续等待串口升级命令
  */
int main(void)
{
  /* BOOT 向量表固定在 FLASH 起始；复位默认值即 0，这里显式再设一次 */
  FLASH->INT_VEC_OFFSET = 0U;

  delay_init();       /* SysTick 1ms 节拍，供串口超时/延时使用 */
  USART_Config();     /* USART1：115200-8N1 + 接收中断 + 128B 环形缓冲 */

  iap_puts("\r\nIAP BOOT\r\n");
  iap_puts("APP 0x08001000\r\n");
  iap_puts("U=UPGRADE\r\n");

  /* 1. EEPROM 升级标志（APP 请求升级后软件复位，或用户单独擦写标志） */
  if (iap_upgrade_flag_get() != 0)
  {
    iap_upgrade_mode();     /* 不返回：END 成功后跳转 APP */
  }

  /* 2. 上电 2s 串口升级窗口：收到 'U'/'u' 进入升级模式 */
  if (iap_wait_upgrade_cmd(IAP_WINDOW_MS) != 0)
  {
    iap_upgrade_mode();     /* 不返回：END 成功后跳转 APP */
  }

  /* 3. 无升级请求且 APP 有效：直接跳转 APP */
  if (iap_app_check() == IAP_APP_OK)
  {
    iap_jump_to_app();      /* 校验失败会返回，继续等待升级 */
  }

  /* 4. APP 无效且未收到升级命令：持续等待串口升级命令 */
  iap_puts("NO APP\r\n");
  for (;;)
  {
    if (iap_wait_upgrade_cmd(250U) != 0)
    {
      iap_upgrade_mode();
    }
  }
}

#ifdef  USE_FULL_ASSERT
void assert_failed(char* file, uint32_t line)
{
  (void)file;
  (void)line;
  while (1)
  {
  }
}
#endif /* USE_FULL_ASSERT */
