# 38_uid_64bit —— 芯片 64 位唯一 ID（UID）读取与打印

## 一、原厂来源

| 项目 | 内容 |
| --- | --- |
| 原厂工程根 | `HK32F030M_SDK/reference/app_hk32-master/app_hk32f030m/project/` |
| 原目录 | `7 64BIT_UID/64BIT_UID/` |
| 原源文件 | `src/main.c`、`src/uart.c`、`inc/uart.h`（及通用 `inc/main.h`、`inc/define.h` 等） |

原厂功能：调用 `Sys_GetDevice64BitUID()` 读取 64 位 UID（2 个 32 位字），
循环经串口打印：

```
DeviceUID UID[0]:0x%08x
DeviceUID UID[1]:0x%08x
```

## 二、文件映射（原厂 → 本目录）

| 原厂文件 | 本目录文件 | 说明 |
| --- | --- | --- |
| `64BIT_UID/src/main.c` | `main.c` | 保留 `Get64BIT_UID()` 与打印内容；延时改为 `delay_ms()` |
| `64BIT_UID/inc/main.h` | `main.h` | SDK 模板头：`hk32f030m.h` + `define.h` |
| `64BIT_UID/src/uart.c` | `bsp_usart.c`（SDK 提供） | 原厂 `Uart_Config()` → SDK `USART_Config()` |
| `64BIT_UID/inc/uart.h` | `bsp_usart.h`（SDK 提供） | 同上 |
| 原厂 `main.c` 末尾 `fputc()` 重定向 | `bsp_debug.c`（SDK 提供） | 删除原厂 newlib 重定向，统一 mpaland printf 的 `_putchar` |
| 原厂 `hk32f030m_it.c` / device / stdlib / CMSIS / conf / 启动文件 | 不提供 / 不拷贝 | 本实现无应用级中断；其余全部由 `sdk/` 提供 |

## 三、API 适配点

1. **串口初始化**：原厂 `Uart_Config()`（115200 8N1，PA3/PD6 AF1）
   → SDK `USART_Config()`（`bsp_usart.c`，同引脚同波特率，开 RXNE 中断）。
2. **printf**：原厂用 newlib printf + `fputc()`（内部 `USART_SendData/GetFlagStatus`）
   重定向；本 SDK 为 `-nostdlib -nolibc` + mpaland printf，由 `bsp_debug.c`
   提供 `_putchar`（RTT + USART1 双通道），故删除原厂 `fputc()`。
3. **UID 读取 API**：`Sys_GetDevice64BitUID(uint32_t *uid)` 由
   `sdk/hklib/src/hk32f030m_flash.c` 提供（原型在 `hk32f030m_flash.h`），
   与 `inc/main.h`（→`hk32f030m.h`→`hk32f030m_conf.h`）级联包含，无需额外移植。
4. **延时**：原厂 `for(i=0;i<10;i++) for(j=0;j<0x0fff;j++){}` 空循环在 `-Os`
   下可能被优化掉，本移植改为 `delay_init()` + `delay_ms(500)`（`bsp_delay.c`，
   SysTick 时基，`bsp_delay.c` 已提供弱定义 `SysTick_Handler`）。
5. **不需 `hk32f030m_it.c`**：`bsp_usart.c` 自带强定义 `USART1_IRQHandler`。
6. **串口引脚交换差异（风险项）**：原厂 `uart.c` 在配置完成后调用
   `USART_SWAPPinCmd(USART1, ENABLE)`（CR2 的 SWAP 位），而 SDK `bsp_usart.c`
   不启用 SWAP。本移植按 SDK 统一 BSP 未启用；若实测串口无输出，
   需核对硬件 TX/RX 接线与该 SWAP 位（可在 `USART_Config()` 后调用
   `USART_SWAPPinCmd(USART1, ENABLE)` 试验）。

## 四、构建说明

- 本目录源码由 xmake 目标编译，需要构建方在 `xmake.lua` 中登记 target
  （例如 `sdk_firmware("38_uid_64bit", "examples/38_uid_64bit")`），
  本移植未修改 `xmake.lua`。
- 顶层源码：`main.c`、`bsp_usart.c`、`bsp_debug.c`、`bsp_delay.c`；
  无 `variants/`。
- 编译宏：`HK32F030MF4P6`、`PRINTF_DISABLE_SUPPORT_FLOAT`、
  `PRINTF_DISABLE_SUPPORT_EXPONENTIAL`。

## 五、未实测说明

- 本移植**未运行 xmake 构建**（按任务约定由 lead 统一构建），
  **未在实机/仿真器上运行验证**。
- 未验证点：UID 实际值随芯片是否唯一、`%08x` 打印排列（低/高 32 位顺序与原厂
  一致，但未与芯片手册比对）、串口 SWAP 差异（见第三节第 6 条）、
  500ms 打印周期。
