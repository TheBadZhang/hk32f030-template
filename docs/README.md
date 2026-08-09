# HK32F030M 寄存器级开发参考文档（由官方 PDF 整理）

> 本文档集由官方《HK32F030M 用户手册 V1.5》《HK32F030M 数据手册 V1.3》《HK32F030M 开发板 v2.01》
> 《航顺 MCU 开发入门及常见问题汇总》整理而成，目标是**无需再翻 PDF，直接搓寄存器**即可开发。
> 所有寄存器位定义均已核对官方手册，可直接用于寄存器级编程（也可对照 `sdk/hklib` 驱动理解）。

## 使用方法（给 Agent / 开发者）

1. **先读本文件 + `01-device-overview.md`**，了解器件资源、存储器映射、时钟总览、中断向量。
2. 开发某个外设时，读对应的分册（如 `05-adc.md`）：
   - 每个外设分册含：**基地址/寄存器偏移速查表 → 关键位定义 → 配置步骤序列 → 注意事项**。
3. **硬件设计/电气参数**（极限值、功耗、IO 驱动、时钟精度、ADC 特性、Flash 寿命、封装）查 `15-electrical-parameters.md`。
4. 位掩码可直接在 `sdk/cmsis/device/include/hk32f030m.h` 中查找（`#define 外设_寄存器_位`）。
   - ⚠️ 头文件**缺失**的部分已逐条标注在 `99-coverage-gap.md`，需自行 `#define`。
4. 引脚/复用功能表见 `14-pinmap.md`；与官方 SDK 覆盖差异见 `99-coverage-gap.md`。

## 文档目录

| 文件 | 内容 |
|---|---|
| `01-device-overview.md` | 型号资源、系统架构、存储器映射、启动与 IVT 重映射、中断向量表 |
| `02-clock-reset.md` | RCC：复位源、HSI/LSI/EXTCLK、时钟树、全部时钟寄存器（含 CFGR4 分频器/CSS） |
| `03-gpio-iomux.md` | GPIO 全部寄存器、IOMUX 引脚复用、PIN_FUNC_SEL/PKG_PIN_SEL |
| `04-nvic-exti.md` | NVIC 中断配置、EXTI 全部寄存器与唤醒事件管理 |
| `05-adc.md` | ADC：12bit、校准、单/连续/扫描/间断、AWD、VREFINT、差分、Stop 唤醒 |
| `06-timers.md` | TIM1(高级)/TIM2(32bit)/TIM6(基本)：全部寄存器、PWM/捕获/编码器/死区/刹车 |
| `07-usart.md` | USART：7/8/9bit、波特率公式、LIN/IrDA/智能卡/半双工/自动波特率/唤醒 |
| `08-spi-i2s.md` | SPI（4~16bit、FIFO、TI 模式、NSS 脉冲、CRC）+ I2S（Philips/MSB/LSB/PCM） |
| `09-i2c.md` | I2C：时序计算表、主/从模式序列、SMBus/PEC/超时、Stop 唤醒 |
| `10-flash-eeprom.md` | Flash 编程/擦除序列、选项字节、读/写保护、EEPROM、IVT 偏移寄存器 |
| `11-power-lowpower.md` | PWR 低功耗模式、AWU 自动唤醒、Beeper 蜂鸣器/ADC 定时触发 |
| `12-watchdogs.md` | IWDG（含窗口/超时表）、WWDG（含超时公式） |
| `13-misc-sys.md` | SYSCFG、CRC、UID、DBGMCU 调试支持 |
| `14-pinmap.md` | 4 种封装引脚定义、AF0~AF7 复用功能表、开发板原理图速查 |
| `15-electrical-parameters.md` | **数据手册硬件参数**：极限值/工作条件/功耗/时钟精度/IO 特性/ADC 特性/Flash 寿命/封装/典型电路 |
| `99-coverage-gap.md` | **手册功能 vs SDK 覆盖差异分析**（含头文件缺失位定义清单） |

## 关键速查（一眼掌握）

- **内核**：Cortex-M0 @ 32 MHz（无乘除指令；SysTick 校准值 4000 @4MHz=1ms）
- **系统时钟**：HSI=32MHz（复位默认 SYSCLK），LSI=114kHz（IWDG/AWU/Beeper），GPIO 外部时钟 1~32MHz
- **存储**：16KB Flash（128页×128B）+ 448B EEPROM（0x0C000000）+ 2KB SRAM（0x20000000）
- **外设**：USART1、SPI1/I2S、I2C1、TIM1(高级/互补)、TIM2(32bit)、TIM6(基本)、ADC1(12bit/6ch)、IWDG、WWDG、AWU、Beeper、CRC、EXTI
- **IO 数量**：随封装不同——SON8=6 / TSSOP16=14 / TSSOP20=16 / QFN20=16（PA1~3、PB4~5、PC3~7、PD1~6）；SON8/TSSOP16 可经 IOMUX 扩展到 18 IO
- **电压**：1.8V~3.6V（Flash 等待周期与 VDD 相关，见 `10-flash-eeprom.md`）；ADC fADC≤14MHz、有效精度 8 位
- **功耗**：Run 2.338mA@32MHz、Sleep 1.197mA、DeepSleep 0.613mA、Stop 30.12µA（详见 `15-electrical-parameters.md`）
- **寄存器访问**：APB 外设寄存器支持 8/16/32 位访问（桥自动扩展为 32 位）；外设时钟复位后全部关闭，用前必须开 `RCC_AHBENR/RCC_APBxENR`

> ⚠️ **HK32F030M 与 STM32F0 差异速记**（写代码最容易踩坑）：
> 1. USART 数据寄存器是 `RDR/TDR`（无 `DR`）；SPI 是 `SPI_DR`（同 STM32）
> 2. 无 PLL！时钟只有 HSI(32M)/LSI(114k)/外部 GPIO 时钟三种源，分频靠 `RCC_CFGR4` 的 `.5` 步进分频器
> 3. Flash 擦除后为**随机值**（不是 0xFF）；编程必须半字，EEPROM 才按字节
> 4. I2C 是 STM32F0 风格寄存器（CR1/CR2/OAR1/OAR2/TIMINGR/ISR/ICR/RXDR/TXDR），但 `TIMINGR` 计算需按手册表配置
> 5. 定时器时钟 = PCLK（APB 分频=1 时）或 2×PCLK（APB 分频≠1 时），硬件自动
> 6. IOMUX 只在 SON8/TSSOP16 封装上可用（TSSOP20/QFN20 全引脚直出，无需配置）
