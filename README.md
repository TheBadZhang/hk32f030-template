# HK32F030M_SDK

基于航顺 **HK32F030M 系列**（ARM Cortex-M0）的一套全新嵌入式 SDK，使用 **xmake** 构建系统 + **GNU Arm Embedded Toolchain（arm-none-eabi-gcc）** 编译。

本 SDK 从官方《片外设库》（固件库 V1.1.x）与《参考例程》中提炼而来：

- 完整保留官方标准固件库（`hk32f030m_xxx.c/h`，ADC / GPIO / USART / TIM / I2C / SPI / RCC …）
- 重新编写 **GNU 语法启动文件** 与 **GNU ld 链接脚本**（替代 Keil 工程）
- 增加实用 **BSP 板级支持包**（LED / KEY / USART 环形队列 / SysTick 延时 / 调试输出）
- 集成两大开源组件替换 newlib 标准库接口：
  - **mpaland printf**（`third_party/printf`）替代 newlib 的 printf/sprintf/snprintf
  - **SEGGER RTT**（`third_party/rtt`）调试输出通道（J-Link RTT Viewer 实时查看）
- 链接脚本 `_Min_Heap_Size = 0`：**彻底禁用动态内存分配**，禁止 newlib printf/malloc/free/scanf/sprintf/snprintf
  （SRAM 仅 2~4KB，应用请使用静态/全局数组）
- 无需 Keil / IAR，纯命令行一键构建，产出 `.elf / .bin / .hex` 固件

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

---

## 目录结构

```
HK32F030M_SDK/
├── xmake.lua                 # 顶层构建脚本（工具链、器件、固件目标）
├── startup/
│   ├── startup_hk32f030m.s   # GNU as 启动文件（向量表 + data/bss 初始化）
│   └── linker/               # 链接脚本（按 FLASH/RAM 容量分三种）
│       ├── hk32f030m_flash_16k_2k.ld
│       ├── hk32f030m_flash_16k_4k.ld
│       └── hk32f030m_flash_32k_4k.ld
├── sdk/
│   ├── cmsis/                # CMSIS 内核头文件 + 器件头文件（hk32f030m.h）
│   ├── hklib/                # 官方标准固件库（src / inc）
│   ├── include/              # SDK 配置文件 hk32f030m_conf.h、公共头 define.h
│   └── bsp/                  # 板级支持包
│       ├── bsp_led.c/h       # LED（PD1/PC7/PA2，低电平点亮）
│       ├── bsp_key.c/h       # 按键（PC4/PA1，扫描模式）
│       ├── bsp_exti.c/h      # EXTI 按键中断（PC4/PA1 下降沿）
│       ├── bsp_usart.c/h     # USART1 收发 + 接收环形队列
│       ├── bsp_debug.c/h     # 调试输出：printf 底层 _putchar → RTT 通道0 + USART1
│       ├── bsp_delay.c/h     # SysTick 精确延时（delay_us/delay_ms）
│       └── syscalls.c        # newlib 系统调用重定向（_write/_sbrk(禁用)/_exit…）
├── third_party/              # 第三方组件（替代 newlib 标准库接口）
│   ├── printf/               # mpaland printf（printf.h 提供 printf/sprintf/snprintf）
│   └── rtt/                  # SEGGER RTT（SEGGER_RTT.c + SEGGER_RTT_printf.c）
├── app/                      # 应用模板（main.c / main.h）
└── examples/                 # 参考例程（移植自官方 01~26 全套例程）
    ├── 01_led_blink/         # LED 流水灯
    ├── 02_usart_printf/      # USART1 收发回显 + printf
    ├── 03_key_led/           # 按键控制 LED
    ├── 04_mco_output/        # RCC MCO 时钟输出
    ├── 05_exti_key/          # EXTI 外部中断（按键中断）
    ├── 06_systick/           # SysTick 系统定时器
    ├── 08_usart_queue/       # USART1 环形队列接收
    ├── 09_usart_led/         # USART1 指令控制 LED
    ├── 10_i2c_eeprom/        # 硬件 I2C 读写 AT24C02
    ├── 11_i2c_eeprom_gpio/   # GPIO 模拟 I2C 读写 AT24C02
    ├── 12_spi_flash/         # SPI 读写串行 FLASH（HK25Q40）
    ├── 13_adc_single/        # ADC 单通道（中断读取）
    ├── 14_adc_multi/         # ADC 多通道（间断模式）
    ├── 15_tim6_timer/        # TIM6 基本定时器定时
    ├── 16_tim1_timer/        # TIM1 高级定时器定时
    ├── 17_tim1_pwm/          # TIM1 PWM 互补输出带死区
    ├── 18_tim1_capture/      # TIM1 PWM 输入捕获
    ├── 19_iwdg/              # IWDG 独立看门狗
    ├── 20_wwdg/              # WWDG 窗口看门狗
    ├── 21_pwr_sleep/         # PWR 睡眠模式（EXTI 唤醒）
    ├── 22_pwr_stop/          # PWR 停止模式（EXTI 唤醒）
    ├── 23_pwr_stop_awu/      # PWR 停止模式（AWU 唤醒）
    ├── 24_ram_led/           # RAM 调试——流水灯
    ├── 25_internal_flash/    # 读写内部 FLASH
    ├── 26_flash_protect/     # 设置/解除 FLASH 读写保护
    ├── 27_max7219_led/       # SPI 驱动 MAX7219 8x8 点阵
    ├── 28_i2s_audio/         # I2S 音频输出（8kHz 语音）
    ├── 29_adc_polling/       # ADC 单次轮询多通道
    ├── 30_internal_eeprom/   # 内部 EEPROM 读写 + 64 位 UID 读取
    ├── 31_sigma_delta_dac/   # Σ-Δ DAC：ADC 8kHz → 2阶调制 → 互补 PWM（OSR 4/8/16/32/64）+ SPI Flash 驱动
    └── 99_qemu/              # QEMU 模拟器验证（无硬件运行）
```

## 环境要求

| 工具 | 版本 | 说明 |
| ---- | ---- | ---- |
| [xmake](https://xmake.io) | ≥ 3.0 | 构建系统，已内置 `cross` 平台与 GCC 规则 |
| GNU Arm Embedded Toolchain | 任意版本（如 14.x） | 提供 `arm-none-eabi-gcc` 等工具 |
| QEMU（可选） | ≥ 7.0 | `qemu-system-arm`，用于无硬件验证（microbit 机器） |

## 快速开始

```bash
# 1. 配置（使用 xmake 内置 cross 工具链，--cross 指定编译器前缀）
xmake f -p cross -a arm -m debug --cross=arm-none-eabi-

# 2. 构建（app + 全部例程，自动产出 .elf/.bin/.hex）
xmake

# 3. 只构建某个目标
xmake build 01_led_blink
xmake build 02_usart_printf
xmake build 03_key_led
xmake build app

# 4. 一键烧录（构建后自动烧录到开发板）
xmake run 01_led_blink
xmake run app
```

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
| `app` | 空应用模板 | 01 工程模板 |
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
| `31_sigma_delta_dac` | Σ-Δ DAC：PD6 ADC 8kHz → 2 阶 Σ-Δ 调制 → PD2/PB4 互补 PWM（`SD_OSR` 宏切换 4/8/16/32） | 自研 |
| `99_qemu` | QEMU 模拟器验证（无硬件运行） | 自研 |

## 编译优化

- 默认 **-O2 优化** + **全量 LTO（链接时优化）** + `-ffunction-sections/-fdata-sections`，链接时 `--gc-sections` 裁剪未用代码。
- **构建架构**：不编译 SDK 静态库，每个固件目标直接把**全部 SDK 源码**（固件库 + CMSIS + BSP）与例程源码放在同一 target 中编译。
  这样所有源文件（含 SDK）统一参与 LTO，跨文件优化最大化；代价是每个目标都会编译一遍 SDK 源码，构建时间略长。
- 注意：当前工具链（GNU Arm Embedded Toolchain）缺少 `liblto_plugin`，LTO 对象无法归档进静态库，
  这也是采用"单一 target 直接编译"而非静态库方案的原因之一。
- `sdk/bsp/syscalls.c` 中 newlib 系统调用符号使用 `__attribute__((used))` 保留，
  防止全量 LTO + `--gc-sections` 误裁剪（libc.a 内部引用无法阻止 LTO 裁剪）。
- 实测效果：相比"库普通编译 + 固件 LTO"的混合方案，全量 LTO 进一步缩小固件体积约 **7%~12%**
  （如 `25_internal_flash` 6032→5300B，`02_usart_printf` 5172→4604B）。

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

`printf()` 底层 `_putchar` 由 `sdk/bsp/bsp_debug.c` 提供，同时输出到：

- **SEGGER RTT 通道 0**：连接 J-Link 后可用 **J-Link RTT Viewer / RTT Client** 实时查看（无需占用串口）
- **USART1**（PA3-TX / PD6-RX，115200-8-N-1）：串口助手查看，未调用 `USART_Config()` 时自动丢弃

RTT 缓冲区默认 256B（`third_party/rtt/Config/SEGGER_RTT_Conf.h` 可调）。
另外可直接调用 `SEGGER_RTT_printf(0, "...", ...)`（RTT 自带格式化，不经过 UART）。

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

`bsp_usart.h` 支持在编译时定义 `UART_PORT_TX_A3_RX_B4` 切换 RX 到 PB4(AF4)：

```bash
xmake f --cflags="-DUART_PORT_TX_A3_RX_B4"
```

### 7. 内存占用打印

每次链接自动输出 `--print-memory-usage` 报告（FLASH/RAM/EEPROM 使用率）。

### 8. 中断服务函数：无需 hk32f030m_it.c 模板

`startup_hk32f030m.s` 已为**全部**中断提供 `.weak` 弱定义（统一跳转 `Default_Handler`
死循环兜底），因此**工程默认不需要 `hk32f030m_it.c`**，未使用的中断无需任何代码。

需要实际处理中断时（如 EXTI 按键、USART 接收、TIM 定时中断）：

1. 从 `misc/hk32f030m_it_template.c / .h` 复制到你的工程目录
2. 只保留/实现你要用的那几个 Handler（其余删除，startup 会兜底）
3. 参考已实现中断的例程：`05_exti_key`（EXTI）、`06_systick`（SysTick）、
   `08_usart_queue`（USART 回调）、`13_adc_single`（ADC EOC）等

注意：使用 SDK `bsp_usart.c` 的中断接收时，不要重复定义 `USART1_IRQHandler`，
只需实现弱回调 `USART1_RxCpltCallback`（见例程 08）。

### 9. VSCode 一键任务

`.vscode/tasks.json` 提供 build / clean / configure 等任务，可在 VS Code 中按 `Ctrl+Shift+B` 一键构建。

### 10. 一键烧录（J-Link / PyOCD）

```bash
# 默认使用 J-Link（自动查找 C:\Program Files\SEGGER\JLink\JLink.exe）
xmake run 01_led_blink

# 改用 PyOCD（需 pyocd，配合 misc/ 下的 HK32 DFP pack 自动识别器件）
xmake f -p cross --flasher=pyocd
xmake run app

# 关闭烧录（只构建不烧录）
xmake f -p cross --flasher=none

# 指定工具路径（可选）
xmake f --jlinkexe="C:\Program Files\SEGGER\JLink\JLink.exe"
xmake f --pyocdexe="C:\path\to\pyocd.exe"
```

- **J-Link**：SWD 接口 4000kHz，自动生成烧录脚本并调用 JLink.exe（含 `misc/jlink-script` 抑制固件更新弹窗）
- **PyOCD**：使用 `misc/HKMicroChip.HK32F030xMxx_DFP.1.0.17.pack` 识别 HK32F030M 器件，
  自动执行擦除 + 烧录 .hex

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

本 SDK 中的固件库（`sdk/hklib`）与 CMSIS 器件文件源自航顺官方发布资料（Copyright HKMicroChip），仅做整理与工程适配；BSP 与构建脚本为原创内容。使用时请遵守原厂许可条款。
