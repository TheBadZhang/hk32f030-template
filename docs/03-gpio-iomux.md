# 03 GPIO 与 IOMUX

> 依据：用户手册 V1.5 第 8、9 章；数据手册 V1.3 第 6 章。

## 1. GPIO 基地址与寄存器

| 端口 | 基地址 | 复位 MODER | 复位 PUPDR |
|---|---|---|---|
| GPIOA | 0x4800_0000 | 0x2800_0000（PA5~7 模拟） | 0x2400_0000（PA5~7 上拉） |
| GPIOB | 0x4800_0400 | 0 | 0 |
| GPIOC | 0x4800_0800 | 0 | 0 |
| GPIOD | 0x4800_0C00 | 0 | 0 |

| 偏移 | 寄存器 | 说明 |
|---|---|---|
| 0x00 | MODER | 每 IO 2 位：00 输入 01 输出 10 复用 11 模拟（只支持 8 个位：PA/PB/PC/PD 的 bit0~7） |
| 0x04 | OTYPER | 每 IO 1 位：0 推挽 1 开漏 |
| 0x08 | OSPEEDR | 每 IO 2 位：00 低速 01 中速（仅两位有效） |
| 0x0C | PUPDR | 每 IO 2 位：00 无 01 上拉 10 下拉 11 保留 |
| 0x10 | IDR | 输入数据（bit y=IO y） |
| 0x14 | ODR | 输出数据 |
| 0x18 | BSRR | 低 8 位=BSy 置位 ODRy；bit16~23=BRy 复位 ODRy；BS 优先 |
| 0x1C | LCKR | bit16=LCKK 锁键（写序列 1/0/1 后读确认），bit0~7=LCK0~7 |
| 0x20 | AFRL | 每 IO 4 位：AF0~AF7 选择（仅 bit0~7 的 IO） |
| 0x28 | BRR | 写 1 复位 ODR 对应位 |
| 0x30 | IOSR | 施密特开关：0=使能（默认） 1=禁用 |

- 端口只有 8 位（PA1~3、PB4~5、PC3~7、PD1~6），MODER 等寄存器高位保留
- 头文件已定义 `GPIOA~D` 结构体指针与全部位宏（`GPIO_MODER_*`、`GPIO_BSRR_*` 等）

## 2. 端口配置表（速查）

| MODER | OTYPER | PUPDR | 模式 |
|---|---|---|---|
| 01 输出 | 0 推挽 | 00/01/10 | 推挽 / +上拉 / +下拉 |
| 01 输出 | 1 开漏 | 00/01/10 | 开漏 / +上拉 / +下拉 |
| 10 复用 | 0/1 | 00/01/10 | 复用推挽 / 复用开漏（+上下拉） |
| 00 输入 | X | 00/01/10 | 浮空 / 上拉 / 下拉 |
| 11 模拟 | X | X | 模拟（ADC 输入等，施密特强制关） |

- 复位后默认浮空输入；例外：**PB5=SWCLK 下拉、PD5=SWDIO 上拉**
- IDR 每 1 个 AHB 周期采样一次；输出配置时读 IDR 得到引脚电平（开漏可读）
- 施密特：模拟模式下强制关闭；其他模式由 IOSR 控制，建议开启增强抗干扰

## 3. 外设复用功能配置步骤

1. 在 `GPIOx_AFRL` 中把 IO 接到所需 AFx
2. 配 `OTYPER`（类型）、`PUPDR`（上下拉）、`OSPEEDR`（速度）
3. `MODER=10`（复用功能）
4. ADC 输入则 `MODER=11`（模拟）
5. 外设时钟 + GPIO 时钟都要开（见 02-clock-reset.md）

## 4. IOMUX（仅 SON8/TSSOP16 封装可用）

TSSOP20/QFN20 引脚全直出，**无需配置 IOMUX**。SON8/TSSOP16 用寄存器把单引脚映射到不同 IO。

基地址 `0x4001_7C00`（`GPIOMUX` 结构体，时钟 `RCC_APB1ENR.IOMUXEN[30]`，复位 `IOMUXRST[30]`）：

| 偏移 | 寄存器 | 位 | 功能 |
|---|---|---|---|
| 0x000 | PIN_FUNC_SEL | [2] PB5_I2C1_SEL：AF0 时 0=SWCLK 1=I2C1_SDA | |
| | | [1] PC4_TIM1_SEL：AF3 时 0=CH4 1=CH2N | |
| | | [0] PC3_TIM1_SEL：AF3 时 0=CH3 1=CH1N | |
| 0x004 | PKG_PIN_SEL | [8:7] PD6_PIN_SEL：00=PD6 01=PA1¹ 10=PD4 11=PA2¹ | |
| | | [6:5] PD5_PIN_SEL：00=PD5 01=PD3¹ 10=PD1 11=PC6¹ | |
| | | [4:3] PC4_PIN_SEL：00=PC4 01=PC5¹ 10=PC3 11=PC7¹ | |
| | | [2:1] PB5_PIN_SEL：00/11=PB5 01=PA3¹ 10=PD2 | |
| | | [0] NRSTPA0_PIN_SEL：0=NRST/PA0 1=PB4¹（仅上电复位可改） | |
| 0x008 | NRST_PIN_KEY | [15:0] 写 `0x5AE1` 后才有权改 NRSTPA0_PIN_SEL / NRST_PA0_SEL；改完自动复位为 0 | |
| 0x00C | NRST_PA0_SEL | [0] 0=NRST 1=PA0（仅上电复位可改；NRST 引脚复用为 PA0 时建议加外部上拉） | |
| 0x010 | TIM2_CH0_IN_SEL | [1:0] 00/11=外部引脚 01=分频后 HSI 10=114kHz LSI（TIM2 CH1 输入源） | |

¹ 16/20 引脚封装禁止该选项（手册表注）。NRST 相关位只能在上电复位后改一次。

> ⚠️ 头文件 `hk32f030m.h` **缺少 IOMUX 位宏**（仅有 `GPIOMUX_TypeDef` 结构体），
> 使用位操作时需自行 `#define`（清单见 99-coverage-gap.md）。hklib 无 IOMUX 驱动。

## 5. 引脚复用功能表（AF0~AF7）

> 完整表见 `14-pinmap.md`。速记（开发板/常用）：
> - **AF0**：I2C1（PB4=SCL、PC5=SDA、PC6=SCL、PB5=SDA 需 IOMUX、PD1/PD4/PD7=SMBA）+ SWD（PB5=SWCLK、PD5=SWDIO）
> - **AF1**：USART1（PA3=TX、PD6=RX、PB4/PD6=RX、PD1=TX、PD4=CK、PC3=CK）
> - **AF2**：SPI1/I2S（PA2/PC5/PD3=SCK、PD4=MOSI、PB4/PC4/PC7/PD6=MISO、PA3/PD7=WS、PC6/PD2=SD）
> - **AF3**：TIM1（PC6/PD1=CH1、PC7/PD2/PD6=CH2、PD3/PD7=CH3、PC4/PD4=CH4、PC3=CH3/CH1N、PC4=CH4/CH2N、PA1/PA2/PA3=CH1N/CH2N/CH3N、PA0/PB5=BKIN、PC5/PD5=ETR）
> - **AF4**：TIM2（PC3/PC5/PD4/PD7=CH1、PB5/PD3/PD6=CH2、PA0/PA3/PC6/PD2=CH3、PA2/PC4/PD1=CH4、PA1/PB4/PC7/PD5=ETR）
> - **AF5**：RCC_MCO、**AF6**：BEEP、**AF7**：ADC1_ETR（触发输入）

## 6. GPIO 代码模板

```c
// 输出 LED（开发板 LED1=PD1 低亮）
RCC->AHBENR |= RCC_AHBENR_GPIODEN;
GPIOD->MODER = (GPIOD->MODER & ~GPIO_MODER_MODER1) | GPIO_MODER_MODER1_0;  // PD1 输出
GPIOD->OTYPER &= ~GPIO_OTYPER_OT_1;      // 推挽
GPIOD->BSRR = GPIO_BSRR_BS_1;            // 置 1（关灯，低亮）
GPIOD->BRR  = GPIO_BRR_BR_1;             // 清 0（亮灯）

// 输入按键（KEY1=PC4，内部上拉）
RCC->AHBENR |= RCC_AHBENR_GPIOCEN;
GPIOC->MODER &= ~GPIO_MODER_MODER4;             // 输入
GPIOC->PUPDR = (GPIOC->PUPDR & ~GPIO_PUPDR_PUPDR4) | GPIO_PUPDR_PUPDR4_0;  // 上拉
uint8_t key = (GPIOC->IDR & GPIO_IDR_4) ? 1 : 0;

// 复用功能（USART1_TX = PA3 = AF1）
RCC->AHBENR |= RCC_AHBENR_GPIOAEN;
GPIOA->AFRL = (GPIOA->AFRL & ~GPIO_AFRL_AFRL3) | (1U << (4*3));  // AF1
GPIOA->MODER = (GPIOA->MODER & ~GPIO_MODER_MODER3) | GPIO_MODER_MODER3_1;  // 复用
GPIOA->OSPEEDR |= GPIO_OSPEEDR_OSPEEDR3_0;      // 中速（常用）

// 模拟（ADC 输入 PD6=AIN1）
RCC->AHBENR |= RCC_AHBENR_GPIODEN;
GPIOD->MODER |= GPIO_MODER_MODER6;              // 11 模拟
```
