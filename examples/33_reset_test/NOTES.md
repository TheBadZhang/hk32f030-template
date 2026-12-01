# 例程 33：复位测试（Reset Test）移植说明

本目录是 HK32F030M_SDK 的复位测试例程，移植自原厂 `1 Reset Test` 工程中的
**1.2 Software Reset Test** 变体。复位原因通过读取 RCC 复位标志判断，并用串口打印；
主循环每约 1s 触发一次软件复位，可观察“上电复位 → 软件复位 → 软件复位 → …”的循环。

---

## 1. 原厂来源

- 原厂工程根目录：
  `HK32F030M_SDK\reference\app_hk32-master\app_hk32f030m\project\1 Reset Test\`
- 目录下共 6 个变体（每个变体自带 Keil/IAR 工程文件、device/stdlib/CMSIS/启动文件、
  `user/` 目录重复副本；**本移植只取用户源码，上述厂商文件一律未复制**）：

  | 变体目录（原样保留空格） | 复位方式 |
  | --- | --- |
  | `1.1 External Reset NRST Pin Test` | 外部 NRST 引脚复位 |
  | `1.2 Software Reset Test` | 软件复位（NVIC_SystemReset） |
  | `1.3 Power Reset test` | 上电/电源复位 |
  | `1.4 IWDG  Reset test` | 独立看门狗 IWDG 复位 |
  | `1.5 WWDG Reset test` | 窗口看门狗 WWDG 复位 |
  | `1.6 LowPower Reset Test` | 低功耗（STOP）/选项字节相关复位 |

- 每个变体的用户源码结构一致：
  - `inc/`：`define.h`、`hk32f030m_conf.h`、`hk32f030m_it.h`、`main.h`、`uart.h`
  - `src/`：`hk32f030m_it.c`、`main.c`、`uart.c`
- 原厂用户源码为 **GBK 编码**；本目录根文件已转写为 UTF-8。
- 原厂 `uart.c` 被替换为 SDK 的 `bsp_usart.c/h`；原厂 `hk32f030m_conf.h`、
  device/CMSIS 头文件、启动文件均未复制（SDK 自带）。

## 2. 主变体与选择理由

主变体 = **1.2 Software Reset Test**。理由：

1. 用 `NVIC_SystemReset()` 触发纯内核软件复位，不依赖看门狗、电源、选项字节等外设，
   也无需按键/掉电等人工操作，上电即可自动、反复验证，最适合作为默认例程；
2. 复位原因通过 RCC 复位标志判断并打印，是“复位测试”主题最直接、最通用的演示；
3. 与其余变体共用同一套框架（`Uart_Config` + `Reset_Init` + 主循环），移植面最小；
4. 原厂 1.2 目录中该工程注释有复制粘贴笔误（注释写“复位源来自 IWDG”），实际行为是
   软件复位，移植时以代码为准。

本目录最终参与编译的文件：

| 文件 | 来源 | 说明 |
| --- | --- | --- |
| `main.c` / `main.h` | 原厂 1.2 `src/` `inc/` | 移植、改为 SDK 风格头文件 |
| `hk32f030m_it.c` / `hk32f030m_it.h` | 原厂 1.2 `src/` `inc/` | 保留 5 个 Cortex-M0 内核服务函数；`SysTick_Handler` 增加 `hal_tick_inc()` |
| `bsp_usart.c` / `bsp_usart.h` | `examples\12_spi_flash` | 替换原厂 `uart.c/h` |
| `bsp_debug.c` / `bsp_debug.h` | `examples\13_adc_single` | 为 mpaland printf 提供 `_putchar`（RTT 通道 0 + USART1） |
| `bsp_delay.c` / `bsp_delay.h` | `template\` | SysTick 1ms 时基，提供 `delay_init()` / `delay_ms()` |
| `variants\...` | 原厂其余 5 个变体 | 仅源码参考，见第 3 节 |

## 3. 其余变体（`variants\`，不参与编译）

`variants\<原变体名>\inc` 与 `variants\<原变体名>\src` 保存原厂其余 5 个变体的
用户 `.c/.h` 源码（保持原相对结构、GBK 编码），仅作移植参考：

| 变体 | 核心 API / 触发方式 | 观察方式 |
| --- | --- | --- |
| `1.1 External Reset NRST Pin Test` | 读取 `RCC_FLAG_PORRST` / `RCC_FLAG_PINRST`，打印后 `RCC_ClearFlag()`；主循环空转 | 按板载复位键（NRST）复位，串口打印 PinReset |
| `1.3 Power Reset test` | 读取 `RCC_FLAG_PORRST` / `RCC_FLAG_PINRST`，打印后空循环 | 重新上电观察上电复位打印 |
| `1.4 IWDG  Reset test` | `IWDG_Config(IWDG_Prescaler_64, 625)`（约 1s 溢出）后不喂狗 | 系统约 1s 被 IWDG 复位一次，打印 IWDG 复位源 |
| `1.5 WWDG Reset test` | `WWDG_Config(0x7F, 0x5F, WWDG_Prescaler_8)` + 窗口看门狗中断，主循环不喂狗 | 系统被 WWDG 复位，打印 WWDG 复位源 |
| `1.6 LowPower Reset Test` | 改写选项字节（`FLASH_OB_UserConfig`）+ `PWR_EnterStopMode(PWR_Regulator_LowPower, PWR_Entry_WFE)` | 进入 STOP 后由低功耗唤醒/复位，打印 LPWR 复位源 |

注意事项：

- `variants\` 是子目录，xmake 的 `sdk_firmware()` 只编译例程根目录 `*.c`（非递归），
  因此这些源码**不参与编译**，仅作资料保留；
- 变体保留原厂 `uart.c/h` 与 `define.h`，但**未复制**原厂 `hk32f030m_conf.h`，
  也不保证能独立编译（原厂 device/stdlib/CMSIS/启动文件未复制）；
- 原厂变体 1.1/1.3/1.4/1.5/1.6 的 `else if (RCC_GetFlagStatus(...))` 缺少 `!= RESET`，
  1.2 的 softReset 判断同样如此；本移植的统一写法加了 `!= RESET`（见第 4 节）。

## 4. API 映射与与 SDK BSP 的差异

| 原厂实现 | 本移植实现 | 说明 |
| --- | --- | --- |
| `uart.c` / `Uart_Config()` | `bsp_usart.c` / `USART_Config()` | USART1，115200 8-N-1，TX=PA3(AF1)、RX=PD6(AF1)，引脚与原厂一致 |
| `uart.c` 的发送/`fputc` 重定向 | `bsp_usart.c`：`Usart_SendByte()` / `Usart_SendString()`；printf 底层走 `bsp_debug.c` 的 `_putchar()` | SDK 使用 mpaland printf（`printf.h`），**禁止 newlib printf/fputc**；本工程只用到 `printf` |
| 原厂 `printf` 输出 | mpaland `printf`（宏 `printf` → `printf_`）+ `_putchar` | 同时输出到 SEGGER RTT 通道 0 与 USART1，未初始化时 RTT/USART 自动丢弃 |
| 原厂嵌套 `for` 忙等延时（`60 × 60000` 次空循环） | `bsp_delay.c` 的 `delay_init()` + `delay_ms(1000)` | SysTick 1ms 时基；`hk32f030m_it.c` 中强定义 `SysTick_Handler` 调用 `hal_tick_inc()`，否则 `delay_ms` 会死等 |
| `SoftWare_RestConfig()` 内 `NVIC_SystemReset()` | 保持不变（`NVIC_SystemReset()` 来自 CMSIS `core_cm0.h`） | 函数名保留原厂拼写，便于与原厂源码对照 |
| `RCC_GetFlagStatus(RCC_FLAG_PORRST/SFTRST)`、`RCC_ClearFlag()` | hklib RCC API 不变 | 复位标志 `RCC_FLAG_PINRST/PORRST/SFTRST/IWDGRST/WWDGRST/LPWRRST` 均可直接使用 |
| 原厂 `hk32f030m_conf.h`、device header、启动文件 | SDK `hk32f030m.h` + `sdk\include\hk32f030m_conf.h`（由 `hk32f030m.h` 自动包含） | 器件宏 `HK32F030MF4P6` 由 `xmake.lua` 全局定义，例程内无需再定义 |
| 原厂 `define.h` / 启动 | SDK `define.h`（含 mpaland printf）+ `startup\startup_hk32f030m.s`（中断弱定义） | 注意：本 SDK 的 `SystemInit()` 末尾直接调用 `main()`，复位后自动重新进入 main |
| `assert_failed(uint8_t*, uint32_t)` | 不编译；仅保留 `#ifdef USE_FULL_ASSERT` 下 `void assert_failed(char*, uint32_t)` | SDK 默认未启用 `USE_FULL_ASSERT`，签名与 SDK `hk32f030m_conf.h` 一致 |
| 原厂 1.2 `Reset_Init()` 打印后未清标志 | **补充 `RCC_ClearFlag()`** | 原厂 1.2 遗漏清除，PORRST 标志会一直保留，导致后续软件复位被误判为“上电复位”；1.1/1.5 原厂有清除。这是本移植对 1.2 的唯一功能性修正 |
| 原厂 1.2 `SoftWare_RestConfig()` 无提示 | 触发前新增一行 `printf("Software reset now ...")` | 便于串口观察复位时序；文案其余部分保留原厂（含 `SystemRest` 原拼写） |
| 复位原因判断顺序 | 保持原厂：上电复位 → 软件复位 → 其它 | 1.6 变体为 低功耗复位 → 上电复位 → 其它，未移植 |

## 5. 编译验证与硬件实测说明

- **未运行 xmake 构建**：本 target 尚未在 `xmake.lua` 中注册，由 lead 统一注册并构建；
  本目录未被 `xmake.lua` 引用，也不含构建产物。
- 已用 `arm-none-eabi-gcc` 按 `xmake.lua` 中的同一套参数（`-mcpu=cortex-m0 -mthumb
  -mfloat-abi=soft -Os -flto -Wall -Wextra -Werror -nostdlib -nolibc`、相同头文件路径与
  宏 `HK32F030MF4P6` + `PRINTF_DISABLE_SUPPORT_*`）对手工拷贝的完整源码集合
  （本目录 5 个 `.c` + SDK 启动文件 + hklib + system + port + printf + RTT + fifo）
  做了一次离线编译与链接验证（临时对象在 `%TEMP%`，未写入仓库）：
  - 编译：30 个源文件，0 错误 0 警告（`-Werror` 下通过）；
  - 链接（`startup/linker/hk32f030m_flash_16k_2k.ld`）：通过，
    FLASH 使用 4576 B（16 KB 的 27.93%），RAM 使用 736 B（2 KB 的 35.94%）。
- **未在真实 HK32F030MF4P6 硬件上实测**。按代码逻辑预期：上电后串口（115200 8-N-1）
  先打印 `SystemRest by power on reset ...`，之后每约 1s 打印
  `SystemRest by softReset ...` 并复位一次；J-Link RTT Viewer 通道 0 可同步看到输出。
  遗留风险：
  - 不同开发板的 USART1 引脚/外部晶振配置可能不同（BSP 默认 PA3/PD6、内部时钟）；
  - `bsp_delay` 的 SysTick 时基依赖 `SystemCoreClock` 正确，若时钟配置改变需复核；
  - 其余 5 个变体（尤其是 1.6 的选项字节操作）风险较高，未实测；
  - 本 SDK 的 `SystemInit()` 直接调用 `main()`，若后续更换启动文件需同步调整。
