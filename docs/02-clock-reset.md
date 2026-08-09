# 02 复位和时钟控制（RCC）

> 依据：用户手册 V1.5 第 6 章。基地址 `0x4002_1000`，空间 0x400。

## 1. 复位源与复位标志

- **系统复位**（除 RCC_CSR 复位标志外全部复位）：NRST 低电平、WWDG、IWDG、软件复位（`AIRCR.SYSRESETREQ`）、低功耗管理复位（选项字节 `nRST_STOP=0` 时进入 Stop 产生）
- **电源复位**：POR/PDR（内置，无需外部复位电路）
- 复位源在 `RCC_CSR`（偏移 0x24）查询：`LPWRRSTF[31] WWDGRSTF[30] IWDGRSTF[29] SFTRSTF[28] PORRSTF[27] PINRSTF[26]`，写 `RMVF[24]=1` 清除

## 2. 时钟源（HK 无 PLL！）

| 时钟 | 频率 | 使能位 | 用途 |
|---|---|---|---|
| HSI | 32MHz RC（±2% 粗调 HSICAL[13:8]、±0.2% 精调 HSITRIM[7:3]） | `RCC_CR.HSION[0]` | 复位后默认 SYSCLK；FLITFCLK/ADC/I2C/USART 的 HSI 分频源 |
| LSI | 114kHz RC（±10% 误差） | `RCC_CSR.LSION[0]` | IWDG/AWU/Beeper/MCO；DeepSleep 时钟 |
| EXTCLK | GPIO 外部输入 1~32MHz | `RCC_CR.EXTCLKON[16]` | 经 `RCC_CFGR4.EXTCLK_SEL[1:0]` 选 EXTCLK1~4 |

- 复位后 HSI 自动作为 SYSCLK；**HSI 作为 SYSCLK 时软件不能关 HSI**
- 从 Stop 唤醒自动开 HSI；CSS 检测到外部时钟异常也自动开 HSI
- IWDG 一旦激活，LSI 不能被软件关闭（除非复位）

## 3. 时钟树（要点）

```
HSI32M ──┬── SW[1:0] 选 SYSCLK ── HPRE[3:0] ── HCLK ── PPRE[2:0] ── PCLK
EXTCLK ──┤                                                    └→ TIMxCLK = PCLK(分频=1) 或 2×PCLK(分频≠1)
LSI ─────┘
```

- AHB/APB 最大 32MHz；SysTick 用 HCLK 或 HCLK/8
- **FLITFCLK**（Flash 编程时钟）：源 = HSI 或 SYSCLK（`RCC_CFGR4.FLITFCLK_SEL[10:9]`），分频 `FLITFCLK_PRE[14:11]`（系数=值+1），**必须 2MHz≤FLITFCLK≤6MHz**；擦写期间禁止改
- **I2S 时钟 = SYSCLK 直驱**
- **ADC 时钟**：可选 ADC 异步（HSI 经 `ADCHSIPRE[30:26]` 分频）或 PCLK/2、PCLK/4（`ADC_CFGR2.CKMODE`）
- **I2C 时钟**：`RCC_CFGR4.I2C1CLK_SEL[15]=0` 时由 `RCC_CFGR3.I2C1SW[4]` 选（0=HSI/1=SYSCLK）；`=1` 时用 PCLK
- **USART 时钟**：`RCC_CFGR3.USART1SW[1:0]`：00=PCLK（默认）01=SYSCLK 11=HSI（经 `USARTHSIPRE[4:0]` 分频）
- `RCC_CFGR4` 的 HSI 分频器均为 **0.5 步进**：值 n 表示 HSI/(1+n×0.5)，如 ADCHSIPRE=0→HSI/1，1→HSI/1.5，…，31→HSI/16.5

## 4. RCC 寄存器速查

| 偏移 | 寄存器 | 复位值 | 关键位 |
|---|---|---|---|
| 0x00 | RCC_CR | 0x0000_XX83 | CSSON[19] EXTCLKRDY[17] EXTCLKON[16] HSICAL[13:8] HSITRIM[7:3] HSIRDY[1] HSION[0] |
| 0x04 | RCC_CFGR | 0x0000_0010 | MCOPRE[30:28] MCO[27:24] PPRE[10:8] HPRE[7:4] SWS[3:2] SW[1:0] |
| 0x08 | RCC_CIR | 0x0000_0000 | CSSC[23] EXTRDYC[19] HSIRDYC[18] LSIRDYC[16] EXTRDYIE[11] HSIRDYIE[10] LSIRDYIE[8] CSSF[7] EXTRDYF[3] HSIRDYF[2] LSIRDYF[0] |
| 0x0C | RCC_APB2RSTR | 0 | DBGMCURST[22] USART1RST[14] SPI1RST[12] TIM1RST[11] ADCRST[9] SYSCFGRST[0] |
| 0x10 | RCC_APB1RSTR | 0 | IOMUXRST[30] BEEPERRST[29] PWRRST[28] I2C1RST[21] AWURST[16] WWDGRST[11] TIM6RST[4] TIM2RST[0] |
| 0x14 | RCC_AHBENR | 0x0000_0014 | IOPDEN[20] IOPCEN[19] IOPBEN[18] IOPAEN[17] CRCEN[6] FLITFEN[4] SRAMEN[2] |
| 0x18 | RCC_APB2ENR | 0 | DBGMCUEN[22] USART1EN[14] SPI1EN[12] TIM1EN[11] ADCEN[9] SYSCFGEN[0] |
| 0x1C | RCC_APB1ENR | 0 | IOMUXEN[30] BEEPEREN[29] PWREN[28] I2C1EN[21] AWUEN[16] WWDGEN[11] TIM6EN[4] TIM2EN[0] |
| 0x24 | RCC_CSR | 0 | 复位标志[31:24] LSIRDY[1] LSION[0] |
| 0x28 | RCC_AHBRSTR | 0 | IOPDRST[20] IOPCRST[19] IOPBRST[18] IOPARST[17] CRCRST[6] |
| 0x30 | RCC_CFGR3 | 0 | I2C1SW[4] USART1SW[1:0] |
| 0xE0 | RCC_CSS | 0x1E00_0000 | CSS_THRESHOLD[31:25]：CSS 计数阈值，最低检测频率≈16MHz/阈值（复位值 30 → <1MHz 触发 NMI） |
| 0xE8 | RCC_CFGR4 | 0x280A_280A | ADCHSIPRE[30:26] EXTCLK_SEL[25:24] I2CHSIPRE[20:16] I2C1CLK_SEL[15] FLITFCLK_PRE[14:11] FLITFCLK_SEL[10:9] USARTHSIPRE[4:0] |

> ⚠️ 注意 `RCC_CFGR4` 复位值含有效默认分频（0x280A_280A），不要整体清零，按位修改。

## 5. 配置步骤（模板）

### 5.1 使能外设时钟（GPIO 示例）

```c
// 1. 使能 GPIO 时钟
RCC->AHBENR |= RCC_AHBENR_GPIOAEN | RCC_AHBENR_GPIOCEN | RCC_AHBENR_GPIODEN;
// 2. 使能 APB 外设时钟
RCC->APB2ENR |= RCC_APB2ENR_USART1EN | RCC_APB2ENR_TIM1EN | RCC_APB2ENR_ADCEN | RCC_APB2ENR_SYSCFGEN;
RCC->APB1ENR |= RCC_APB1ENR_I2C1EN | RCC_APB1ENR_TIM2EN | RCC_APB1ENR_PWREN | RCC_APB1ENR_BEEPEREN | RCC_APB1ENR_AWUEN;
// 3. 外设复位（可选，清残留状态）：写 1 再写 0
RCC->APB2RSTR |= RCC_APB2RSTR_USART1RST; RCC->APB2RSTR &= ~RCC_APB2RSTR_USART1RST;
```

### 5.2 系统时钟配置（保持 32MHz 全速）

```c
// HSI=32MHz 已是复位默认 SYSCLK，通常无需切换
RCC->CFGR &= ~(RCC_CFGR_HPRE | RCC_CFGR_PPRE);   // HPRE=0000 → HCLK=SYSCLK；PPRE=000 → PCLK=HCLK
```

### 5.3 Flash 编程时钟（FLITFCLK）配置

```c
// 选 HSI 作为源，分频到 4MHz（32M/8）：FLITFCLK_PRE = 7（系数=7+1=8）
RCC->CFGR4 = (RCC->CFGR4 & ~(RCC_RCC_CFGR4_FLITFCLK_SE | RCC_RCC_CFGR4_FLITFCLK_PRE))
           | (0U << 9)          // FLITFCLK_SEL=00: HSI
           | (7U << 11);        // FLITFCLK_PRE=7 → 32M/8 = 4MHz ✓
```

### 5.4 使用外部 GPIO 时钟（EXTCLK）

```c
RCC->CFGR4 &= ~RCC_RCC_CFGR4_EXTCLK_SEL;   // EXTCLK1（PA1，或封装映射脚）
RCC->CR |= RCC_CR_EXTCLKON;                 // 使能外部时钟
while (!(RCC->CR & RCC_CR_EXTCLKRDY));      // 等待稳定
RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW) | (1 << 0);  // SW=01 选外部时钟
// 可选：RCC->CR |= RCC_CR_CSSON;           // 开启 CSS，频率异常时产生 NMI 并自动回切 HSI
```

### 5.5 LSI / MCO

```c
RCC->CSR |= RCC_CSR_LSION;                 // 开 LSI
while (!(RCC->CSR & RCC_CSR_LSIRDY));      // 等待稳定（3 个 LSI 周期后清 LSIRDY）
// MCO 输出（需把 MCO 引脚配为 AF5，见 14-pinmap.md）
RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_MCO) | RCC_CFGR_MCO_SYSCLK;   // 输出 SYSCLK
RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_MCO_PRE) | (0 << 28);         // MCOPRE=000 不分频
```

## 6. 注意事项

- 外设时钟关闭时写其寄存器，读回全 0（易误判）
- `RCC_GetClocksFreq()`（hklib）返回 SYSCLK/HCLK/PCLK 结构，供波特率等计算
- CSS：`EXTCLKON=1` 且 `EXTCLKRDY=1` 后 CSS 硬件开始检测；低于阈值 → `CSSF=1` + NMI + 自动停止检测并切回 HSI；`CSSC=1` 清标志
- MCO 引脚复位后为普通 GPIO，需配 AF5 才能输出时钟（PD5 等，见 pinmap）
