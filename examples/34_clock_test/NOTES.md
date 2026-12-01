# 34_clock_test —— LSI RC 振荡器作为系统时钟 + MCO 输出测试

## 来源

- 上游工程（原厂参考代码）：
  `HK32F030M_SDK\reference\app_hk32-master\app_hk32f030m\project\2 Clock Test\`
  - 主变体（已移植）：`2 LSI 114Khz RC oscillator test\`
    - `inc\`：`define.h`、`hk32f030m_conf.h`、`hk32f030m_it.h`、`main.h`、`uart.h`
    - `src\`：`main.c`、`uart.c`、`hk32f030m_it.c`
  - 子变体（仅归档）：`1_External Inputclock test\` → `variants\1_External Inputclock test\`
- 本移植只使用 SDK 提供的库与头文件：
  `sdk\hklib`（RCC/GPIO）、`sdk\include`、`sdk\cmsis`（device/core）、`sdk\third_party`（printf/RTT/fifo）。
  **没有**拷贝原厂 `device`/`stdlib`/`CMSIS`/`hk32f030m_conf.h`/启动文件。
- 板级支持文件从 SDK 现有例程复制，保证风格一致（见“本目录文件”）。

## 本目录文件

| 文件 | 说明 |
| ---- | ---- |
| `main.c` | 主程序：USART 初始化 → 运行时把 SYSCLK 切到 LSI → MCO 输出 → PC7 翻转 |
| `main.h` | SDK 例程标准聚合头：`hk32f030m.h` + `define.h` |
| `hk32f030m_it.c` | 5 个内核异常/中断向量；`SysTick_Handler` 调 `hal_tick_inc()` 提供时基 |
| `hk32f030m_it.h` | 上述 5 个处理函数声明 + `assert_failed` 声明 |
| `bsp_usart.c/h` | 复制自 `HK32F030M_SDK\examples\12_spi_flash\`：`USART_Config()`、发送/接收环形缓冲、弱回调 `USART1_RxCpltCallback()` |
| `bsp_debug.c/h` | 复制自 `HK32F030M_SDK\examples\13_adc_single\`：`bsp_debug_init()` / `_putchar()`（RTT 通道 0 + USART1） |
| `bsp_delay.c/h` | 复制自 `HK32F030M_SDK\template\`：`delay_init()` / `delay_ms()` 等 SysTick 1ms 时基 |
| `variants\1_External Inputclock test\` | 原厂另一子变体源码归档（GBK 原样，不参与编译） |
| `NOTES.md` | 本文件 |

## 实验功能与主变体选择

原厂 `2 Clock Test` 提供两个变体：

1. `1_External Inputclock test`：外部输入时钟作为 SYSCLK，PC4/PC3 输出 MCO（/128 分频），PC7 翻转。
2. `2 LSI 114Khz RC oscillator test`：把 SYSCLK 切到内部 LSI RC 振荡器，PC4/PC3 输出 MCO
   （原厂代码为 1 分频），PC7 翻转。

本移植选择 **2 LSI 变体为主变体**，理由：

- 不依赖外部晶振/外部时钟源，最小系统板即可验证，适合模板工程的默认板级配置；
- 同时覆盖“系统时钟切换（HSI→LSI）”与“MCO 时钟输出”两个知识点；
- 外部时钟变体依赖特定硬件，作为源码归档保留在 `variants\`。

## 时钟切换方式与 LSI 差异（重点）

### 原厂做法 vs 本移植

- 原厂：通过修改 `inc\hk32f030m_conf.h` 中的 `SYSCLK_SOURCE` 宏，让原厂
  `system_hk32f0301m.c` 在启动 `SystemInit()` 中调用 `SetSysClockToLSI()`，**启动阶段**就完成
  时钟切换。
- 本移植：SDK 的 `sdk\cmsis\device\source\system_hk32f030m.c` 同样支持 `SYSCLK_SOURCE`
  编译期宏（默认 `SYSCLK_SRC_HSI32M`），但该文件属于 SDK 公共 object、由所有例程共享，
  例程不能单独改其编译宏。因此改为在 `main()` 中**运行时**切换（`SystemClock_Config_LSI()`）：

  ```c
  RCC_LSICmd(ENABLE);                                  /* 开 LSI */
  while (RCC_GetFlagStatus(RCC_FLAG_LSIRDY) == RESET); /* 等 LSI 稳定 */
  RCC_SYSCLKConfig(RCC_SYSCLKSource_LSI);              /* SYSCLK 选 LSI */
  while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_LSI); /* 等切换完成 */
  SystemCoreClockUpdate();                             /* 更新 SystemCoreClock */
  ```

- 注意：时钟源选择值 `RCC_SYSCLKSource_LSI == RCC_CFGR_SW_LSI == 0x03`，而状态位
  `RCC_CFGR_SWS_LSI == 0x0C`，两者不能混用；`RCC_GetSYSCLKSource()` 返回的是 SWS 状态位
  （0x0C），不是 0x03。
- FLASH 等待周期：原厂 `SetSysClockToLSI()` 会设 `FLASH_Latency_0`；本移植运行期切换时
  未改 `FLASH->ACR`（HSI 32MHz 下为 2），对更慢的 LSI 仍安全，只影响取指性能。

### LSI_VALUE 差异（114000 vs 128000）

| 位置 | LSI_VALUE |
| ---- | --------- |
| 原厂 `2 LSI 114Khz RC oscillator test\inc\hk32f030m_conf.h` | `114000` |
| SDK `sdk\include\hk32f030m_conf.h`（本移植实际使用） | `128000` |

- 本移植**不 include 原厂 conf**（避免覆盖 SDK 配置），`RCC_GetClocksFreq()`、
  `SystemCoreClockUpdate()`、`USART_Init()` 的波特率计算一律按 SDK 的 `128000`。
- `main.c` 顶部用局部宏 `CLOCK_TEST_LSI_VALUE_UPSTREAM (114000UL)` 保留原厂数值，
  仅用于串口打印对照，**不参与**任何频率/延时/波特率计算。
- 若芯片实际 LSI 频率为 114kHz 而软件按 128000 计算，则所有“按 LSI 计算的频率/时基”
  偏高约 12%；MCO 输出的是真实 LSI 频率（以实测为准）。LSI 本身随温度/电压有偏差，
  114000/128000 都只是标称值。

### 原厂旧版 stdlib 的 RCC_GetClocksFreq LSI bug

原厂参考代码库中的旧版 stdlib（如
`reference\app_hk32-master\app_hk32f030m\project\18 IAP_withoutApp_boot\IAP_App\source\stdlib\src\hk32f030m_rcc.c:607-609`）
在 `RCC_GetClocksFreq()` 的 `case 0x0C /* LSI */` 分支**缺少 `break;`**，会穿透到 `default`
把 `SYSCLK_Frequency` 覆盖成 `HSI_VALUE`，导致按 LSI 时钟计算串口波特率错误。
SDK 已修复该问题（`sdk\hklib\src\hk32f030m_rcc.c:609` 补了 `break;` 并加中文注释），
本移植依赖 SDK 的修复版本。

### 串口波特率影响

- `USART_Config()` 在 HSI 32MHz 下按 BRR=278 配置 115200。切换到 LSI 后，USART1 的时钟
  变为 PCLK≈128kHz，而 BRR 不会自动重算 → 实际波特率降到约 460bps（若 LSI=114kHz 约
  410bps），此时任何 printf 输出都不可读。
- 因此本移植**只在切换前打印提示**，并用 `delay_ms(10)` 等串口发送完成后再切时钟；
  切换后不再使用串口。
- 若确实需要在 LSI 下继续使用串口：切换完成后重新调用 `USART_Config()`（此时
  `RCC_GetClocksFreq()` 会按 `LSI_VALUE=128000` 重新计算 BRR，可配出接近 115200 的波特率），
  但受 LSI 实际偏差影响，误差约 ±11%。

## 与上游例程的差异

1. **uart.c/uart.h → bsp_usart.c/h**：`Uart_Config()` 对应 `USART_Config()`；原厂 `fputc`
   重定向删除，printf 改由 SDK 的 mpaland printf 实现。
2. **printf 实现**：SDK `sdk\include\define.h` 包含 mpaland `printf.h`
   （`#define printf printf_`），最终输出经 `bsp_debug.c` 的 `_putchar()`（RTT 通道 0 +
   USART1）。需先 `USART_Config()` 才能从串口看到输出；RTT 不依赖外设。
3. **串口引脚**：原厂 `uart.c` 在初始化末尾调用 `USART_SWAPPinCmd(USART1, ENABLE)` 交换
   TX/RX（原注释大意：适配 s003 测试板）。SDK `bsp_usart` **不做交换**，保持
   PA3=TX、PD6=RX；如用户板需要交换，请自行调用 `USART_SWAPPinCmd()` 或修改 bsp。
4. **`Gpio_Config()` 中 PC7 的多余 AF 配置**：原厂在 PC7 配置为普通输出后仍调用了
   `GPIO_PinAFConfig(GPIOC, GPIO_PinSource7, GPIO_AF_5)`；输出模式下 AFR 不生效，
   本移植省略该调用（无功能影响）。
5. **`hk32f030m_it.c`**：原厂 5 个处理函数均为空实现；本移植保留 5 个，但
   `SysTick_Handler` 改为调用 `hal_tick_inc()`，与 `bsp_delay.c` 配合提供 `delay_ms()`
   时基（否则弱定义的 SysTick 处理被覆盖，`delay_ms()` 会死等）。如果不需要 `bsp_delay`，
   也可把 `SysTick_Handler` 恢复为空。
6. **MCO 分频**：原厂主变体代码为 `RCC_MCOConfig(RCC_MCOSource_SYSCLK, RCC_MCOPrescaler_1)`，
   但文件头注释写“PC4 为 MCO sysclk 128 分频输出”；外部变体才用 `/128`。本移植保留
   原厂代码行为（1 分频），并在 `main.c` 注释说明。如需示波器观察低频 MCO，
   把参数改为 `RCC_MCOPrescaler_128` 即可。
7. **不 include 原厂头文件**：使用 SDK `define.h`、SDK `hk32f030m_conf.h`、SDK `hk32f030m_it.h`
   风格（本目录自带精简版 `hk32f030m_it.h`）；原厂 `define.h`（旧 typedef 风格）和
   `uart.h` 不再使用。
8. **未纳入的文件**：原厂 `user\inc`、`user\src` 是与 `inc`/`src` 相同的重复副本；EWARM、
   MDK-ARM 工程文件、bmp 截图、bat 脚本均未复制。
9. 文件编码：`variants\` 下原厂源码保持 **GBK 原样**（便于与上游逐字对照）；
   根目录移植代码为 UTF-8，中文注释按本仓库风格重写。
10. `assert_failed()` 保留在 `#ifdef USE_FULL_ASSERT` 条件编译内（SDK conf 默认关闭）。

## 变体清单（`variants\`）

| 原变体 | 说明 | 处理 |
| ------ | ---- | ---- |
| `1_External Inputclock test` | 外部输入时钟作为 SYSCLK；`main.c` 与 LSI 变体结构相同，唯一差异是 `RCC_MCOConfig(..., RCC_MCOPrescaler_128)`；同样 PC4/PC3 输出 MCO，PC7 翻转 | 完整归档 `inc\`（define.h、hk32f030m_it.h、main.h、uart.h）与 `src\`（main.c、uart.c、hk32f030m_it.c）原厂源码，GBK 原样；**排除** `hk32f030m_conf.h` 与工程文件；不参与编译 |

说明：原厂该变体 `main.c` 文件头注释写着“外部输入时钟测试……配置 LSI 作为系统时钟，
PC4 为 MCO sysclk 128 分频输出”等，与代码/变体名不符，是 0301M/其它工程复制残留；
归档仅作参考，未做功能核对。

## 构建

本子任务**未修改** `xmake.lua`，也**未运行**构建（由 lead 统一构建）。lead 在
`HK32F030M_SDK\xmake.lua` 中加入类似
`sdk_firmware("34_clock_test", "examples/34_clock_test")` 的 target 后即可
`xmake build 34_clock_test`。

- `sdk_firmware` 使用 `add_files(srcdir/*.c)` 非递归收集，`variants\` 子目录不会参与编译。
- 本目录 `.c` 只依赖 SDK `sdk\hklib` 与 `sdk\include`/`sdk\cmsis`，无额外依赖。

## 未实测说明与注意事项

- 本移植只完成**源码级移植**与 `arm-none-eabi-gcc -fsyntax-only` 语法自检（使用与 xmake
  完全一致的 `-D`/`-I`/告警参数），**未运行 xmake 构建、未链接、未在真实硬件上运行**；
  示波器 MCO 波形、PC7 翻转周期、串口输出均未实测。
- 时钟切换后串口波特率严重偏差，不要据此判断程序是否运行；判断依据应是 PC4 MCO 波形
  与 PC7 翻转。
- 若需测量 LSI 实际频率，推荐 PC4 MCO 输出（1 分频，直接用频率计/示波器测）。
  MCO 引脚为 PC4（第二路为 PC3），AF5。
- LSI 频率随温度/电压变化，原厂标称 114kHz 与 SDK 标称 128kHz 均以实测为准。
- 若编译器优化掉原厂空循环，`main.c` 已改为在循环内加 `__NOP()`。
