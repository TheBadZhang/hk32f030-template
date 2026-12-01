# 39_beep —— 蜂鸣器（BEEP）例程

## 一、原厂来源

| 项目 | 内容 |
| --- | --- |
| 原厂工程根 | `HK32F030M_SDK/reference/app_hk32-master/app_hk32f030m/project/` |
| 原目录 | `13 BEEP/` |
| 原源文件 | `src/main.c`、`src/beep.c`、`src/usart.c`、`inc/beep.h`、`inc/usart.h`（及通用 `inc/main.h`、`inc/define.h`、`inc/hk32f030m_conf.h`） |

原厂功能：串口打印 `beep test`，随后初始化 BEEP：
LSI 作为时钟源、`BEEP_Prescaler_32` 分频、TRGO 使能、PD1 复用为 AF6（BEEP 输出），
`BEEP_Cmd(ENABLE)` 后持续鸣叫。

## 二、文件映射（原厂 → 本目录）

| 原厂文件 | 本目录文件 | 说明 |
| --- | --- | --- |
| `13 BEEP/src/main.c` | `main.c` | 保留打印与初始化顺序 |
| `13 BEEP/src/beep.c` | `beep.c` | 保留原流程；补 `BEEP_TRGOPrescaler` 初始化（见第三节） |
| `13 BEEP/inc/beep.h` | `beep.h` | 删除 `<stdio.h>`；原型不变；改为 UTF-8 |
| `13 BEEP/src/usart.c` | `bsp_usart.c`（SDK 提供） | 原厂 `Usart_Init()` + `fputc` → SDK `USART_Config()` + `bsp_debug` 的 `_putchar` |
| `13 BEEP/inc/usart.h` | `bsp_usart.h`（SDK 提供） | 同上 |
| 原厂 `inc/main.h`、`inc/define.h`、`inc/hk32f030m_conf.h` | `main.h` + `sdk/include/define.h` + `sdk/include/hk32f030m_conf.h` | 全部由 SDK 提供 |
| 原厂 device / stdlib / CMSIS / 启动文件 | 不拷贝 | 由 `sdk/` 提供 |

## 三、API 适配点

1. **串口初始化 + printf**：原厂自写 `usart.c`（`Usart_Init()` + `fputc()` 重定向，
   `USART_SendData` 轮询 TXE）；本 SDK 用 `USART_Config()`（PA3/PD6、115200）
   + mpaland printf（`printf.h`）+ `bsp_debug.c` 的 `_putchar`（RTT + USART1 双通道）。
2. **BEEP 底层 API**：全部来自 SDK `sdk/hklib`：
   - `hk32f030m_beep.h/c`：`BEEP_Init()`、`BEEP_Cmd()`、`BEEP_SetPrescaler()`；
   - `hk32f030m_rcc.h`：`RCC_APB1Periph_BEEPER`、`RCC_LSICmd()`；
   - `hk32f030m_gpio.h`：`GPIO_PinAFConfig()`、`GPIO_AF_6`；
   - `hk32f030m.h`：`RCC->CSR` / `RCC_CSR_LSIRDY`。
3. **`BEEP_TRGOPrescaler` 补初始化（重要修正）**：
   原厂 `beep.c` 只给 `BEEP_Prescaler / BEEP_Clock / BEEP_TRGOCmd` 赋值，
   未初始化 `BEEP_TRGOPrescaler` 就调用 `BEEP_Init()`；SDK 的 `BEEP_Init()`
   会先 `assert_param(IS_BEEP_TRGO_PRESCALER(...))` 再写入 CFGR[4:3]，
   使用未初始化的栈值会触发断言或写入非法 TRGO 分频。
   本移植显式赋值 `BEEP_TRGO_Prescaler_128`（寄存器复位默认值），
   行为与原厂目标一致。
4. **`<stdio.h>` 移除**：原厂 `beep.h` 与 `main.c` 包含 `<stdio.h>`；
   本 SDK 用 mpaland printf，不需要 newlib 头，已删除。
5. **编译宏**：`HK32F030MF4P6`；BEEP 时钟 LSI 频率取
   `sdk/include/hk32f030m_conf.h` 的 `LSI_VALUE=128000Hz`
   （原厂 conf 常写 114000Hz，属厂商取值差异，不影响“鸣叫”功能）。
6. **不需 `hk32f030m_it.c`**：`bsp_usart.c` 自带强定义 `USART1_IRQHandler`。

## 四、构建说明

- 本目录源码由 xmake 目标编译，需要构建方在 `xmake.lua` 中登记 target
  （例如 `sdk_firmware("39_beep", "examples/39_beep")`），本移植未修改 `xmake.lua`。
- 顶层源码：`main.c`、`beep.c`、`bsp_usart.c`、`bsp_debug.c`（以及随 BSP 复制的
  `bsp_delay.c`，本用例未引用其接口但保留以保持 BSP 目录结构一致）。
- 无 `variants/`、无 `hk32f030m_it.c/h`。

## 五、未实测说明

- 本移植**未运行 xmake 构建**（按任务约定由 lead 统一构建），
  **未在实机/仿真器上运行验证**。
- 未验证点：PD1 上蜂鸣器硬件是否存在/驱动方式、BEEP 实际发声频率
  （LSI 128kHz / 32 分频）、TRGO 使能与 `BEEP_TRGO_Prescaler_128` 组合效果、
  持续鸣叫是否与预期一致。
