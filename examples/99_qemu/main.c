/**
  ******************************************************************************
  * @file    main.c
  * @author  HK32F030M_SDK
  * @brief   例程 99：QEMU 模拟器验证（Cortex-M0，无硬件环境）
  * @note    验证编译产物在 QEMU 中能否正常启动执行：
  *          1. SystemInit 时钟初始化（HK32F030M_QEMU 宏跳过校准读取）
  *          2. 启动文件 data/bss 拷贝清零
  *          3. 进入 main，通过 microbit 板载 nRF51 UART0 输出信息
  *          4. 循环运行（软件延时 + LED 操作验证不崩溃）
  *
  *          运行方法（Windows）：
  *            qemu-system-arm -machine microbit -nographic -serial file:uart_out.txt \
  *              -kernel build/bin/99_qemu/99_qemu.bin
  *
  *          @attention 为什么不使用 semihosting/printf：
  *          - Windows 上 QEMU 的 stdio chardev 有已知问题（qemu_add_wait_object failed）
  *          - microbit 的 nRF51 UART0 被 QEMU 完整实现，输出到 -serial 最可靠
  *          - HK32 的 SysTick 延时用 HCLK/8 时钟源，QEMU 中该时钟不递减会死循环，
  *            故使用软件延时
  ******************************************************************************
  */

#include "main.h"
#include "bsp_led.h"

/* ==================== microbit nRF51 UART0 ==================== */
#define UART0_BASE    0x40002000UL
#define UART0_STARTTX (UART0_BASE + 0x008)
#define UART0_ENABLE  (UART0_BASE + 0x500)
#define UART0_PSELTXD (UART0_BASE + 0x50C)
#define UART0_PSELRXD (UART0_BASE + 0x510)
#define UART0_BAUDRATE (UART0_BASE + 0x524)
#define UART0_TXD     (UART0_BASE + 0x51C)

static void uart_init(void)
{
  *(volatile uint32_t*)UART0_PSELTXD = 0xFFFFFFFF;  /* 不使用物理引脚 */
  *(volatile uint32_t*)UART0_PSELRXD = 0xFFFFFFFF;
  *(volatile uint32_t*)UART0_ENABLE  = 4;           /* UART Enabled */
  *(volatile uint32_t*)UART0_BAUDRATE = 0x00275000; /* 115200 */
  *(volatile uint32_t*)UART0_STARTTX = 1;           /* 启动发送 */
}

static void uart_putc(char c)
{
  *(volatile uint32_t*)UART0_TXD = (uint32_t)c;
}

static void uart_puts(const char* s)
{
  while (*s) uart_putc(*s++);
}

/* 简单软件延时（不依赖 SysTick，QEMU 下可靠） */
static void soft_delay(uint32_t n)
{
  volatile uint32_t i;
  for (i = 0; i < n; i++);
}

static volatile uint32_t loop_count = 0;

/**
  * @brief  主函数
  * @param  无
  * @retval 无
  */
int main(void)
{
  /* 系统时钟已由 SystemInit 配置（HK32F030M_QEMU 宏跳过 FLASH 校准读取） */

  /* microbit UART0 初始化并输出 */
  uart_init();
  uart_puts("\r\n=====================================\r\n");
  uart_puts("  HK32F030M_SDK on QEMU (Cortex-M0)\r\n");
  uart_puts("  SystemInit OK, main entered!\r\n");
  uart_puts("=====================================\r\n");

  /* LED GPIO 初始化（QEMU 中 GPIO 未实现，写操作被忽略，验证不崩溃） */
  LED_GPIO_Config();

  while (1)
  {
    loop_count++;

    /* LED 流水灯（QEMU 中无实际效果，仅验证代码执行路径） */
    LED1_ON;
    soft_delay(200000);
    LED1_OFF;
    LED2_ON;
    soft_delay(200000);
    LED2_OFF;
    LED3_ON;
    soft_delay(200000);
    LED3_OFF;

    /* 每 20 轮输出一次运行状态 */
    if ((loop_count % 20) == 0)
    {
      uart_puts(">> running... ");
      /* 简单整数转十进制输出 */
      uint32_t n = loop_count;
      char buf[12];
      int idx = 0;
      do { buf[idx++] = '0' + (n % 10); n /= 10; } while (n);
      while (idx > 0) uart_putc(buf[--idx]);
      uart_puts("\r\n");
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
