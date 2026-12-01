/**
  ******************************************************************************
  * @file    main.c
  * @author  HK32F030M_SDK
  * @brief   例程 41：IAP 双区升级 —— APP（12KB 用户区）
  * @note    内存布局（16KB FLASH / 2KB SRAM 器件）：
  *            BOOT 0x08000000 ~ 0x08000FFF  4KB   （examples/40_iap_boot）
  *            APP  0x08001000 ~ 0x08003FFF  12KB  <- 本工程（hk32f030m_iap_app.ld）
  *            SRAM 0x20000000 ~ 0x200007FF  2KB   （boot/app 共用）
  *
  *          向量表偏移：
  *            Cortex-M0 没有 VTOR，SDK 的 system_hk32f030m.c 里固定
  *            VECT_TAB_OFFSET = 0x0（不能在链接期改成 0x1000），因此 APP 必须在
  *            main() 最开头执行 FLASH->INT_VEC_OFFSET = 0x1000，再开总中断；
  *            BOOT 跳转前也会代设一次（见 examples/40_iap_boot/iap.c）。
  *
  *          串口命令（USART1 115200-8N1，TX=PA3 / RX=PD6，单字符，无需回车）：
  *            U : 在 EEPROM 0x0C000000 写升级标志（A5 5A 3C C3），
  *                然后 NVIC_SystemReset() 软复位 -> BOOT 检测到标志进入串口升级；
  *            B : 直接跳转 BOOT（不写标志，BOOT 正常上电仍会跳回 APP）；
  *            I : 打印 APP 基址 / FLASH->INT_VEC_OFFSET / SystemCoreClock；
  *            H : 打印命令帮助。
  *
  *          未实测说明：本移植仅完成代码/链接层面的适配，未在真实硬件上
  *          验证升级流程（见 NOTES.md）。
  ******************************************************************************
  */
#include "main.h"
#include "bsp_usart.h"
#include "bsp_delay.h"
#include "bsp_led.h"
#include "bsp_debug.h"

/* 升级请求标志魔数（与 examples/40_iap_boot/iap.c 保持一致） */
static const uint8_t s_flag_magic[IAP_EEPROM_FLAG_LEN] = { 0xA5U, 0x5AU, 0x3CU, 0xC3U };

/**
  * @brief  在硬件 EEPROM 写入升级请求标志
  * @param  无
  * @retval 0 成功，-1 失败
  * @note   EEPROM 擦除后为随机值（手册），必须先擦除再编程；
  *         该区域共 448 字节（0x0C000000~0x0C0001BF），本例只占前 4 字节。
  */
static int app_eeprom_write_flag(void)
{
  uint32_t i;
  FLASH_Status status = FLASH_COMPLETE;

  FLASH_Unlock();
  for (i = 0U; (i < IAP_EEPROM_FLAG_LEN) && (status == FLASH_COMPLETE); i++)
  {
    status = EEPROM_EraseByte(IAP_EEPROM_FLAG_ADDR + i);
  }
  for (i = 0U; (i < IAP_EEPROM_FLAG_LEN) && (status == FLASH_COMPLETE); i++)
  {
    status = EEPROM_ProgramByte(IAP_EEPROM_FLAG_ADDR + i, s_flag_magic[i]);
  }
  FLASH_Lock();

  return (status == FLASH_COMPLETE) ? 0 : -1;
}

/**
  * @brief  跳转前外设复位：关 SysTick、清 NVIC、复位 APP 用过的外设/时钟树
  * @param  无
  * @retval 无
  * @note   与 BOOT 侧实现相同；APP 的 SystemInit() 会重新配置时钟（32MHz）。
  */
static void app_peripherals_deinit(void)
{
  /* 1. 关闭 SysTick */
  SysTick->CTRL = 0U;
  SysTick->LOAD = 0U;
  SysTick->VAL  = 0U;

  /* 2. 关闭并清除所有 NVIC 中断（Cortex-M0 只有 32 根中断线，1 个寄存器即可） */
  NVIC->ICER[0] = 0xFFFFFFFFU;
  NVIC->ICPR[0] = 0xFFFFFFFFU;

  /* 3. 复位 APP 使用过的外设：USART1（BOOT 重新初始化） */
  RCC_APB2PeriphResetCmd(RCC_APB2Periph_USART1, ENABLE);
  RCC_APB2PeriphResetCmd(RCC_APB2Periph_USART1, DISABLE);

  /* 4. 复位时钟配置（HSI 保持开启；BOOT 的 SystemInit 重新切到 32MHz） */
  RCC_DeInit();
}

/**
  * @brief  跳转到 BOOT 区（0x08000000）
  * @param  无
  * @retval 无（BOOT 无效时返回 APP 并打印错误）
  * @note   Cortex-M0 无 VTOR。APP 运行时 FLASH->INT_VEC_OFFSET=0x1000，
  *         此时物理地址 0x08000000~0x080000FF 不可访问，因此必须先把
  *         INT_VEC_OFFSET 清 0 切回 BOOT 向量表，再读取 BOOT 的初始 MSP/入口。
  */
static void app_jump_to_boot(void)
{
  uint32_t sp;
  uint32_t entry;

  printf("\r\n[APP] jump to BOOT @0x%08X ...\r\n", (unsigned)IAP_BOOT_BASE);
  delay_ms(20U);   /* 等提示信息从串口移位寄存器发完 */

  __disable_irq();

  /* 先切回 BOOT 的向量表，否则 0x08000000~0x080000FF 无法读取 */
  FLASH->INT_VEC_OFFSET = IAP_BOOT_VECTOR_OFFSET;

  sp    = *(__IO uint32_t *)(IAP_BOOT_BASE);
  entry = *(__IO uint32_t *)(IAP_BOOT_BASE + 4U);

  /* 检查栈顶（必须落在 2KB SRAM 内）和 Reset_Handler（必须在 BOOT 区） */
  if (((sp & 0x03U) != 0U) || (sp <= IAP_RAM_BASE) || (sp > IAP_RAM_END)
      || ((entry & 0x01U) == 0U) || (entry < IAP_BOOT_BASE) || (entry >= IAP_BOOT_END))
  {
    /* BOOT 无效：恢复 APP 自己的向量表并留在 APP */
    FLASH->INT_VEC_OFFSET = IAP_APP_VECTOR_OFFSET;
    __enable_irq();
    printf("[APP] BOOT image invalid (SP=0x%08X, PC=0x%08X), stay in APP\r\n",
           (unsigned)sp, (unsigned)entry);
    return;
  }

  app_peripherals_deinit();
  __set_MSP(sp);        /* 切换到 BOOT 初始栈顶 */
  __set_PRIMASK(0U);    /* 开总中断（BOOT main() 会重新初始化） */
  ((void (*)(void))entry)();   /* 函数指针跳转 */
}

/**
  * @brief  打印 APP 内存布局 / 向量表信息
  * @param  无
  * @retval 无
  */
static void app_print_info(void)
{
  printf("\r\n[APP] ---- memory info ----\r\n");
  printf("  APP  base: 0x%08X (12KB, end 0x%08X)\r\n",
         (unsigned)IAP_APP_BASE, (unsigned)IAP_APP_END);
  printf("  BOOT base: 0x%08X (4KB, end 0x%08X)\r\n",
         (unsigned)IAP_BOOT_BASE, (unsigned)IAP_BOOT_END);
  printf("  RAM: 0x%08X ~ 0x%08X (2KB)\r\n",
         (unsigned)IAP_RAM_BASE, (unsigned)IAP_RAM_END);
  printf("  FLASH->INT_VEC_OFFSET: 0x%08X (expect 0x%08X)\r\n",
         (unsigned)FLASH->INT_VEC_OFFSET, (unsigned)IAP_APP_VECTOR_OFFSET);
  printf("  APP initial MSP: 0x%08X, Reset_Handler: 0x%08X\r\n",
         (unsigned)(*(__IO uint32_t *)IAP_APP_BASE),
         (unsigned)(*(__IO uint32_t *)(IAP_APP_BASE + 4U)));
  printf("  SystemCoreClock: %u Hz\r\n", (unsigned)SystemCoreClock);
}

/**
  * @brief  打印串口命令帮助
  * @param  无
  * @retval 无
  */
static void app_print_help(void)
{
  printf("\r\n[APP] ---- commands (single char, no CR/LF) ----\r\n");
  printf("  U : write EEPROM upgrade flag and NVIC_SystemReset() -> BOOT upgrade\r\n");
  printf("  B : jump to BOOT directly (without upgrade flag)\r\n");
  printf("  I : print APP memory / vector table info\r\n");
  printf("  H : print this help\r\n");
}

/**
  * @brief  主函数
  * @param  无
  * @retval 无
  * @note   第 1 步必须是设置向量表偏移：APP 位于 0x08001000，
  *         而 SDK SystemInit 里 VECT_TAB_OFFSET 固定为 0x0。
  */
int main(void)
{
  uint32_t last_tick;
  uint8_t  ch;

  /* ① 重映射中断向量表到 APP 基址（0x1000），再开总中断。
   *    BOOT 跳转前已代设一次，这里再设一次保证 APP 单独复位/调试时也正确。 */
  FLASH->INT_VEC_OFFSET = IAP_APP_VECTOR_OFFSET;
  __enable_irq();

  /* ② 板级初始化：SysTick 1ms、USART1 115200-8N1、printf 后端（RTT+UART）、LED */
  delay_init();
  USART_Config();
  bsp_debug_init();
  LED_GPIO_Config();

  printf("\r\n========================================\r\n");
  printf("HK32F030M_SDK IAP APP (example 41)\r\n");
  printf("APP: 0x%08X 12KB | BOOT: 0x%08X 4KB | RAM: 2KB\r\n",
         (unsigned)IAP_APP_BASE, (unsigned)IAP_BOOT_BASE);
  printf("UART: USART1 115200-8N1 (TX=PA3, RX=PD6)\r\n");
  printf("Commands: U=upgrade(EEPROM flag+reset) B=jump to BOOT I=info H=help\r\n");
  printf("========================================\r\n");

  last_tick = hal_get_tick();

  /* ③ 主循环：500ms LED2（绿色 PC7）闪烁 + 串口单字符命令 */
  while (1)
  {
    if (Usart_RxRead(&ch, 1U) == 1U)
    {
      switch (ch)
      {
        case IAP_CMD_UPGRADE_CH:
        case (uint8_t)'u':
          printf("\r\n[APP] write EEPROM upgrade flag @0x%08X ...\r\n",
                 (unsigned)IAP_EEPROM_FLAG_ADDR);
          if (app_eeprom_write_flag() != 0)
          {
            printf("[APP] EEPROM write failed, cancel upgrade\r\n");
          }
          else
          {
            printf("[APP] flag written (A5 5A 3C C3), system reset -> BOOT\r\n");
            delay_ms(50U);          /* 等串口发完 */
            NVIC_SystemReset();     /* 软复位：BOOT 检测到标志进入串口升级 */
          }
          break;

        case IAP_CMD_BOOT_CH:
        case (uint8_t)'b':
          app_jump_to_boot();
          break;

        case IAP_CMD_INFO_CH:
        case (uint8_t)'i':
          app_print_info();
          break;

        case IAP_CMD_HELP_CH:
        case (uint8_t)'h':
        case (uint8_t)'?':
          app_print_help();
          break;

        case (uint8_t)'\r':
        case (uint8_t)'\n':
          break;    /* 忽略回车换行，便于串口终端输入 */

        default:
          if ((ch >= 0x20U) && (ch < 0x7FU))
          {
            printf("\r\n[APP] unknown command '%c', send H for help\r\n", (char)ch);
          }
          break;
      }
    }

    /* 500ms 心跳：绿色 LED 闪烁，表示 APP 正常运行 */
    if ((hal_get_tick() - last_tick) >= 500U)
    {
      last_tick += 500U;
      LED2_TOGGLE;
    }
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
