# 06 定时器 TIM1 / TIM2 / TIM6

> 依据：用户手册 V1.5 第 12、13、14 章。寄存器布局与 STM32F0 高度一致。

## 0. 三个定时器对比

| 特性 | TIM1（高级） | TIM2（通用） | TIM6（基本） |
|---|---|---|---|
| 基地址 | 0x4001_2C00 | 0x4000_0000 | 0x4000_1000 |
| 计数器 | 16 位 | **32 位** | 16 位 |
| 计数模式 | 上/下/中央对齐 | 上/下/中央对齐 | 上（可配 DIR） |
| 通道 | CH1~4（CH1~3 有互补输出 CHxN） | CH1~4（无互补） | 无 |
| 重复计数器 RCR | ✓ | ✗ | ✗ |
| 刹车/死区 BDTR | ✓（CH1~3） | ✗ | ✗ |
| 编码器/霍尔/六步 PWM | ✓ | ✓（编码器） | ✗ |
| 主从同步 TRGO | ✓ | ✓ | ✓（仅 MMS） |
| 中断 | 更新/触发/捕获比较/刹车/COM | 更新/触发/捕获比较 | 更新 |
| 时钟 | PCLK（APB 分频=1）或 2×PCLK | 同左 | 同左 |

## 1. TIM1 寄存器速查（偏移，全部 16 位寄存器）

| 偏移 | 寄存器 | 关键位 |
|---|---|---|
| 0x00 | CR1 | **CC4_ADC_SEL[31]**（见下） CKD[9:8] ARPE[7] CMS[6:5] DIR[4] OPM[3] URS[2] UDIS[1] CEN[0] |
| 0x04 | CR2 | OIS4/OIS3N/OIS3/OIS2N/OIS2/OIS1N/OIS1[14:8] TI1S[7] MMS[6:4] CCUS[2] CCPC[0] |
| 0x08 | SMCR | ETP[15] ECE[14] ETPS[13:12] ETF[11:8] MSM[7] TS[6:4] **OCCS[3]**（OCREF 清除源：0=内部 1=ETRF） SMS[2:0] |
| 0x0C | DIER | BIE[7] TIE[6] COMIE[5] CC4IE[4] CC3IE[3] CC2IE[2] CC1IE[1] UIE[0] |
| 0x10 | SR | CC4OF..CC1OF[12:9] BIF[7] TIF[6] COMIF[5] CC4IF~CC1IF[4:1] UIF[0] |
| 0x14 | EGR | BG[7] TG[6] COMG[5] CC4G~CC1G[4:1] UG[0] |
| 0x18 | CCMR1 | CH1/CH2 输入捕获（IC1F/IC1PSC/CC1S…）或输出比较（OC1M/OC1PE/OC1FE/OC1CE…） |
| 0x1C | CCMR2 | CH3/CH4 同左 |
| 0x20 | CCER | CCxE/CCxNE/CCxP/CCxNP（每通道 4 位，bit1:0=CC1E/CC1P, bit3:2=CC1NE/CC1NP…） |
| 0x24 | CNT | 16 位计数器 |
| 0x28 | PSC | 预分频（fCK_CNT=fCK_PSC/(PSC+1)） |
| 0x2C | ARR | 自动重装 |
| 0x30 | RCR | REP[7:0] 重复计数（REP+1 次更新才产生一次 UEV） |
| 0x34~0x40 | CCR1~4 | 捕获/比较值 |
| 0x44 | BDTR | MOE[15] AOE[14] BKP[13] BKE[12] OSSR[11] OSSI[10] LOCK[9:8] DTG[7:0] 死区 |

> **HK 特色位**：`TIM1_CR1.CC4_ADC_SEL[31]`：0=ADC 的 CC4 触发来自端口 CH4 信号；1=改由内部 OC4REF。
> ⚠️ 头文件 `hk32f030m.h` **缺少该位定义**（见 99-coverage-gap.md）。自补：`#define TIM_CR1_CC4_ADC_SEL ((uint32_t)0x80000000U)`

### TIM1 与 TIM2 内部触发连接（SMCR.TS）

| 从定时器 | ITR0(000) | ITR1(001) | ITR2(010) |
|---|---|---|---|
| TIM1 | TIM2 | TIM6 | ADC_AWD |
| TIM2 | TIM1 | TIM6 | ADC_AWD |

## 2. TIM2/TIM6 寄存器速查

- TIM2：CR1/CR2/SMCR/DIER/SR/EGR/CCMR1/CCMR2/CCER/CNT/**32 位**/PSC/ARR/CCR1~4（偏移同 TIM1，无 RCR/BDTR）
- TIM6：CR1[0x00](ARPE/DIR/OPM/URS/UDIS/CEN)、CR2[0x04](MMS[6:4])、DIER[0x0C](UIE)、SR[0x10](UIF)、EGR[0x14](UG)、CNT[0x24]、PSC[0x28]、ARR[0x2C]（**复位值 0xFFFF**）

## 3. 通用配置序列

### 3.1 定时中断（如 TIM6 1ms，PCLK=32MHz）

```c
RCC->APB1ENR |= RCC_APB1ENR_TIM6EN;           // 开时钟（TIM1 用 APB2ENR.TIM1EN；TIM2 用 APB1ENR.TIM2EN）
TIM6->PSC  = 32-1;                            // 32M/32 = 1MHz
TIM6->ARR  = 1000-1;                          // 1ms 更新
TIM6->DIER |= TIM_DIER_UIE;                   // 开更新中断
NVIC_EnableIRQ(TIM6_IRQn);
TIM6->CR1 |= TIM_CR1_CEN;                     // 启动
// ISR：if(TIM6->SR & TIM_SR_UIF){ TIM6->SR = ~TIM_SR_UIF; ... }
```

### 3.2 PWM 输出（TIM1 CH1=PD1，1kHz，占空 50%）

```c
RCC->APB2ENR |= RCC_APB2ENR_TIM1EN;
RCC->AHBENR  |= RCC_AHBENR_GPIODEN;
GPIOD->AFRL = (GPIOD->AFRL & ~GPIO_AFRL_AFRL1) | (3U << 4);   // PD1 AF3 = TIM1_CH1
GPIOD->MODER = (GPIOD->MODER & ~GPIO_MODER_MODER1) | GPIO_MODER_MODER1_1;

TIM1->CR1 &= ~TIM_CR1_CEN;
TIM1->PSC = 32-1;                 // 1MHz 计数时钟
TIM1->ARR = 1000-1;               // 1kHz
TIM1->CCMR1 = (TIM1->CCMR1 & ~TIM_CCMR1_OC1M) | TIM_CCMR1_OC1M_2 | TIM_CCMR1_OC1M_1;  // PWM 模式1 (110)
TIM1->CCMR1 |= TIM_CCMR1_OC1PE;   // 预装载
TIM1->CCR1 = 500;                 // 占空 50%
TIM1->CCER |= TIM_CCER_CC1E;      // 输出使能
TIM1->BDTR |= TIM_BDTR_MOE;       // ★ 主输出使能（TIM1 必须！TIM2 不需要）
TIM1->CR1 |= TIM_CR1_ARPE | TIM_CR1_CEN;   // 预装载 + 启动
```

### 3.3 互补 PWM + 死区（TIM1 CH1=PC6 / CH1N=PA1）

```c
// PC6=AF3  CH1；PA1=AF3 CH1N；PA0 可选 BKIN
TIM1->CCER |= TIM_CCER_CC1E | TIM_CCER_CC1NE;   // OC1 + OC1N 均输出
TIM1->BDTR |= TIM_BDTR_MOE | TIM_BDTR_OSSI;
TIM1->BDTR = (TIM1->BDTR & ~TIM_BDTR_DTG) | (100 << 0);  // 死区 100 个 tDTS 周期
// DTG 具体死区时长按手册公式（tDTS 由 CR1.CKD 决定）
```

### 3.4 输入捕获（测量脉冲宽度）

```c
TIM1->CCMR1 |= TIM_CCMR1_CC1S_0;               // CC1S=01: 输入，IC1 映射 TI1（PD1 等 AF3 引脚）
TIM1->CCMR1 = (TIM1->CCMR1 & ~TIM_CCMR1_IC1F) | (0x0 << 4);   // 无滤波
TIM1->CCER &= ~TIM_CCER_CC1P;                  // 上升沿捕获（00 非反相）
TIM1->CCER |= TIM_CCER_CC1E;                   // 捕获使能
TIM1->CR1 |= TIM_CR1_CEN;
// 中断中读 TIM1->CCR1 得计数值，两次捕获相减 × (PSC+1)/fCK 得时间
```

### 3.5 PWM 输入模式（测量周期+占空比，需 TI1FP1/TI2FP2 接同一信号）

1. CH1 捕获上升沿得周期（CCR1），CH2（映射 TI1）捕获下降沿得占空（CCR2）
2. 配置：`CCMR1.CC1S=01`、`CCMR1.CC2S=10`（IC2 映射 TI1）、双沿极性、`SMCR.SMS=100`(复位模式)、`TS=101`(TI1FP1)

### 3.6 编码器接口（TIM2，PC3/PC5=CH1/CH2 或 PD3/PD6）

```c
TIM2->SMCR = (TIM2->SMCR & ~TIM_SMCR_SMS) | TIM_SMCR_SMS_0 | TIM_SMCR_SMS_1;  // SMS=011 编码器模式3
TIM2->CCMR1 = TIM_CCMR1_CC1S_0 | TIM_CCMR1_CC2S_0;   // CC1S=01, CC2S=01 输入
TIM2->CCER &= ~(TIM_CCER_CC1P | TIM_CCER_CC2P);      // 非反相
TIM2->CNT = 0; TIM2->ARR = 0xFFFF; TIM2->CR1 |= TIM_CR1_CEN;
// 读 TIM2->CNT（32 位）得编码器位置
```

### 3.7 单脉冲 / 刹车

```c
// 单脉冲：CR1.OPM=1，下一次更新停止
// 刹车：BDTR.BKE=1 使能；BKP 选极性；刹车输入在 BKIN 引脚（PA0/PB5=AF3）
//       产生刹车时 MOE 自动清 0、BIF 置 1；AOE=1 时下个更新自动恢复 MOE
```

## 4. 从模式（SMS[2:0]）与主模式（MMS[2:0]）速查

- SMS：000 关 001/010/011 编码器 100 复位 101 门控 110 触发 111 外部时钟1
- MMS：000 复位(UG) 001 使能(CNT_EN) 010 更新 011 比较脉冲(CC1IF) 100~111 OC1REF~OC4REF
- TS（触发选择）：000 ITR0 001 ITR1 010 ITR2 011 ITR3 100 TI1F_ED 101 TI1FP1 110 TI2FP2 111 ETRF
- ECE（外部时钟模式 2）：计数器由 ETRF 有效沿驱动，配合 ETPS 预分频、ETF 滤波

## 5. 输出比较模式（OCxM[2:0]）

000 冻结 / 001 匹配置有效 / 010 匹配置无效 / 011 翻转 / 100 强制无效 / 101 强制有效 / **110 PWM1** / **111 PWM2**

## 6. 注意事项

- TIM1 输出 PWM 必须置 `BDTR.MOE=1`，否则 OCx 不输出（TIM2/TIM6 无 BDTR）
- TIM1 与 TIM2 内部触发连接：ITR0=对方、ITR1=TIM6、ITR2=ADC_AWD（见 3 节表）
- 预装载：`ARPE=1`（ARR 缓冲）、`OCxPE=1`（CCRx 缓冲）在更新事件时生效
- 中央对齐模式 CMS[1:0] 决定 CCxIF 何时置位（仅下数/仅上数/双向）
- 重复计数器 RCR：REP+1 次周期才产生一次更新事件（PWM 周期计数）
- 编码器模式最大外部时钟 = fTIMxCLK/4（每个边沿）
- 计数器外部时钟最高 fTIMxCLK/2（CH1~CH4 输入）
- 调试模式：`DBGMCU_APB1_FZ`（0x4001_5808）的 DBG_TIM1/2/6_STOP 位可冻结计数器
