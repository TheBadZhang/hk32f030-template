# 35_pmu_power_test —— PMU 低功耗模式与唤醒源测试（Sleep + SysTick 唤醒）

## 来源

- 上游工程（原厂参考代码）：
  `HK32F030M_SDK\reference\app_hk32-master\app_hk32f030m\project\3 PMU and PowerConsumption Test\LowPowerMode\`
- 主变体（已移植，源码在根目录）：
  `1_SleepMode_WakeupBySystemTicker\`
  - `inc\`：`define.h`、`hk32f030m_conf.h`、`hk32f030m_it.h`、`main.h`、`mcu.h`、`usart.h`
  - `src\`：`main.c`、`mcu.c`、`usart.c`、`hk32f030m_it.c`
- 其余 9 个变体（`2_..` ~ `10_..`）：原样归档到 `variants\<原变体名>\{inc,src}`，
  只复制其中的 `.c/.h`（GBK 原编码），**不参与编译**。
- 本移植只使用 SDK 提供的库与头文件：
  `sdk\hklib`（PWR/RCC/GPIO/USART/SysTick 等）、`sdk\include`、`sdk\cmsis`、
  `sdk\third_party`（printf/RTT/fifo）。
  **没有**拷贝原厂 `device`/`stdlib`/`CMSIS`/`hk32f030m_conf.h`/启动文件；
  板级文件从 SDK 现有例程复制（见下表）。

## 本目录文件

| 文件 | 说明 |
| ---- | ---- |
| `main.c` | 主变体主程序：LED、USART、SysTick(10Hz)、MCO(SYSCLK/2)、Sleep + 'E' 命令 |
| `main.h` | SDK 例程标准聚合头：`hk32f030m.h` + `define.h` |
| `mcu.c/h` | 原厂 `mcu.c/h` 移植：`Systick_Init()`（10Hz，使能 SysTick 中断）、`MCO_Configurature()`（PC3 输出 SYSCLK/2）；`SYSCLK_FREQ=32000000ul` |
| `hk32f030m_it.c/h` | 5 个内核异常/中断向量；`SysTick_Handler` 置 `sysTickIntFlag` 唤醒标志 |
| `bsp_usart.c/h` | 复制自 `HK32F030M_SDK\examples\12_spi_flash\`：`USART_Config()` + 强 `USART1_IRQHandler` + 弱回调 `USART1_RxCpltCallback()` |
| `bsp_debug.c/h` | 复制自 `HK32F030M_SDK\examples\13_adc_single\`：`_putchar()`（RTT 通道 0 + USART1） |
| `variants\<9 个变体>\` | 其余 9 个原厂变体源码归档（GBK 原样，不参与编译） |
| `NOTES.md` | 本文件 |

> **本目录不包含 `bsp_delay.c/h`。** 本实验中 SysTick 被 `mcu.c` 的 `Systick_Init()`
> 独占为 10Hz 低功耗唤醒时基；若同时引入 `bsp_delay.c`，会出现两个 SysTick 配置者、
> 两个 `SysTick_Handler`（一强一弱），时基冲突且 `delay_ms()` 无法工作。本实验也不需要
> 毫秒延时，故不引入。

## 主变体功能

1. `ledGpioInit()`：PC7 推挽输出（PC7=LED）。
2. `USART_Config()`：115200 8-N-1，PA3=TX/PD6=RX（SDK bsp_usart，中断接收）。
3. `Systick_Init()`：`SysTick_Config(SYSCLK_FREQ/10U)`（32MHz 下 3,200,000 个时钟 = 100ms）
   + `NVIC_EnableIRQ(SysTick_IRQn)`。
4. `MCO_Configurature()`：PC3 配置为 AF5，`RCC_MCOConfig(RCC_MCOSource_SYSCLK, RCC_MCOPrescaler_2)`
   → PC3 输出 SYSCLK/2（可用示波器观察系统时钟）。
5. 初始化完成后进入 Sleep：`PWR_EnterSleepMode(PWR_Entry_WFI)`；之后每 100ms 被 SysTick
   中断唤醒，翻转 LED，然后再次进入 Sleep。
6. 串口发送 `'E'`：`led_off()`，重新装载 SysTick 的 `LOAD`（10Hz）与 `VAL`，再次进入
   Sleep（原厂命令行为，用于重新开始/测量）。

## 与上游例程的差异 / API 映射

| 上游（原厂） | 本移植（SDK） | 说明 |
| ------------ | ------------- | ---- |
| `usart.c/h` 的 `USART_Configurature()` | `bsp_usart.c` 的 `USART_Config()` | 115200 8-N-1、RXNE 中断、NVIC 优先级，SDK 实现等价 |
| `USART1_IRQHandler()` 中“读 RDR → 写入全局 `dataGet` → 回显” | `main.c` 中强定义弱回调 `USART1_RxCpltCallback(uint8_t byte)`（`dataGet=(char)byte; bsp_uart_putc(byte);`） | SDK `bsp_usart.c` 已提供**强符号** `USART1_IRQHandler`，应用层**禁止**再定义该函数；原厂中断内逻辑改为回调实现 |
| `usart.c` 的 `fputc`/`fgetc`（newlib） | SDK mpaland printf（`define.h` → `printf.h`）+ `bsp_debug.c` 的 `_putchar()`（RTT+USART1） | 不提供 `fgetc`（本变体未使用） |
| `mcu.h` 的 `#define SYSCLK_FREQ 48000000ul` | `#define SYSCLK_FREQ 32000000ul` | 原厂该值是 **HK32F0301M（48MHz）** 工程的设置；SDK `SystemInit()` 固定把 HSI 32MHz 作为 SYSCLK（`system_hk32f030m.c` 默认 `SYSCLK_SRC_HSI32M`），HK32F030M 最高 32MHz。若保留 48M，`SysTick_Config(48M/10)` 在 32MHz 下实际是 150ms 而非 100ms |
| 原厂 `sysTickIntFlag`（`uint8_t` 定义后从未使用） | `volatile uint8_t sysTickIntFlag`，作为 SysTick 唤醒标志：`SysTick_Handler` 中置 1，主循环用它判断“已被唤醒” | 有意行为修正，使程序现象符合例程名“由 SystemTicker 周期唤醒” |
| 原厂 `hk32f030m_it.c` 空 `SysTick_Handler`、空 NMI/HardFault/SVC/PendSV | 保留 5 个处理函数；`SysTick_Handler` 置唤醒标志（见上） | 向量表需要的 `SysTick_Handler` 由本文件提供，不依赖 bsp_delay 的弱定义 |
| 原厂 `main.c` 主循环 else 分支：唤醒后**不睡眠**，全速翻转 LED | 翻转 LED 后 `while (sysTickIntFlag == 0) PWR_EnterSleepMode(PWR_Entry_WFI);` 再等下一次 SysTick | 原厂代码在 Sleep 唤醒后会全速跑 LED（约一半时间在活跃状态），补充睡眠逻辑后才是“周期唤醒”的演示效果；详见 `main.c` 注释 |
| 原厂 `softWareDelay()`（500×1000 次 `__nop`，未被调用） | 删除 | 无用代码 |
| 原厂 `#include "usart.h"`、`#include "string.h"` | 删除 | 已不需要 |
| 原厂 `inc/hk32f030m_conf.h` | 不 include，使用 `sdk\include\hk32f030m_conf.h` | 避免覆盖 SDK 配置（LSI_VALUE 等） |
| 原厂 `user\inc`、`user\src` 重复副本、EWARM/MDK-ARM 工程文件 | 未复制 | 与主源码重复/非源码 |
| 原厂 `inc/hk32f030m_it.h`、`usart.h`、`define.h` | 未使用 | 使用 SDK `define.h` + 本目录精简 `hk32f030m_it.h` |
| `assert_failed()` | 保留在 `#ifdef USE_FULL_ASSERT` 内 | SDK conf 默认关闭 |

## 低功耗模式与唤醒机制（SDK API 行为）

- **Sleep**：`PWR_EnterSleepMode(entry)` —— 清 `PWR->CR` 的 LPDS 位后执行 `WFI`；`PWR_Entry_WFE`
  时执行 `__SEV(); __WFE(); __WFE();`。任意使能中断可唤醒。
- **DeepSleep（厂商实现）**：`PWR_EnterDeepSleepMode(entry)` —— SDK 的实现是先把 SYSCLK 切到
  LSI 128kHz（`Sysclk_SwitchToLSI()`：开 LSI、等稳定、FLASH latency 0、切 SYSCLK、HCLK/PCLK
  不分频、关 HSI），再调用 `PWR_EnterSleepMode()`。**它并未置 `SCB_SCR.SLEEPDEEP`**，
  严格说不是 Cortex-M0 的 DeepSleep，而是“LSI 低频 Sleep”，属于厂商命名/实现。
  参考 `sdk\hklib\src\hk32f030m_pwr.c:114-122`（原厂 stdlib 实现相同）。
  注意：该函数会关 HSI 并保持 LSI 作为 SYSCLK，唤醒后串口波特率按旧 BRR 会严重偏差。
- **Stop**：`PWR_EnterStopMode(PWR_Regulator_LowPower, entry)` —— 置低功耗稳压器 LPDS 位、
  `SCB->SCR |= SCB_SCR_SLEEPDEEP`，再 `WFI`/`WFE`，退出时清 SLEEPDEEP。WFE 分支额外等待
  `AWU->SR` 空闲并清 EXTI Line11 挂起（`hk32f030m_pwr.c:136-179`）。
- 唤醒源相关外设：EXTI（`EXTI_Line4` 对应 PB4、`EXTI_Line11` 对应 AWU）、AWU 定时器
  （`AWU_CLKConfig(AWU_CLK_LSI128)`、`AWU_TimerCounterAndStart()`）、BEEP+ADC 模拟看门狗
  （BEEP TRGO 触发 ADC AWD，EXTI_Line8）。

## 变体清单（`variants\`，均不参与编译）

原厂 `LowPowerMode` 共 10 个变体，主变体 1 已移植到根目录；以下 9 个保留 `inc\`、`src\`
下全部 `.c/.h` 原厂源码（GBK 原样，排除 `hk32f030m_conf.h` 与工程文件）：

| 变体目录 | 唤醒源 / 关键 API | 备注 |
| -------- | ----------------- | ---- |
| `2_SleepMode_WakeupByExit` | Sleep + `PWR_EnterSleepMode(PWR_Entry_WFI)`；PB4 下降/上拉输入 + `EXTI_Line4`（Interrupt、Rising）+ `SYSCFG_EXTILineConfig(GPIOB, PinSource4)` + `NVIC_IRQChannel=EXTI4_IRQn` | 原厂变体额外带 `src\eeprom.c`（FLASH 模拟 EEPROM，未移植头文件/未编译）；本变体归档时保留了该文件 |
| `3_DeepSleepMode_WakeupBySystemTicker` | 名称是 DeepSleep，但代码实际为：`Sysclk_SwitchToLSI()`（原厂该变体自带 `mcu.c` 实现）→ `SysTick->LOAD=(128000ul/10)-1` → `PWR_EnterSleepMode(PWR_Entry_WFI)` | 名/实不符（复制残留）；`128000` 与 SDK LSI_VALUE 一致，但 `SYSCLK_FREQ` 仍为 48MHz |
| `4_DeepSleepMode_WakeupByExit` | `PWR_EnterDeepSleepMode(PWR_Entry_WFE)`（内部先切 LSI 再 Sleep）+ `EXTI_Line4`（Event、Rising）+ `EXTI_PortSourceGPIOB/EXTI_PinSource4`（无 NVIC） | 主循环 `led_off()` → DeepSleep → LED 翻转两次 |
| `5_StopModeWithRegLowPower_WakeupByExitInterrupt` | `PWR_EnterStopMode(PWR_Regulator_LowPower, PWR_Entry_WFI)` + `EXTI_Line4`（Interrupt、Rising）+ `NVIC_IRQChannel=EXTI4_IRQn` | Stop + WFI |
| `6_StopModeWithRegLowPower_WakeupByAwuTimerInterrupt` | Stop + WFI；`AWU_CLKConfig(AWU_CLK_LSI128)` + `while(0==AWU_TimerCounterAndStart(0x3FFFF))` + `EXTI_Line11`（Interrupt、Rising）+ NVIC | AWU 定时器周期唤醒 |
| `7_StopModeWithRegLowPower_WakeupByBeeperAdcSampleInterrupt` | Stop + WFI；BEEP（TRGO 触发 ADC 采样，BEEP->CFGR/CR 直接配置）+ ADC1 直接寄存器配置（`ADC_CR2_WAKE_EN`、`ADC_CHSELR_CHSEL1`=AIN1/PD6、`ADC_CFGR1_AWDEN`、`ADC_CCR_VREFEN`、等 `ADC_ISR_ADRDY`）+ `ADC1->TR` 设置上下阈值 + `EXTI_Line8`（Interrupt、Rising_Falling） | BEEP/ADC 采样唤醒（模拟看门狗） |
| `8_StopModeWithRegLowPower_WakeupByExitEvent` | Stop + `PWR_Entry_WFE`；`EXTI_Line4`（Event、Rising_Falling）+ `EXTI_PortSourceGPIOB/PinSource4`（无 NVIC） | Stop + WFE 事件唤醒 |
| `9_StopModeWithRegLowPower_WakeupByAwuTimerEvent` | Stop + WFE；`AWU_CLKConfig(AWU_CLK_LSI128)` + `AWU_TimerCounterAndStart(0xff)` + `EXTI_Line11`（Event、Rising_Falling） | AWU 事件唤醒 |
| `10_StopModeWithRegLowPower_WakeupByBeeperAdcSampleEvent` | Stop + WFE；BEEP/ADC 采样配置同变体 7，但 `EXTI_Line8`（Event、Rising_Falling） | BEEP/ADC 采样事件唤醒 |

补充：

- 所有变体 `inc\mcu.h` 的 `SYSCLK_FREQ` 均为 `48000000ul`（HK32F0301M 设置），若将来启用
  变体需按主变体方式改为 32MHz。
- MCO 分频：变体 2 为 `RCC_MCOPrescaler_2`，其余变体（含主变体 1）为 `RCC_MCOPrescaler_1`。
- 变体源码引用原厂 `usart.h`（`USART_Configurature()`、`usart.c` 中的 `USART1_IRQHandler`）、
  原厂 `mcu.h` 等，启用前必须按主变体的方式改用 SDK `bsp_usart.c/h` 与 SDK API；
  部分变体（7/10）直接写 ADC/BEEP 寄存器，需确认 SDK `hk32f030m_adc.h`/`hk32f030m_beep.h`
  中同名宏已存在。
- 变体源码编码为 **GBK**（与原厂一致），直接阅读时部分编辑器可能显示乱码；本移植未转码，
  以便与上游逐字对照。

## 构建

本子任务**未修改** `xmake.lua`，也**未运行**构建（由 lead 统一构建）。lead 在
`HK32F030M_SDK\xmake.lua` 中加入类似
`sdk_firmware("35_pmu_power_test", "examples/35_pmu_power_test")` 的 target 后即可
`xmake build 35_pmu_power_test`。

- `sdk_firmware` 使用 `add_files(srcdir/*.c)` 非递归收集，`variants\` 子目录不会参与编译。
- 本目录 `.c` 只依赖 SDK `sdk\hklib` 与 `sdk\include`/`sdk\cmsis`，无额外依赖。

## 未实测说明与注意事项

- 本移植只完成**源码级移植**与 `arm-none-eabi-gcc -fsyntax-only` 语法自检（使用与 xmake
  完全一致的 `-D`/`-I`/告警参数），**未运行 xmake 构建、未链接、未在真实硬件上运行**：
  低功耗电流、唤醒时序、SysTick 10Hz 间隔、MCO 输出、串口 'E' 命令均未实测。
- 低功耗模式下调试器连接可能断开，复现时注意调试器配置；Stop 模式唤醒后系统时钟配置
  与原厂行为一致（SDK 未自动恢复 HSI）。
- SysTick 与 `bsp_delay.c` 不可同时引入（见上文“本目录文件”说明）；若后续想把本变体改成
  `delay_ms()` 实现，应删除 `mcu.c` 的 `Systick_Init()` 或 `bsp_delay.c` 的 SysTick 配置。
- 进入 Sleep 前应确保没有未清的挂起中断，否则 `WFI` 可能立即返回；本变体使用 SysTick
  周期中断唤醒，若发现 LED 闪烁间隔异常，先检查 SysTick 预装值（`SYSCLK_FREQ/10`）与
  `SystemCoreClock` 是否一致。
- 原厂 `sysTickIntFlag` 的行为修正是有意的；若要与原厂代码逐字对照，可把 `it.c` 的
  `SysTick_Handler` 清空、并删除主循环的 `while (sysTickIntFlag == 0)` 睡眠等待。
- 若在硬件上观察功耗：主变体 Sleep 下 SysTick 仍在运行（10Hz 中断），只能看到 IC 在
  Sleep/唤醒之间周期性切换，不是最低功耗模式；最低功耗测试请参考原厂 Stop 变体。
