# 01 器件总览：型号 / 存储器映射 / 启动 / 中断向量

> 依据：用户手册 V1.5 第 1~2、10 章；数据手册 V1.3 第 1、2、6 章。
> 硬件参数（极限值/功耗/IO 特性/封装）见 `15-electrical-parameters.md`。

## 1. 型号与资源

| 型号 | 封装 | Flash | SRAM | EEPROM | 主频 | IO¹ | 外部中断¹ | ADC 外部通道¹ | 备注 |
|---|---|---|---|---|---|---|---|---|---|
| HK32F030MF4U6 | QFN20 | 16KB | 2KB | 448B | 32MHz | 16 | 16 | 5（AIN0~4） | 无 EXTCLK2 |
| HK32F030MF4P6 | TSSOP20 | 16KB | 2KB | 448B | 32MHz | 16 | 16 | 5（AIN0~4） | 开发板所用 |
| HK32F030MD4P6 | TSSOP16 | 16KB | 2KB | 448B | 32MHz | 14 | 14 | 4（AIN0~3） | 支持 IOMUX |
| HK32F030MJ4M6 | SON8 | 16KB | 2KB | 448B | 32MHz | 6 | 6 | 3（AIN0~2） | 支持 IOMUX |

¹ 数据手册表 2-1：可用 GPIO / 外部中断 / ADC 外部通道数随封装不同。SON8/TSSOP16 经 IOMUX 可扩展至 18 个 GPIO 及全部外设 IO（见 `03-gpio-iomux.md`）。

- 工作电压 1.8~3.6V；Run 模式 2.338mA@32MHz@3.3V；Sleep 1.197mA；DeepSleep 0.613mA；Stop 30.12µA；支持 Sleep/DeepSleep/Stop（无 STANDBY）；详见 `15-electrical-parameters.md`
- 16 个 GPIO 全引出（TSSOP20/QFN20）：PA1~3、PB4~5、PC3~7、PD1~6（SON8/TSSOP16 需 IOMUX 扩展）
- 与 STM8S003F3P6 引脚兼容（20 脚，可替代 STM8S003F3P6/N76E003）

## 2. 系统架构与总线

- Cortex-M0 + AHB-Lite @32MHz；外设全部挂在 APB 上；GPIO 挂在 AHB2（地址 0x4800_0000 起）
- ICode/DCode 总线接 Flash；**所有外设复位后时钟关闭**（除 SRAM/FLITF），使用前必须开 RCC 时钟使能位
- APB 寄存器支持 8/16 位访问（桥自动扩展为 32 位访问）

## 3. 存储器映射（HK32F030MF4P6）

| 地址 | 大小 | 内容 |
|---|---|---|
| `0x0000_0000`~`0x0000_3FFF` | 16KB | Flash（CPU 访问 0x0800_0000 等价于物理 0x0000_0000） |
| `0x0C00_0000`~`0x0C00_01BF` | 448B | **EEPROM**（按字节擦/写） |
| `0x1FFF_F800`~`0x1FFF_F817` | 24B | 选项字节（Option Bytes） |
| `0x1FFF_F818`~`0x1FFF_F83F` | 40B | 系统出厂设置（用户不可擦写） |
| `0x2000_0000`~`0x2000_07FF` | 2KB | SRAM |
| `0x4000_0000`~`0x4001_FFFF` | - | APB 外设 |
| `0x4002_0000`~`0x4002_3FFF` | - | AHB 外设（RCC/FLASH/CRC） |
| `0x4800_0000`~`0x4800_0FFF` | - | GPIOA/B/C/D（AHB2） |
| `0xE000_0000`~ | - | Cortex-M0 内部外设（NVIC/SysTick/SCB） |

## 4. 外设基地址速查（全部）

| 外设 | 基地址 | 总线 | 外设 | 基地址 | 总线 |
|---|---|---|---|---|---|
| TIM2 | 0x4000_0000 | APB1 | EXTI | 0x4001_0400 | APB2 |
| TIM6 | 0x4000_1000 | APB1 | ADC1 | 0x4001_2400 | APB2 |
| WWDG | 0x4000_2C00 | APB1 | TIM1 | 0x4001_2C00 | APB2 |
| IWDG | 0x4000_3000 | APB1 | SPI1 | 0x4001_3000 | APB2 |
| I2C1 | 0x4000_5400 | APB1 | USART1 | 0x4001_3800 | APB2 |
| PWR | 0x4000_7000 | APB1 | DBGMCU | 0x4001_5800 | APB2 |
| AWU | 0x4000_7800 | APB1 | GPIOMUX | 0x4001_7C00 | APB1 |
| BEEPER | 0x4000_7C00 | APB1 | RCC | 0x4002_1000 | AHB |
| SYSCFG | 0x4001_0000 | APB2 | FLASH | 0x4002_2000 | AHB |
| GPIOA/B/C/D | 0x4800_0000 / 0x400 / 0x800 / 0xC00 | AHB2 | CRC | 0x4002_3000 | AHB |

头文件宏：`TIM2_BASE`/`TIM6_BASE`/`WWDG_BASE`/`IWDG_BASE`/`I2C1_BASE`/`PWR_BASE`/`AWU_BASE`/`BEEPER_BASE`/`SYSCFG_BASE`/`EXTI_BASE`/`ADC1_BASE`/`TIM1_BASE`/`SPI1_BASE`/`USART1_BASE`/`DBGMCU_BASE`/`GPIOMUX_BASE`/`RCC_BASE`/`FLASH_R_BASE`/`CRC_BASE`/`GPIOA_BASE`...

## 5. 启动配置与中断向量表重映射

- 复位后 CPU 从 0x0000_0000 取栈顶、0x0000_0004 开始执行（即 Flash）
- **Cortex-M0 不支持硬件 IVT 重映射**，HK32 通过两个途径实现：
  1. **SRAM 映射**：把 IVT 拷贝到 0x2000_0000，再置 `SYSCFG_CFGR1.MEM_MODE=11`（SRAM 映射到 0x0000_0000）
  2. **`FLASH.INT_VEC_OFFSET`（偏移 0x74）**：直接偏移 IVT，适合 IAP。规则：
     - `INT_VEC_OFFSET[13:0]` 最低 2 位必须为 0，最小 4
     - 设为 Y：CPU 访问 0x0800_0000~0x0800_00FF 时实际访问 `(Y+0x0800_0000)~(Y+0x0800_00FF)`
     - Y≥0x100 后，物理 0x0800_0000~0x0800_00FF 不可访问（Bootloader 不要放那）
     - IAP 工程里被 APP 调用的函数必须定义在 0x0800_00FF 之后
- 调试引脚复位态：PB5(SWCLK)=下拉、PD5(SWDIO)=上拉；其余 IO 复位为浮空输入

## 6. 中断向量表（NVIC）

21 个可屏蔽中断（2 位优先级，4 级可配置）。`IRQn` 枚举定义于 `hk32f030m.h`。

| IRQn | 位置 | 名称 | 说明 | IRQn | 位置 | 名称 | 说明 |
|---|---|---|---|---|---|---|---|
| 0 | WWDG_IRQn | WWDG | 窗口看门狗 | 14 | TIM1_CC_IRQn | TIM1 捕获/比较 |
| 2 | EXTI11_IRQn | **AWU_WKP** | EXTI 线11=AWU 唤醒 | 15 | TIM2_IRQn | TIM2 全局 |
| 3 | FLASH_IRQn | FLASH | Flash 全局 | 17 | TIM6_IRQn | TIM6 全局 |
| 4 | RCC_IRQn | RCC | RCC 全局（CSS 等） | 21 | EXTI6_IRQn | EXTI 线6 |
| 5~10 | EXTI0~5_IRQn | EXTI0~5 | 外部中断线 | 22 | EXTI7_IRQn | EXTI 线7 |
| 11 | TIM1_BRK_IRQn | TIM1 刹车 | | 23 | I2C1_IRQn | I2C（与 EXTI10 共用） |
| 12 | ADC1_IRQn | ADC | **与 EXTI 线8 共用** | 25 | SPI1_IRQn | SPI1 |
| 13 | TIM1_UP_TRG_COM_IRQn | TIM1 更新/触发 | | 27 | USART1_IRQn | USART1（与 EXTI9 共用） |

- 保留位置：1, 16, 18, 19, 20, 24, 26, 28~31（0x44/0x80/0x88/0x8C/0x90/0xA0/0xA8/0xB0~0xBC）
- **EXTI8~11 与内设共享 NVIC 通道**：EXTI8→ADC1_IRQn、EXTI9→USART1_IRQn、EXTI10→I2C1_IRQn、EXTI11→EXTI11_IRQn(AWU)

## 7. SysTick

- 校准值 4000：SysTick 时钟 4MHz（HCLK/8）时产生 1ms 基准
- SysTick 时钟源可选 HCLK 或 HCLK/8（由 Cortex-M0 `SYST_CSR.CLKSOURCE` 决定）
