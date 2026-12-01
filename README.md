# HK32F030M_SDK

基于航顺 **HK32F030M 系列**（ARM Cortex-M0）的一套全新嵌入式 SDK，使用 **xmake** 构建系统 + **GNU Arm Embedded Toolchain（arm-none-eabi-gcc）** 编译。

本 SDK 从官方《片外设库》（固件库 V1.1.x）与《参考例程》中提炼而来。

> **合并说明**：当前 `HK32F030M_SDK/` 是两套历史 SDK 的**全集合并版**——
> 以 `HK32F030Mxx_SDK/`（代码与构建更新：SDK object 单次编译架构、jlink-bin 烧录、100/101 新例程）
> 为代码/构建基底，并入 `HK32F030M_SDK/`（文档与资料更全：15 篇寄存器文档、原厂资料、
> 31_sigma_delta_dac 例程、reference/tools 等）的全部内容。第三轮又把 `reference/` 中可复用的
> 上游 FreeRTOS/SVD 拆入正式结构，并把原厂应用笔记里 SDK 未覆盖的 9 类功能移植为 `examples/33~42`。
> 来源、取舍与逐文件校验见 `docs/整理说明.md`。

- 完整保留官方标准固件库（`hk32f030m_xxx.c/h`，ADC / GPIO / USART / TIM / I2C / SPI / RCC …）
- 重新编写 **GNU 语法启动文件** 与 **GNU ld 链接脚本**（替代 Keil 工程）
- 增加实用 **BSP 板级支持包**（LED / KEY / EXT I / USART 环形队列 / SysTick 延时+weak 中断 / 调试输出）：
  通用 BSP 集中放在 `sdk/bsp/`（6 组共 12 个文件），由 xmake 按例程 `#include` **自动按需引入**，
  例程目录只保留特化 BSP；需要自包含副本时用 `tools/export_example.py` 一键导出
- **44 个参考例程目录（01~06、08~30、31、32~42、99、100、101）+ app + template，共 46 个固件目标**：
  01~30 官方例程移植、31 Σ-Δ DAC、`32_freertos`（FreeRTOS 3 任务）、`33~42` 原厂应用笔记例程移植
  （复位/时钟/低功耗/Flash/EEPROM/UID/BEEP/IAP 双区升级/I2C 从机）、99 QEMU 验证、
  `100_mini_recorder`（CH455G 触摸键+LED 驱动）、`101_mini_recorder2`（迷你录音机）
- 集成开源组件替换 newlib 标准库接口：
  - **FreeRTOS V10.5.1**（`sdk/third_party/freertos`，含 GCC/ARM_CM0 port 与 heap_1~5 内存方案）
  - **mpaland printf**（`third_party/printf`）替代 newlib 的 printf/sprintf/snprintf
  - **SEGGER RTT**（`third_party/rtt`）调试输出通道（J-Link RTT Viewer 实时查看）
  - **FIFO 环形缓冲 + log.h 日志分级**（`third_party/fifo`、`third_party/log.h`）
- 链接脚本 `_Min_Heap_Size = 0`：**彻底禁用动态内存分配**，禁止 newlib printf/malloc/free/scanf/sprintf/snprintf
  （SRAM 仅 2~4KB，应用请使用静态/全局数组）
- 无需 Keil / IAR，纯命令行一键构建，产出 `.elf / .bin / .hex / .lst` 固件与反汇编对照

---

## 📖 寄存器级开发文档（docs/）

由官方《用户手册 V1.5 / 数据手册 V1.3 / 开发板原理图 / FAQ》整理，**无需再翻 PDF**，可直接搓寄存器开发：

- `docs/README.md` — 文档索引 + 关键速查 + **HK 与 STM32F0 差异速记**
- `docs/01-device-overview.md` — 型号资源、存储器映射、外设基地址、中断向量表、IVT 重映射
- `docs/02-clock-reset.md` — RCC 时钟树 / HSI/LSI/EXTCLK / CFGR4 分频器 / CSS / MCO
- `docs/03-gpio-iomux.md` — GPIO 寄存器 / IOMUX（SON8/TSSOP16）/ AF 复用配置
- `docs/04-nvic-exti.md` — NVIC / EXTI / 唤醒事件管理
- `docs/05-adc.md` — 校准 / 单/连续/扫描/间断 / AWD / VREFINT / 差分 / Stop 唤醒
- `docs/06-timers.md` — TIM1 / TIM2 / TIM6 全部寄存器与 PWM/捕获/编码器/死区/刹车模板
- `docs/07-usart.md` — 波特率公式 / LIN / IrDA / 智能卡 / 自动波特率 / Stop 唤醒
- `docs/08-spi-i2s.md` — SPI 4~16bit / FIFO / TI / NSS 脉冲 / CRC + I2S
- `docs/09-i2c.md` — TIMINGR 时序配置表 / 主从收发序列 / SMBus / PEC / 超时
- `docs/10-flash-eeprom.md` — Flash 编程/擦除序列 / 选项字节 / 读保护 / 内部 EEPROM
- `docs/11-power-lowpower.md` — Sleep/DeepSleep/Stop / AWU / Beeper / ADC 预唤醒
- `docs/12-watchdogs.md` — IWDG（含窗口）/ WWDG（含超时公式）
- `docs/13-misc-sys.md` — SYSCFG / CRC / UID / DBGMCU
- `docs/14-pinmap.md` — 4 种封装引脚 / AF0~AF7 复用表 / 开发板原理图速查
- `docs/15-electrical-parameters.md` — **数据手册硬件参数**：极限值 / 工作条件 / 功耗 / 时钟精度 / IO 特性 / ADC 特性 / Flash 寿命 / 封装 / 典型电路
- `docs/99-coverage-gap.md` — **手册 vs SDK 查漏补缺**（头文件缺失位定义补丁 + 未覆盖功能清单 + 建议新例程）
- `docs/ch455g.PDF` / `docs/ch455g.txt` — CH455G 触摸键+LED 驱动芯片数据手册与文本整理（100/101 例程使用）

随附资料（四轮整理后，均已去重）：

- `docs/整理说明.md` — **四轮整理记录**：历史三目录→本 SDK、`HK32F030Mxx_SDK`↔`HK32F030M_SDK` 全集合并、
  `reference/` 重构与 FreeRTOS/原厂例程迁入的来源、保留/剔除规则、第四轮 BSP 复用、逐文件覆盖校验与构建验证记录
- `docs/官方资料/` — 官方原始 PDF：数据手册（Rev1.2 / V1.3 / v1.7）、用户手册（V1.5 / V1.9 压缩包）、
  开发板原理图、STM8 对照表、C707444 规格书、入门 FAQ、勘误与型号区别说明，清单见 `docs/官方资料/README.md`
- `docs/致谢/` — 第三方组件来源与许可汇总（上游工程 Apache-2.0、FreeRTOS MIT、SEGGER RTT、mpaland printf、
  picolibc、原厂资料），含上游工程原版 LICENSE/README
- `sdk/third_party/freertos/` — 上游迁入的 FreeRTOS V10.5.1（内核 + GCC/ARM_CM0 port + heap_1~5）
- `misc/svd/` — 上游 4 份 SVD 调试文件（HK32F030M / HK32F0301M / HK32F0301MxxC / HK32F030xMxxA，
  与在用的 `misc/HK32F030M.svd` 并存，说明见 `misc/svd/README.md`）
- `reference/archives/` — `app_hk32-master_src.zip`（原厂应用笔记工程源码包，已剔除构建产物与 IDE 缓存）、
  `HKMicrochip.zip`（航顺全系 Keil FLASH 算法）；历史快照与合并核验脚本不在 SDK 内，
  已移至工作区上一级 `_archive/`（`legacy_8-7_it_templates/`、`legacy_A_snapshot/`、`merge-tools/`）
- `tools/HK Config_V1.3.3.0_setup.zip` — 航顺官方图形化配置工具（HK Config，Windows）
- `misc/HKMicroChip.HK32F030xMxx_DFP.1.0.17.pack` — Keil 器件支持包（J-Link/PyOCD 烧录识别器件用）、
  `misc/HK32F030M.svd`（调试寄存器视图）、`misc/jlink-script`、`misc/flash.jlink.template`
- `audio_dump/` — 100/101 录音例程的音频采集/分析工具（ADC 原始数据→WAV 转换、噪声分析脚本、示例 WAV）
- `picolibc-1.8.12/` — 精简后的 picolibc 源码（保留 libc/libm/libos/picocrt，移除 test）

---

## 目录结构

```
HK32F030M_SDK/
├── xmake.lua                 # 顶层构建脚本（工具链、器件、SDK object 目标、46 个固件目标）
├── startup/
│   ├── startup_hk32f030m.s   # GNU as 启动文件（向量表 + data/bss 初始化）
│   └── linker/               # 链接脚本
│       ├── hk32f030m_flash_16k_2k.ld
│       ├── hk32f030m_flash_16k_4k.ld
│       ├── hk32f030m_flash_32k_4k.ld
│       ├── hk32f030m_qemu.ld            # QEMU 验证专用
│       ├── hk32f030m_iap_boot.ld        # IAP 引导区：4KB @ 0x08000000
│       └── hk32f030m_iap_app.ld         # IAP 应用区：12KB @ 0x08001000
├── sdk/
│   ├── cmsis/                # CMSIS 内核头文件 + 器件头文件（hk32f030m.h）
│   ├── hklib/                # 官方标准固件库（src / inc）
│   ├── include/              # SDK 配置文件 hk32f030m_conf.h、公共头 define.h
│   ├── bsp/                  # 通用板级支持包（delay/usart/debug/led/key/exti，按例程 include 自动引入）
│   ├── port/
│   │   └── syscalls.c        # newlib 系统调用重定向（_write 弱引用 bsp_uart_putc）
│   └── third_party/          # 第三方组件（替代 newlib 标准库接口）
│       ├── printf/           # mpaland printf（printf.h 提供 printf/sprintf/snprintf）
│       ├── rtt/              # SEGGER RTT（SEGGER_RTT.c + SEGGER_RTT_printf.c）
│       ├── fifo/             # 通用 FIFO 环形缓冲（fifo.c/h）
│       ├── freertos/         # FreeRTOS V10.5.1（内核 + GCC/ARM_CM0 port + heap_1~5）
│       └── log.h             # 日志分级宏（基于 printf）
├── app/                      # 应用模板（main.c/main.h）
├── template/                 # 标准工程模板（含 hk32f030m_it.c/h）
├── examples/                 # 44 个例程目录（只含专有 BSP，通用 BSP 由 sdk/bsp 自动引入）
│   ├── 01_led_blink/ … 30_internal_eeprom/   # 官方 01~30 例程 GNU/xmake 重构版
│   ├── 31_sigma_delta_dac/   # Σ-Δ DAC（2 阶调制 + 过采样，OSR 4/8/16/32/64）+ SPI Flash
│   ├── 32_freertos/          # FreeRTOS 3 任务 LED 流水（V10.5.1 + CM0 port）
│   ├── 33_reset_test/ … 39_beep/             # 原厂应用笔记：复位/时钟/低功耗/Flash/EEPROM/UID/BEEP
│   ├── 40_iap_boot/ 41_iap_app/              # IAP 双区升级（boot 4KB + app 12KB）
│   ├── 42_i2c_slave/         # I2C1 从机（状态机 + 中断）
│   ├── 99_qemu/              # QEMU 模拟器验证（无硬件运行）
│   ├── 100_mini_recorder/    # CH455G 触摸键 + LED 驱动（录音机硬件交互版）
│   └── 101_mini_recorder2/   # 迷你录音机（4 键 UI + ADC 录音 + Σ-Δ DAC 回放 + SPI Flash）
├── docs/                     # 寄存器级中文文档 01~15 + 99 + README + 整理说明
│   ├── 官方资料/             # 原厂 PDF（数据手册/用户手册/原理图/对照表/FAQ…）
│   ├── 致谢/                 # 第三方组件来源与许可（FreeRTOS MIT、上游 Apache-2.0 等）
│   └── ch455g.PDF / .txt     # CH455G 数据手册与整理
├── misc/                     # 器件支持包 DFP / SVD / JLinkScript / 烧录脚本模板
│   └── svd/                  # 上游 4 份 SVD（HK32F030M/0301M/0301MxxC/030xMxxA）
├── reference/                # 精简归档（只留无法并入正式结构的内容）
│   ├── README.md             # 归档说明 + 第三轮拆解去向表
│   └── archives/             # app_hk32-master_src.zip、HKMicrochip.zip
├── tools/                    # HK Config 安装包 + gen_example_bsp.py（BSP 依赖表生成）/ export_example.py（例程导出）
├── audio_dump/               # 音频采集/分析脚本与示例录音（100/101 配套）
├── picolibc-1.8.12/          # 精简 picolibc 源码（备查）
├── .vscode/                  # VSCode 任务（构建/烧录/调试）与 IntelliSense 配置
└── .github/skills/           # xmake/liteparse 等 agent skills 文档
```

> 说明：通用 BSP（`bsp_delay` / `bsp_usart` / `bsp_debug` / `bsp_led` / `bsp_key` / `bsp_exti`）
> 只保留一份在 `sdk/bsp/`，xmake 依据 `sdk_bsp_usage` 表（由 `tools/gen_example_bsp.py` 扫描
> 例程源码的 `#include "bsp_xxx.h"` / `printf` / `SysTick_Handler` 依赖生成）自动引入；
> 新增或修改例程后运行 `python tools/gen_example_bsp.py --write` 同步该表。需要「例程 + 所需 BSP」
> 的自包含副本时用 `python tools/export_example.py <例程名>` 导出。历史快照与合并核验脚本位于
> 工作区 `_archive/`（不在 SDK 目录内）。

## 环境要求

| 工具 | 版本 | 说明 |
| ---- | ---- | ---- |
| [xmake](https://xmake.io) | ≥ 3.0（实测 3.1.1） | 构建系统，已内置 `cross` 平台与 GCC 规则 |
| GNU Arm Embedded Toolchain | 任意版本（实测 15.2.Rel1 / GCC 15.2.1） | 提供 `arm-none-eabi-gcc` 等工具 |
| [SEGGER J-Link](https://www.segger.com/downloads/jlink/) | 任意版本（可选） | 烧录 + RTT Viewer；默认路径 `C:\Program Files\SEGGER\JLink\JLink.exe` |
| QEMU（可选） | ≥ 7.0 | `qemu-system-arm`，用于无硬件验证（microbit 机器） |
| Python 3（可选） | 任意 | 运行 `audio_dump/` 下的音频分析/转换脚本 |
| PyOCD（可选） | 任意 | 替代 J-Link 烧录/调试（`--flasher=pyocd`，需 `pip install pyocd`） |

## 快速开始

```bash
# 1. 配置（使用 xmake 内置 cross 工具链，--cross 指定编译器前缀）
xmake f -p cross -a arm -m debug --cross=arm-none-eabi-

# 2. 构建（app + template + 全部例程，共 46 个固件目标；自动产出 .elf/.bin/.hex/.lst）
xmake
# 实测：全量清理重建（xmake -r -y）约 8 秒，0 error / 0 warning

# 3. 只构建某个目标
xmake build 01_led_blink
xmake build 02_usart_printf
xmake build 03_key_led
xmake build app
xmake build template
xmake build 32_freertos
xmake build 101_mini_recorder2

# 4. 一键烧录（构建后自动烧录到开发板）
xmake run 01_led_blink
xmake run app
```

> 全量编译只需数秒的原因见下文「编译优化」：SDK 通用层由 `sdk` object 目标只编译一次，
> 46 个固件目标共享同一份 `-flto` 中间表示。

产物输出到 `build/bin/<目标名>/`，包含 `.elf / .bin / .hex / .map`，以及 `.lst` 反汇编文件。

`.lst` 是 C 源码与汇编指令的对照（由 `objdump -d -S` 生成）：

```bash
# 查看某个目标的 C↔汇编对照（源码行 + 行号 + 对应指令）
code build/bin/01_led_blink/01_led_blink.lst
```

链接阶段会打印 **FLASH / RAM 占用率**——这是链接器 `-Wl,--print-memory-usage` 的原生输出。
链接参数中已包含该选项，并通过 `set_policy("build.linker.output", true)` 让 xmake 透传
链接器输出（默认会被 xmake 吞掉），每个目标链接时显示一次：

```
Memory region         Used Size  Region Size  %age Used
           FLASH:        1568 B        16 KB      9.57%
             RAM:         400 B         2 KB     19.53%
          EEPROM:           0 B        448 B      0.00%
```

> `arm-none-eabi-gcc` 已加入系统 PATH 时，上述配置即可直接生效；
> 未加入 PATH 时，可配合 `--sdk="C:\path\to\gcc_arm"` 指定工具链根目录。

## 选择目标器件

通过 `--device` 选项选择器件，SDK 自动匹配对应链接脚本（FLASH/SRAM 容量）：

```bash
xmake f -p cross --device=HK32F030MF4P6   # 默认：16KB FLASH / 2KB RAM（HK32F030M 系列）
xmake f -p cross --device=HK32F0301MF4P6  # 16KB FLASH / 4KB RAM（HK32F0301M 系列，48MHz）
xmake f -p cross --device=HK32F030MF6U7A  # 32KB FLASH / 4KB RAM（HK32F030xMxxA 系列）
xmake f -p cross --device=HK32F030MF4U7A  # 16KB FLASH / 4KB RAM（HK32F030xMxxA 系列）
```

器件与链接脚本对应关系：

| 器件系列 | FLASH | RAM | 链接脚本 |
| -------- | ----- | --- | -------- |
| HK32F030M（F4P6/F4U6/D4P6/J4M6） | 16KB | 2KB | `hk32f030m_flash_16k_2k.ld` |
| HK32F0301M（F4P6/F4U6/D4P6/J4M6） | 16KB | 4KB | `hk32f030m_flash_16k_4k.ld` |
| HK32F030xMxxA（G6/E6/F6 等） | 32KB | 4KB | `hk32f030m_flash_32k_4k.ld` |
| HK32F030xMxxA（G4/E4/F4 等） | 16KB | 4KB | `hk32f030m_flash_16k_4k.ld` |

## 例程说明

| 例程 | 功能 | 移植自官方例程 |
| ---- | ---- | -------------- |
| `app` | 空应用模板（main.c/h，最小可运行工程；自动引入 `sdk/bsp/bsp_delay`） | 01 工程模板 |
| `template` | 标准工程模板（含 hk32f030m_it.c/h，自动引入 `sdk/bsp/bsp_delay`） | 01 工程模板 |
| `01_led_blink` | LED1/2/3 流水灯 | 02 GPIO输出-点亮LED |
| `02_usart_printf` | USART1 收发回显，printf 重定向 | 07 USART1接收发送 |
| `03_key_led` | 按键扫描控制 LED 翻转 | 03 GPIO输入-按键检测 |
| `04_mco_output` | PD1 输出时钟信号 | 04 RCC-MCO输出 |
| `05_exti_key` | EXTI 按键中断反转 LED | 05 EXTI-外部中断 |
| `06_systick` | SysTick 10us 中断节拍 | 06 SysTick-系统定时器 |
| `08_usart_queue` | USART 环形队列接收回显 | 08 USART1环形队列 |
| `09_usart_led` | 串口指令 1~9 控制 LED | 09 USART1指令控制LED |
| `10_i2c_eeprom` | 硬件 I2C1 读写 AT24C02 | 10 硬件I2C读写EEPROM |
| `11_i2c_eeprom_gpio` | GPIO 模拟 I2C 读写 AT24C02 | 11 GPIO模拟I2C读写EEPROM |
| `12_spi_flash` | SPI1 读写 HK25Q40 FLASH | 12 SPI-读写串行FLASH |
| `13_adc_single` | ADC 单通道 EOC 中断读取 | 13 ADC-单通道 |
| `14_adc_multi` | ADC 3 通道间断模式 | 14 ADC-多通道 |
| `15_tim6_timer` | TIM6 基本定时器 1ms 中断 | 15 TIM-基本定时器 |
| `16_tim1_timer` | TIM1 高级定时器 1ms 中断 | 16 TIM-高级定时器 |
| `17_tim1_pwm` | TIM1 PWM1 互补输出 + 死区 | 17 TIM-PWM互补输出 |
| `18_tim1_capture` | TIM1 输入捕获测频/占空比 | 18 TIM-PWM输入捕获 |
| `19_iwdg` | 独立看门狗按键喂狗 | 19 IWDG-独立看门狗 |
| `20_wwdg` | 窗口看门狗窗口喂狗 | 20 WWDG-窗口看门狗 |
| `21_pwr_sleep` | 睡眠模式 EXTI 唤醒 | 21 PWR-睡眠模式 |
| `22_pwr_stop` | 停止模式 EXTI 唤醒 | 22 PWR-停止模式 |
| `23_pwr_stop_awu` | 停止模式 AWU 定时唤醒 | 23 PWR-停止模式AWU |
| `24_ram_led` | 流水灯（RAM 调试方式） | 24 RAM调试-流水灯 |
| `25_internal_flash` | 内部 FLASH 字节/半字读写 | 25 读写内部FLASH |
| `26_flash_protect` | 设置/解除 FLASH 读写保护 | 26 设置FLASH读写保护 |
| `27_max7219_led` | SPI 驱动 MAX7219 8x8 点阵滚动显示 | 移植自 hk32f030m-template |
| `28_i2s_audio` | I2S 主发送播放 8kHz 语音（MAX98357A） | 移植自 hk32f030m-template |
| `29_adc_polling` | ADC 单次转换 + 软件轮询多通道 | 移植自 hk32f030m-template |
| `30_internal_eeprom` | 内部 EEPROM 擦/写/读校验 + 64 位 UID 打印 | 依据用户手册 V1.5 第 3.4/22 章 |
| `31_sigma_delta_dac` | Σ-Δ DAC：PD6 ADC 8kHz 采样 → 2 阶 Σ-Δ 调制 → PD2/PB4 互补 PWM（`SD_OSR` 宏切换 4/8/16/32/64 倍过采样）＋ SPI Flash 驱动自测 | 自研 |
| `32_freertos` | FreeRTOS V10.5.1 三任务 LED 流水（500/300/800ms，heap 1200B、CM0 port + heap_4） | 上游 hk32f030m-template |
| `33_reset_test` | 复位源判断与打印（主变体=软件复位；复位标志检测 + `RCC_ClearFlag`） | 原厂 1 Reset Test |
| `34_clock_test` | LSI 114kHz 内部时钟切换与时钟源验证（运行时切 SYSCLK，注意 SDK `LSI_VALUE=128000` 与原厂 114000 的差异） | 原厂 2 Clock Test |
| `35_pmu_power_test` | 低功耗模式 + WFI + SysTick 唤醒（Sleep/DeepSleep/Stop 主变体，其余 9 变体在 `variants/`） | 原厂 3 PMU |
| `36_flash_program_test` | 内部 FLASH 字节/半字编程 + 页擦除验证（含 FLASH 解锁/上锁） | 原厂 4 Flash |
| `37_eeprom_program_test` | 内部 EEPROM（0x0C000000，448B）擦/写/读 + 初始化标志校验 | 原厂 5 E2 |
| `38_uid_64bit` | 读取 64 位器件唯一 ID（`Sys_GetDevice64BitUID`）并串口打印 | 原厂 7 64BIT_UID |
| `39_beep` | LSI BEEP 蜂鸣器驱动（PD1/AF6，BEEP_TRGO 预分频） | 原厂 13 BEEP |
| `40_iap_boot` | IAP 引导区（4KB@0x08000000）：串口升级协议 + APP 跳转 + 升级标志管理 | 原厂 18/19 IAP |
| `41_iap_app` | IAP 应用区（12KB@0x08001000）：可请求升级/回跳 BOOT；`FLASH->INT_VEC_OFFSET` 重映射 | 原厂 18/19 IAP |
| `42_i2c_slave` | I2C1 从机（地址 0x58、PC5/PC6）：中断状态机收/发 | 原厂 20 I2Cslave |
| `99_qemu` | QEMU 模拟器验证（无硬件运行） | 自研 |
| `100_mini_recorder` | CH455G 触摸键（2×14 灯，7 键）+ LED 驱动；录音机硬件交互演示（录音/回放/Flash 存储模块齐备，主流程待接） | 自研 |
| `101_mini_recorder2` | 迷你录音机完整应用：4 键 UI（上一段/录制/播放暂停/下一段）+ ADC 录音 + Σ-Δ DAC 回放 + SPI Flash 分段存储 + Stop 低功耗唤醒 | 自研 |

## 通用 BSP 复用（`sdk/bsp/`）

BSP 文件原先在每个 example 目录各存一份，`examples/` 根目录下同名副本多达 287 个（757KB）：
`bsp_delay` ×42、`bsp_usart` ×29、`bsp_debug` ×28、`bsp_led` ×23、`bsp_key` ×4、`bsp_exti` ×3。
第四轮整理把这 6 组**通用 BSP 收敛到 `sdk/bsp/` 一处**，机制如下：

- **自动引入**：`xmake.lua` 中的 `sdk_bsp_usage` 表记录「每个 target 需要哪些通用 BSP」，
  `sdk_firmware()` 按表把 `sdk/bsp/<模块>.c` 加入编译。规则由 `tools/gen_example_bsp.py` 扫描生成：
  例程源码出现 `#include "bsp_xxx.h"` → 引入该模块（`bsp_debug` 自动带上 `bsp_usart` 闭包）；
  使用 `printf`/`printf.h` → 引入 `bsp_debug`（提供 `_putchar`）；未自带强 `SysTick_Handler`
  定义的目标 → 引入 `bsp_delay`（提供 weak 节拍，启动文件向量表必须有该符号）。
- **改例程后同步**：`python tools/gen_example_bsp.py --write` 重写表（`--check` 可做 CI 校验）。
- **例程仍可单独拷走**：`python tools/export_example.py <例程名> [--out 目录]` 复制例程目录及其
  用到的 `sdk/bsp` 模块，并生成 `MANIFEST.txt`（默认输出到 `build/export/<例程名>/`）。
- **不受影响**：特化 BSP（ADC/I2C/TIM/PWM/看门狗/录音机/IAP 等）与 `variants/` 下的原厂源码存档
  仍随各自例程保留；`32_freertos` 不使用 `bsp_delay`（FreeRTOS `port.c` 自带强 `SysTick_Handler`）。

## 编译优化

- 默认 **-Os 优化** + **全量 LTO（链接时优化）** + `-ffunction-sections/-fdata-sections`，链接时 `--gc-sections` 裁剪未用代码。
- **构建架构**：SDK 通用层源码（启动文件 + 固件库 + CMSIS + newlib 系统调用适配 + 第三方库）
  由 `sdk` object 目标**编译一次**，以 **object（.o 文件）** 方式输出（不打包 `.a` 静态库）——
  `.o` 中直接保留 `-flto` 的 GIMPLE 中间表示，各固件目标通过 `add_deps("sdk")` 依赖，
  链接时自动加入这些对象文件，全量跨文件 LTO 优化不受影响，
  同时避免了每个目标重复编译一遍 SDK 源码（全量构建从分钟级降至数十秒）。
- **BSP 归属**：6 组通用 BSP 只保留一份在 `sdk/bsp/`，由 `sdk_bsp_usage` 表自动按需引入
  （见「通用 BSP 复用」一节）；例程目录只保留特化 BSP，自包含副本可用 `tools/export_example.py` 导出。
- **编译参数全局化**：CPU 架构（`-mcpu=cortex-m0 -mthumb`）、优化（`-Os` + 全量 `-flto`）、
  告警、语言标准（C23/C++23）、头文件路径与基础宏（器件宏 + printf 浮点裁剪）统一在
  `xmake.lua` **全局作用域**设置，所有 target 自动继承；各 target 仅保留专属内容
  （源文件、额外宏如 `HK32F030M_QEMU` / `UART_PORT_TX_PD1`、链接脚本），新增例程无需重复配置编译参数。
- 说明：当前工具链（GNU Arm Embedded Toolchain）缺少 `liblto_plugin`，LTO 对象无法归档进静态库，
  因此采用 object 目标直连链接（而非静态库）方案——链接器直接读取 `.o` 中的 LTO 中间表示完成全程序优化。
- 特殊目标：`sdk_qemu`（带 `HK32F030M_QEMU` 宏，供 `99_qemu` 使用）。
- `sdk/port/syscalls.c` 中 newlib 系统调用符号使用 `__attribute__((used))` 保留，
  防止全量 LTO + `--gc-sections` 误裁剪（libc.a 内部引用无法阻止 LTO 裁剪）；
  `_write` 通过弱引用 `bsp_uart_putc` 转发到 `sdk/bsp/bsp_usart.c`（按表自动引入；未使用串口的工程由弱符号兜底）。
- 实测效果：相比"库普通编译 + 固件 LTO"的混合方案，全量 LTO 进一步缩小固件体积约 **7%~12%**
  （如 `25_internal_flash` 6032→5300B，`02_usart_printf` 5172→4604B）。
- **合并后验证（2026-12-01，第四轮 BSP 复用后）**：xmake 3.1.1 + GCC 15.2.1，配置命令
  `xmake f -p cross -a arm -m debug --device=HK32F030MF4P6 --cross=arm-none-eabi- --sdk=C:\Users\lab\scoop\apps\gcc-arm-none-eabi\current`
  下 `xmake -r -y` **46 个目标全部构建成功，0 error / 0 warning，耗时约 8 秒（本机实测 8.39s，复测 7.56s）**；
  `build/bin/<目标>/` 均产出 `.elf/.hex/.bin/.lst`（46 × 4 = 184 个产物）。
  典型体积：`app` 648B FLASH / 264B RAM；`template` 648B；`31_sigma_delta_dac` 6188B(37.8%)；
  `32_freertos` 3080B / 1696B RAM(82.8%)；`33_reset_test` 4568B；`34_clock_test` 5012B；
  `35_pmu_power_test` 4760B；`36_flash_program_test` 4860B；`37_eeprom_program_test` 4936B；
  `38_uid_64bit` 4396B；`39_beep` 4384B；`40_iap_boot` 3768B/4KB(92.0%)；
  `41_iap_app` 6456B/12KB(52.5%)；`42_i2c_slave` 5044B；
  `100_mini_recorder` 9352B(57.1%) / 2104B RAM；`101_mini_recorder2` 14928B(91.1%) / 2064B RAM（16K/4K 链接脚本）。
  与第四轮前相比：通用 BSP 不再重复编译进各目标，多个例程体积略降或持平（如 `app` 792→648B、
  `template` 996→648B、`05_exti_key` 1192B、`06_systick` 984B）。
- **与旧版差异（合并取舍）**：`HK32F030Mxx_SDK` 的 SDK object 架构、C 版 weak `SysTick_Handler`
  （由 `sdk/bsp/bsp_delay.c` 提供）、`syscalls.c` 弱引用 `bsp_uart_putc`、`misc/` 小写路径、
  jlink-bin 烧录等新方案全部保留；旧版 A 集中式 `sdk/bsp/`（13 文件）在第二轮曾归档到
  `_archive/legacy_A_snapshot/sdk/bsp/`，第四轮重新以「通用 BSP 单份」形式建回 `sdk/bsp/`
  （12 个 `bsp_*.c/h`；`syscalls.c` 仍在 `sdk/port/`），并改为 xmake 按依赖表自动引入。
- **第三轮扩展（reference 重构）**：`sdk_firmware()` 增加 `opts`（`files`/`incdirs`/`cflags`/`ldflags`）
  与例程目录自动 `add_includedirs`，用于 `32_freertos` 引入 FreeRTOS 内核/port，以及
  `40_iap_boot`/`41_iap_app` 双链接脚本 + `-Wno-deprecated`（屏蔽 CMSIS `__set_MSP` 的 sp-clobber 链接告警）。
- **第四轮扩展（BSP 复用）**：新增 `sdk_bsp_modules` / `sdk_bsp_deps` / `sdk_bsp_usage` 表与
  `sdk_get_bsp()`，`sdk_firmware()` 按表自动加入 `sdk/bsp/*.c`（`opts.bsp` 可显式覆盖）；
  新增 `tools/gen_example_bsp.py`（生成/校验依赖表）与 `tools/export_example.py`（导出自包含例程）。

## 高级配置

### 1. printf 浮点支持（`--enable_printf_float=y`）

printf 使用 **mpaland printf**（`third_party/printf`），默认 `auto`：32KB FLASH 器件自动开启 `%f`，
16KB 器件自动关闭以节省约 4~5KB 代码（`%f` 将原样输出）；也可手动指定：

```bash
xmake f --enable_printf_float=y   # 开（%f 可用）
xmake f --enable_printf_float=n   # 关（省空间）
xmake f --enable_printf_float=auto # 按 FLASH 容量自动选择（默认）
```

> ⚠️ 使用 `%f` 的例程（如 `13_adc_single` / `14_adc_multi`）在 16KB FLASH 器件上需先 `--enable_printf_float=y`。

### 2. 调试输出：SEGGER RTT + USART1

`printf()` 底层 `_putchar` 由 `sdk/bsp/bsp_debug.c` 提供（按依赖表自动引入），同时输出到：

- **SEGGER RTT 通道 0**：连接 J-Link 后可用 **J-Link RTT Viewer / RTT Client** 实时查看（无需占用串口）
- **USART1**（PA3-TX / PD6-RX，115200-8-N-1）：串口助手查看，未调用 `USART_Config()` 时自动丢弃

RTT 缓冲区默认 256B（`third_party/rtt/Config/SEGGER_RTT_Conf.h` 可调）。
另外可直接调用 `SEGGER_RTT_printf(0, "...", ...)`（RTT 自带格式化，不经过 UART）。

需要分级日志时可用 `sdk/third_party/log.h`（`LOG_ERROR/WARN/INFO/DEBUG` 宏，基于 printf/`bsp_uart_putc`），
101 例程即用它做串口命令与状态输出。

### 3. 动态内存分配：已禁用（无 malloc/free）

- 链接脚本 `_Min_Heap_Size = 0`：newlib 堆已禁用，`_sbrk` 恒返回 ENOMEM
- **整个 SDK 不提供任何动态内存分配接口**（malloc/free/calloc/realloc 均不可用或返回失败）
- 原因：HK32F030M 系列 SRAM 仅 2~4KB，主流分配器（如 TLSF 最小依赖约 4KB）
  控制结构开销过大；静态/全局数组是最可靠的资源管理方式
- 应用请使用静态数组（如 `static uint8_t buf[64];`）

### 4. 系统时钟源选择

在 `sdk/include/hk32f030m_conf.h` 取消注释对应宏即可切换主频（默认 HSI 32MHz）：

```c
#define SYSCLK_SOURCE  SYSCLK_SRC_HSI8M   /* 8MHz */
/* #define SYSCLK_SOURCE  SYSCLK_SRC_HSI16M  */
/* #define SYSCLK_SOURCE  SYSCLK_SRC_HSI32M  */
/* #define SYSCLK_SOURCE  SYSCLK_SRC_LSI     */
```

### 5. 硬件 EEPROM 段

链接脚本已定义 `.eeprom` 段（0x0C000000，448 字节硬件掉电不丢区），用 `__attribute__((section(".eeprom")))` 存放数据：

```c
__attribute__((section(".eeprom"))) uint8_t my_config[16];
```

### 6. 串口引脚切换

`sdk/bsp/bsp_usart.h` 内置多套引脚方案，编译时用宏选择：

| 宏 | TX / RX 引脚 | 说明 |
| --- | --- | --- |
| （默认） | PA3(AF4) / PD6(AF4) | 官方开发板接法，115200-8-N-1 |
| `UART_PORT_TX_PD1` | PD1(AF1) / PD6(AF4) | 模板/100/101 例程默认（由 xmake 的 `extra_defines` 注入） |
| `UART_PORT_TX_A3_RX_B4` | PA3(AF4) / PB4(AF4) | 需要把 RX 换到 PB4 时使用 |

- 波特率可用 `DEBUG_USART_BAUDRATE` 宏覆盖（默认 115200）；`101_mini_recorder2` 用 1000000（1Mbps）做串口命令控制。
- 全局临时改宏：`xmake f --cflags="-DUART_PORT_TX_A3_RX_B4"`；只给单个目标加宏：在 `xmake.lua` 的
  `sdk_firmware(...)` 第 4 个参数里加（模板即 `sdk_firmware("template", "template", nil, {"UART_PORT_TX_PD1"})`）。

### 7. 内存占用打印

每次链接自动输出 `--print-memory-usage` 报告（FLASH/RAM/EEPROM 使用率）。

### 8. 中断服务函数：无需 hk32f030m_it.c 模板

`startup_hk32f030m.s` 已为**全部**中断提供 `.weak` 弱定义（统一跳转 `Default_Handler`
死循环兜底），因此**工程默认不需要 `hk32f030m_it.c`**，未使用的中断无需任何代码。

需要实际处理中断时（如 EXTI 按键、USART 接收、TIM 定时中断）：

1. 从 `template/hk32f030m_it.c / hk32f030m_it.h` 复制到你的工程目录（或直接参考各例程自带的 `hk32f030m_it.c/h`）
2. 只保留/实现你要用的那几个 Handler（其余删除，startup 会兜底）
3. 参考已实现中断的例程：`05_exti_key`（EXTI）、`06_systick`（SysTick）、
   `08_usart_queue`（USART 回调）、`13_adc_single`（ADC EOC）等

注意：SysTick 由 `sdk/bsp/bsp_delay.c` 提供 **weak** `SysTick_Handler`（1ms 节拍计数，
`hal_get_tick()/hal_delay()` 用），xmake 对未自带强 `SysTick_Handler` 的目标自动引入；
若需要自己的 SysTick 中断（如 06_systick），在工程内实现强 `SysTick_Handler` 即可覆盖，无需改启动文件。

注意：使用 `sdk/bsp/bsp_usart.c` 的中断接收时，不要重复定义 `USART1_IRQHandler`，
只需实现弱回调 `USART1_RxCpltCallback`（见例程 08）。

### 9. VSCode 一键任务

`.vscode/tasks.json` 提供 build / clean / configure 等任务，可在 VS Code 中按 `Ctrl+Shift+B` 一键构建。

### 10. 一键烧录（J-Link / PyOCD）

> ⚠️ `xmake f` 修改选项时必须带全 `-p cross -a arm ...` 参数，
> 否则平台会被重置为 host（windows），后续编译会报 `unrecognized command-line option '-mthumb'`。

```bash
# 默认使用 J-Link 烧 hex（自动查找 C:\Program Files\SEGGER\JLink\JLink.exe）
xmake run 01_led_blink

# 烧裸 .bin（同样用 J-Link，仅传输格式不同；--sdk 指向本机工具链根目录）
xmake f -p cross -a arm -m debug --device=HK32F030MF4P6 --cross=arm-none-eabi- \
  --sdk=C:/Users/<user>/scoop/apps/gcc-arm-none-eabi/current --flasher=jlink-bin
xmake run 101_mini_recorder2

# 改用 PyOCD（需 pyocd，配合 misc/ 下的 HK32 DFP pack 自动识别器件）
xmake f -p cross --flasher=pyocd
xmake run app

# 关闭烧录（只构建不烧录）
xmake f -p cross --flasher=none

# 指定工具路径（可选）
xmake f --jlinkexe="C:\Program Files\SEGGER\JLink\JLink.exe"
xmake f --pyocdexe="C:\path\to\pyocd.exe"
```

> `--sdk` 也可省略（工具链已在 PATH 时）。`.vscode/tasks.json` 已把工具链路径做成
> `$env:HK32_GCC_SDK` 环境变量可覆盖，默认 `C:/Users/<user>/scoop/apps/gcc-arm-none-eabi/current`，
> 换机器只需改一处或设置环境变量。

- **J-Link**：SWD 接口 4000kHz，自动生成烧录脚本（`build/flash_<name>.jlink`，含绝对路径）
  并调用 JLink.exe（附 `misc/jlink-script` 抑制固件更新弹窗）
- **PyOCD**：使用 `misc/HKMicroChip.HK32F030xMxx_DFP.1.0.17.pack` 识别 HK32F030M 器件，
  自动执行擦除 + 烧录 .hex

#### 两种 J-Link 烧录方式的区别

| `--flasher` | 烧录对象 | J-Link 命令 | 地址来源 |
| --- | --- | --- | --- |
| `jlink`（默认） | `<name>.hex` | `loadfile` | 文件自带 |
| `jlink-bin` | `<name>.bin` | `loadbin "...", 0x08000000` | 从链接脚本解析 |

两者烧入 FLASH 的内容完全相同；`jlink-bin` 用于验证裸 bin 产物本身可独立烧录。
它会把 `ORIGIN` / `LENGTH` 从链接脚本（如 `hk32f030m_flash_16k_4k.ld`）解析出来，
烧录前校验 bin 不为空且不超过 FLASH 容量。

#### 不经过 xmake 的手动烧录

xmake 生成的 `build/flash_<name>.jlink` 可直接用 JLink.exe 调用（脚本内为绝对路径，
不受当前目录影响）：

```powershell
# 先构建，确保 bin/hex 是最新的
xmake build 101_mini_recorder2

& 'C:\Program Files\SEGGER\JLink\JLink.exe' -device HK32F030MF4P6 -if SWD -speed 4000 `
  -JLinkScriptFile 'misc\jlink-script' `
  -CommanderScript 'build\flash_101_mini_recorder2.jlink'
```

也可以不带 `-CommanderScript`，直接进入交互模式逐条敲命令：

```
erase
loadbin "D:\repo\HK32F030M_SDK\build\bin\101_mini_recorder2\101_mini_recorder2.bin", 0x08000000
r
g
exit
```

> `VTref=0.000V` / `Target voltage too low` 表示 J-Link 未检测到目标电压：
> 板子未上电，或 20 芯排线的 1 脚（VTref）未接目标板 VCC，或未共地。
> 只接 SWDIO + SWCLK + GND 是不够的。
> 复位时出现的 `WARNING: T-bit of XPSR is 0 but should be 1` 是常规提示，可忽略。

### 11. FreeRTOS 集成（`examples/32_freertos`）

FreeRTOS V10.5.1 内核位于 `sdk/third_party/freertos/`（含 GCC/ARM_CM0 port 与 heap_1~5
内存方案），xmake 中通过 `sdk_firmware(..., { files = [...], incdirs = [...] })` 按目标引入。
`32_freertos` 的 `FreeRTOSConfig.h` 关键项：

- `configCPU_CLOCK_HZ = 32000000`、`configTICK_RATE_HZ = 1000`（1ms 节拍）
- `configMAX_PRIORITIES = 2`、`configMINIMAL_STACK_SIZE = 48`（字）、`configTOTAL_HEAP_SIZE = 1200`
- 三个异常向量宏：`#define vPortSVCHandler SVC_Handler`、
  `#define xPortPendSVHandler PendSV_Handler`、`#define xPortSysTickHandler SysTick_Handler`
  （启动文件的 `.weak` 定义会被 port.c 的强符号覆盖）
- 内存方案默认 `heap_4.c`，新增内存方案只需在 xmake 的该目标 `files` 中替换为对应 heap 源文件。
- **注意**：`sdk_bsp_usage` 表中 32_freertos 不含 `bsp_delay`（其 weak `SysTick_Handler` 会与 port.c
  的强符号重复 tick 逻辑）；该表由 `tools/gen_example_bsp.py` 自动判定，一般无需手工修改。

### 12. IAP 双区升级（`40_iap_boot` / `41_iap_app`）

采用「引导区 4KB @0x08000000 + 应用区 12KB @0x08001000」双区结构，链接脚本分别为
`startup/linker/hk32f030m_iap_boot.ld` 与 `hk32f030m_iap_app.ld`。

- Cortex-M0 无 VTOR，向量表重定位靠 `FLASH->INT_VEC_OFFSET = 0x1000` 寄存器（SDK `SystemInit`
  固定写 0，故 APP 必须在 `main()` 第一行设置该偏移后再 `__enable_irq()`）。
- BOOT→APP：校验 APP 初始 MSP 落在 RAM 范围、入口地址 bit0=1 且在 APP 区 → 关中断/关 SysTick/
  清 NVIC → `RCC_DeInit` → 设 `INT_VEC_OFFSET` → `__set_MSP` → 跳转。
- APP→BOOT：先把 `INT_VEC_OFFSET` 清 0，再读 0x08000000 处的 SP/入口并同样校验后跳转。
- 升级协议（BOOT 与 APP 共用）：USART1 115200-8N1（PA3/PD6），帧 `START(0x01+len+crc16)` /
  `DATA(0x02+off+n+data)` / `END(0x03+crc16)` / `ABORT(0x04)`，应答 ACK=0x06 / NAK=0x15，
  CRC16-CCITT-FALSE；主 FLASH 半字编程（奇数长度尾部补 0xFF）。
- 升级标志存内部 EEPROM `0x0C000000`（4 字节 `A5 5A 3C C3`），**不要与 `examples/30` 的 EEPROM
  测试区同时跑**（会互相覆盖）。
- 注意：4KB BOOT 剩余空间仅 328B；升级过程掉电会留下无效 APP，BOOT 校验失败会停留在升级模式
  （串口仍可用，可重新升级）。

## QEMU 模拟验证（无硬件）

无需开发板即可验证编译产物能否正常运行（`99_qemu` 例程）：

```bash
# 1. 构建（使用 QEMU 专用链接脚本 hk32f030m_qemu.ld + HK32F030M_QEMU 宏）
xmake -b 99_qemu

# 2. 在 QEMU microbit 机器（Cortex-M0）上运行，UART 输出保存到文件
qemu-system-arm -machine microbit -nographic -serial file:uart_out.txt ^
  -kernel build/bin/99_qemu/99_qemu.bin

# 3. 查看输出（应看到启动信息 + 持续运行计数）
type uart_out.txt
```

运行结果示例：

```
=====================================
  HK32F030M_SDK on QEMU (Cortex-M0)
  SystemInit OK, main entered!
=====================================
>> running... 20
>> running... 40
```

验证内容：
- 启动文件（data 拷贝 / bss 清零）正常工作
- `SystemInit` 时钟初始化正常
- 进入 `main` 并持续循环运行（LED GPIO 操作在 QEMU 中不崩溃）

设计要点：
- **QEMU 机器**：`microbit`（nRF51，Cortex-M0 内核，RAM 也从 0x20000000 起始）
- **输出方式**：microbit 板载 nRF51 UART0 直接输出（Windows 上 QEMU semihosting 的 stdio chardev 有已知问题，UART 走 `-serial` 最可靠）
- **SysTick 延时**：HK32 的 SysTick 用 HCLK/8 时钟源，QEMU 中该时钟不递减会死循环，故例程使用软件延时
- **`HK32F030M_QEMU` 宏**：跳过 `SystemInit` 中对 FLASH 信息区（0x1FFFF820）的读取（QEMU 未映射该区域）

## 烧录（手动）

使用任意支持 Cortex-M0 的烧录工具将 `.bin` 或 `.hex` 下载到芯片即可，例如：

- **J-Link**：`JLink.exe` + `JLinkConfig`（目标器件选择 Cortex-M0 / HK32F030M）
- **ST-Link**：STM32CubeProgrammer（选择对应 HK32F030M 型号或 Cortex-M0）
- 官方资料中的 Keil 工程也可直接复用本项目生成的 `.hex`

## 合并历史与文件覆盖校验

本 SDK 的完整来源与取舍过程记录在 **`docs/整理说明.md`**，要点：

**第一轮合并（历史三目录 → 本 SDK）**：由 `HK32F030Mxx/`（原厂资料 + 8/6 旧 SDK）、
`HK32F030Mxx_SDK/`（8/7）、`HK32F030Mxx_SDK(1)/`（8/8，基底）三个历史目录按「最新版为基底、
并入原厂资料、哈希级去重、不并入构建产物与旧快照」规则合并；该轮保留的历史中断模板参考
现位于工作区上一级 `_archive/legacy_8-7_it_templates/`（第三轮移出 SDK 目录）。

**第二轮合并（`HK32F030M_SDK` ↔ `HK32F030Mxx_SDK` 全集合并）**：

- 代码/构建基底取 `HK32F030Mxx_SDK`（更新：SDK object 单次编译、C 版 weak `SysTick_Handler`、
  `syscalls.c` 弱引用、100/101 例程、jlink-bin、`misc/` 小写路径、`.clang-format`、`audio_dump/`、
  `reference/archives/` 归档等）；文档/资料基底取旧 `HK32F030M_SDK`（15 篇寄存器文档 +
  99-coverage-gap、`docs/官方资料/` 原厂 PDF、`docs/整理说明.md`、`31_sigma_delta_dac` 例程、
  上游 `hk32f030m-template-main` 工程、历史中断模板、`tools/` HK Config、
  `picolibc-1.8.12/`、例程 31 等）。
- 12 个同路径不同内容文件的取舍：`startup_hk32f030m.s`（取 B 版：删除汇编 weak SysTick、改由
  `bsp_delay.c` 提供 C weak 版本）、`hk32f030m.h`（取 B：新增 `UID_TypeDef/UID_BASE`，其余为排版差异）、
  `hk32f030m_flash.h/.c`（取 B：参数改名 `uid`，功能等价）、`hk32f030m_gpio.c`（排版差异，取 B）、
  `sdk/port/syscalls.c`（B 新版弱引用 `bsp_uart_putc`）、`bsp_usart.h`（B：多套引脚方案 +
  `DEBUG_USART_BAUDRATE`）、`bsp_delay.c/h`（B：weak SysTick + tick 计数）、
  `12_spi_flash/bsp_spi_flash.c`（B：SPI 预分频 4→2）、`README.md`（本文件，合并两版）、
  `docs/README.md`/`.gitignore`/`.vscode/tasks.json`（取并集）、`Misc/`↔`misc/`（统一为小写 `misc/`）。
- BSP 组织：第二轮曾按 B 的「BSP 随例程分发」组织，旧版集中式 `sdk/bsp/`（13 文件）归档到
  `_archive/legacy_A_snapshot/sdk/bsp/`；第四轮改为「通用 BSP 单份放 `sdk/bsp/` + xmake 自动引入，
  特化 BSP 随例程」（见「通用 BSP 复用」一节）。`examples/31_sigma_delta_dac/` 从旧版恢复
  （B 中为空目录）并补齐所需 BSP。
- 独有资产全部收录：`audio_dump/`、`docs/ch455g.PDF/.txt`、`sdk/third_party/fifo`、`sdk/third_party/log.h`、
  `misc/HK32F030M.svd`、`HKMicrochip.zip` 与 `app_hk32-master.7z`（第三轮重打包为
  `reference/archives/app_hk32-master_src.zip`）、`.clang-format`、`.github/skills/` 完整技能集；
  被替换/移走的旧版文件原样保存在工作区上一级 `_archive/legacy_A_snapshot/`。
- 不并入：`build/`、`.xmake/`、`.vscode/.cache`、`.git`、`.eide/`、`docs/hk32f030m-template-main.zip`
  （与上游工程目录 196/196 文件重复）。
- **逐文件覆盖校验**：以两套 SDK 全量文件清单（旧版 253 个 / B 版 568 个非构建产物文件）按 MD5 比对，
  结果 A 版 missing 0、B 版 missing 0（迁移/归档/预期修改均已登记）；核验脚本、两套原始文件清单
  （`A.csv`/`B.csv`，含 MD5）与核验报告随第三轮整理移到工作区上一级
  **`_archive/merge-tools/`**，可随时重跑（在工作区根目录执行 `python _archive/merge-tools/verify.py`）。

**第三轮（`reference/` 重构，2026-12-01）**：回答「reference 里的文件是干什么的、能否拆进
examples/sdk」并对 `reference/` 做精简+增值：

- 迁入正式结构：上游 FreeRTOS V10.5.1 内核 + GCC/ARM_CM0 port → `sdk/third_party/freertos/`，
  例程 → `examples/32_freertos`；上游 4 份 SVD → `misc/svd/`；上游 Apache-2.0 LICENSE/README →
  `docs/致谢/`；原厂应用笔记中 SDK 未覆盖的 9 类功能移植为 `examples/33~42`
  （复位、时钟、低功耗、FLASH 编程、EEPROM、64 位 UID、BEEP、IAP 双区升级、I2C 从机）。
- 归档：删除了已抽干的 `reference/app_hk32-master/`（1737 文件/101MB 原厂工程，剔除构建产物后
  重打包为 `reference/archives/app_hk32-master_src.zip`，仅 3.0MB / 1263 个源码工程文件）与
  `reference/hk32f030m-template-main/`（175 文件，FreeRTOS/SVD/LICENSE 已迁走）；
  `reference/` 现仅保留 `README.md` 与 `archives/`。历史快照与合并核验脚本移到工作区上一级
  `_archive/`（`legacy_8-7_it_templates/`、`legacy_A_snapshot/`、`merge-tools/`）。
- `xmake.lua` 的 `sdk_firmware()` 增加 `opts`（`files`/`incdirs`/`cflags`/`ldflags`）与例程目录
  自动 `add_includedirs`；新增 11 个固件 target，全量 **46 个目标 `xmake -r -y` 0 error/0 warning、
  6.92s** 通过。详见 `docs/整理说明.md` 第三轮章节与 `reference/README.md` 去向表。

**第四轮（examples 通用 BSP 复用，2026-12-01）**：回答「examples 里大量重复文件能否复用」。
`examples/` 根目录下 287 个重复副本（757KB，6 组通用 BSP）收敛到 `sdk/bsp/` 一份（12 个文件），
删除 262 个副本 / 766KB；`xmake.lua` 增加 `sdk_bsp_usage` 表，`sdk_firmware()` 按表自动引入
`add_files(sdk/bsp/<模块>.c)`（表由 `tools/gen_example_bsp.py` 扫描生成，`--check` 可校验漂移）；
新增 `tools/export_example.py` 保持「例程 + 所需 BSP」可自包含导出；特化 BSP 与 `variants/`
原厂存档不动。全量 **46 个目标 `xmake -r -y` 0 error/0 warning、8.39s** 通过，体积持平或略降。
详见 `docs/整理说明.md` 第四轮章节。

## 常见问题

**Q：提示 `arm-none-eabi-gcc not found`？**
A：确认工具链已安装，将其 `bin` 目录加入系统 PATH 后重新配置：
`xmake f -p cross -a arm --cross=arm-none-eabi-`；
未加入 PATH 时也可配合 `--sdk=<工具链根目录>` 指定查找路径。

**Q：RAM 只有 2KB（F4P6），printf 的浮点/长整型输出占用较大怎么办？**
A：printf 已改用 mpaland 实现（不再依赖 newlib，体积更小且不使用堆）。16KB FLASH 器件默认关闭浮点（`%f`）；
如需浮点可 `xmake f --enable_printf_float=y`（体积 +4~5KB）。RAM 紧张时可调小 `USART_RX_BUF_SIZE`、
RTT 缓冲区（`SEGGER_RTT_Conf.h`）。

**Q：如何修改系统主频？**
A：在 `sdk/include/hk32f030m_conf.h` 中取消注释 `SYSCLK_SOURCE` 宏（见上文"高级配置"），
默认 HSI 32MHz，支持 8M/16M/32M/LSI/EXTCLK。

## 许可与致谢

本 SDK 中的固件库（`sdk/hklib`）与 CMSIS 器件文件源自航顺官方发布资料（Copyright HKMicroChip），仅做整理与工程适配；BSP 与构建脚本为原创内容。使用上游 `hk32f030m-template` 工程的例程（27~31、32 的 FreeRTOS 移植）、FreeRTOS 内核（MIT，`sdk/third_party/freertos/LICENSE.md`）、SEGGER RTT、mpaland printf、picolibc 遵循各自原作者许可；原厂应用笔记移植例程（33~42）源自原厂 `app_hk32-master` 应用代码（见 `reference/archives/app_hk32-master_src.zip`），上游工程 Apache-2.0 许可见 `docs/致谢/Apache-2.0.txt`。第三方组件来源与许可汇总见 `docs/致谢/README.md`。三轮目录合并、去重、`reference/` 重构、第四轮 BSP 复用与逐文件校验过程记录于 `docs/整理说明.md`。
