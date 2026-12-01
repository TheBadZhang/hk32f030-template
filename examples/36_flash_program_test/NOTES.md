# 36_flash_program_test —— 内部 Flash 编程/擦除测试（字节编程变体）

## 一、原厂来源

| 项目 | 内容 |
| --- | --- |
| 原厂工程根 | `HK32F030M_SDK/reference/app_hk32-master/app_hk32f030m/project/` |
| 主变体原目录 | `4 Flash program_Erase test/1_FLASH_WriteAndRead_byte/` |
| 主变体源文件 | `src/main.c`、`src/usart.c`、`src/hk32f030m_it.c`、`inc/main.h`、`inc/usart.h`、`inc/hk32f030m_it.h`、`inc/hk32f030m_conf.h`、`inc/define.h` |
| 另一变体原目录 | `4 Flash program_Erase test/2_FLASH_WriteAndRead_HalfWord/`（半字编程版） |

原厂例程功能：对自定义地址 `0x08001200` 起、长 `0xE00` 的区域做
"页擦除 → 字节编程 → 32 位回读"，每轮把 32 位计数值 `DataBuf` 写入并回读，
同时 LED(PC7) 翻转、串口打印过程。

## 二、文件映射（原厂 → 本目录）

| 原厂文件 | 本目录文件 | 说明 |
| --- | --- | --- |
| `1_FLASH_WriteAndRead_byte/src/main.c` | `main.c` | 保留原厂函数与打印内容，改为调用 SDK BSP |
| `1_FLASH_WriteAndRead_byte/inc/main.h` | `main.h` | SDK 模板头：`hk32f030m.h` + `define.h` |
| `1_FLASH_WriteAndRead_byte/src/usart.c` | `bsp_usart.c`（SDK 提供） | 原厂 `USART_Configurature()` → `USART_Config()` |
| `1_FLASH_WriteAndRead_byte/inc/usart.h` | `bsp_usart.h`（SDK 提供） | 同上 |
| 原厂 `fputc/fgetc` 重定向 | `bsp_debug.c`（SDK 提供） | 统一 mpaland printf 的 `_putchar` |
| `1_FLASH_WriteAndRead_byte/src/hk32f030m_it.c` | 不提供 | 本实现不使用应用级中断，启动文件已提供全部弱定义 handler |
| 原厂 `device/stdlib/CMSIS/conf/启动文件` | 不拷贝 | 全部由 `sdk/` 提供（`hk32f030m.h` 会经 `hk32f030m_conf.h` 引入 hklib 头） |
| `2_FLASH_WriteAndRead_HalfWord/src/main.c` | `variants/2_FLASH_WriteAndRead_HalfWord/main.c` | 半字编程变体（参考源码，不参与默认构建） |

## 三、API 适配点

1. **串口初始化**：原厂 `USART_Configurature()`（自写 usart.c，PA3/PD6、115200）
   → SDK `USART_Config()`（`bsp_usart.c`，同样 PA3/PD6 AF1、115200、开 RXNE 中断）。
   打印统一走 `bsp_debug.c` 的 `_putchar`（RTT + USART1 双通道）。
2. **`printf`**：原厂依赖 newlib `printf` + `fputc` 重定向；本 SDK 链接
   `-nostdlib -nolibc` 并使用 mpaland printf（`printf.h`），由 `bsp_debug.c` 提供
   `_putchar`，因此删除原厂 `fputc/fgetc`。
3. **Flash 编程 API**：保留 `FLASH_Unlock/FLASH_Lock/FLASH_ErasePage/
   FLASH_ProgramByte`（`sdk/hklib/hk32f030m_flash.c`），`status` 类型由 `uint8_t`
   改为 `FLASH_Status`。
4. **删除原厂 `extern void FLASH_PageErase(uint32_t)`** 声明（SDK 无此符号，
   且工程实际使用的是 `FLASH_ErasePage`）。
5. **`__NOP()`**：SDK 使用 GCC CMSIS（`cmsis_gcc.h`），`__NOP()` 可用；
   原厂 Keil 的 `__nop()` 不可用，变体源码中已改为 `__NOP()`。
6. **`#include "string.h"`** 等未使用头文件已删除（`-nostdlib` 下不引入 libc）。
7. **LED 引脚**：沿用原厂 PC7 推挽输出（`RCC_AHBPeriph_GPIOC`）。
8. **中断文件**：不需要 `hk32f030m_it.c`。`bsp_usart.c` 自带强定义
   `USART1_IRQHandler`，`bsp_delay.c` 提供弱定义 `SysTick_Handler`，
   与启动文件的弱符号不冲突。
9. **16KB Flash 参数**：`FLASH_OP_ADDR=0x08001200`、`FLASH_SIZE=0xE00`
   与原厂一致（测试区 0x08001200~0x08002000）。注意：若本工程代码+常量
   超过 0x1200 字节，会与本测试区重叠，需按实际镜像大小调整（原厂亦然）。

## 四、构建说明

- 本目录源码由 xmake 目标编译，需要构建方在 `xmake.lua` 中登记 target
  （例如 `sdk_firmware("36_flash_program_test", "examples/36_flash_program_test")`），
  本移植未修改 `xmake.lua`。
- `xmake.lua` 的 `sdk_firmware()` 只收集目标目录**顶层** `*.c`，
  因此 `variants/` 子目录不会被编译。
- 编译宏：`HK32F030MF4P6`、`PRINTF_DISABLE_SUPPORT_FLOAT`、
  `PRINTF_DISABLE_SUPPORT_EXPONENTIAL`（SDK 16KB 器件默认）。

## 五、未实测说明

- 本移植**未运行 xmake 构建**（按任务约定由 lead 统一构建），
  **未在实机/仿真器上运行验证**。
- 未验证点：擦除/编程时序是否满足本芯片要求、写入地址与镜像布局是否冲突、
  LED 极性、串口打印内容正确性；`FLASH_OP_ADDR` 附近无写保护配置。
- 打印格式 `%d/%x` 由 mpaland printf 处理，已对 32 位量显式转换，
  但未做长时间运行验证。
