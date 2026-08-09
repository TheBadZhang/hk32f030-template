# 05 ADC（12 位模数转换器）

> 依据：用户手册 V1.5 第 11 章；数据手册 V1.3 表 4-19（电气参数）。
> 基地址 `0x4001_2400`（APB2），中断 = ADC1_IRQn(12，与 EXTI8 共用)。

## 1. 特性

- 逐次逼近型 12 位（可配 12/10/8/6 位）；转换时间 12bit=1µs（tCONV=(1.5+12.5)=14 ADC 时钟）
- ⚠️ **ADC 时钟上限 14MHz**（数据手册表 4-19，非用户手册示例的 16MHz）；fADC 范围 0.6~14MHz
- ⚠️ **有效精度 8 位**（12 位分辨率）；采样率最高 1MSPS；外部输入阻抗 ≤50kΩ；转换电压范围 0~VDD
- **6 通道**：AIN0~4 外部（PD5/PD6/PC4/PD3/PD2）+ AIN5 内部（VREFINT 参考电压）；小型封装通道数见 `01-device-overview.md`（SON8=3、TSSOP16=4、TSSOP20/QFN20=5）
- 差分模式：AIN0/1、AIN2/3 两对（`ADC_CR2.SDIF=1` 时 AIN4、VREFINT 不可用）
- 自校准；单次/连续/扫描/不连续；模拟看门狗（AWD）；硬件过采样；等待模式（WAIT）、自动关断（AUTOFF）
- 触发源：TIM1_TRGO/CC1/CC2/CC3/CC4、TIM2_TRGO、TIM6_TRGO、IO_TRIG
- 可编程采样时间 SMP[2:0]（1.5~239.5 个 ADC 时钟，全通道共用）
- Stop 模式 AWD 唤醒（Beeper 定时触发）

## 2. 寄存器速查（基地址 0x4001_2400）

| 偏移 | 寄存器 | 复位值 | 关键位 |
|---|---|---|---|
| 0x00 | ISR | 0 | AWD[7] OVR[4] EOS[3] EOC[2] EOSMP[1] ADRDY[0]（写 1 清） |
| 0x04 | IER | 0 | AWDIE[7] OVRIE[4] EOSIE[3] EOCIE[2] EOSMPIE[1] ADRDYIE[0] |
| 0x08 | CR | 0 | ADCAL[31] ADSTP[4] ADSTART[2] ADDIS[1] ADEN[0] |
| 0x0C | CFGR1 | 0 | AWDCH[28:26] AWDEN[23] AWDSGL[22] DISCEN[16] AUTOFF[15] WAIT[14] CONT[13] OVRMOD[12] EXTEN[11:10] EXTSEL[8:6] ALIGN[5] RES[4:3] SCANDIR[2] |
| 0x10 | CFGR2 | 0 | CKMODE[31:30]：00=异步(HSI 分频) 01=PCLK/2 10=PCLK/4 |
| 0x14 | SMPR | 0 | SMP[2:0]：000=1.5 001=7.5 010=13.5 011=28.5 100=41.5 101=55.5 110=71.5 111=239.5 |
| 0x20 | TR | 0x0000_0FFF | HT[27:16]（高阈值） LT[11:0]（低阈值） |
| 0x28 | CHSELR | 0 | CHSEL5..0：选转换序列通道 |
| 0x40 | DR | 0 | DATA[15:0] 转换结果（右对齐时用低 12/10/8/6 位） |
| 0x308 | CCR | 0 | VREFEN[22]：VREFINT 通道使能 |
| 0x3F0 | CR2 | 0 | WAKE_EN[31]（AWD 唤醒使能） SDIF[1]（差分使能） |

## 3. 配置与转换序列（寄存器级模板）

### 3.1 单通道单次软件触发（如 PD6=AIN1）

```c
RCC->APB2ENR |= RCC_APB2ENR_ADCEN;              // 1. 开 ADC 时钟
RCC->AHBENR  |= RCC_AHBENR_GPIODEN;
GPIOD->MODER |= GPIO_MODER_MODER6;              // 2. PD6 模拟模式

// 3. 关 ADC 后配置（写配置前保证 ADEN=0）
ADC1->CR &= ~ADC_CR_ADEN;
ADC1->CR |= ADC_CR_ADCAL;                        // 4. 校准
while (ADC1->CR & ADC_CR_ADCAL);                 //    等待校准完成（校准系数在 DR[6:0]）

ADC1->CFGR1 &= ~(ADC_CFGR1_CONT | ADC_CFGR1_EXTEN);   // 5. 单次、软件触发
ADC1->CFGR1 |= ADC_CFGR1_SCANDIR;                //    扫描方向无关紧要（单通道）
ADC1->CHSELR = ADC_CHSELR_CHSEL1;               // 6. 选 AIN1 通道
ADC1->SMPR = ADC_SMPR_SMP_0;                    // 7. 采样 7.5 周期

ADC1->ISR |= ADC_ISR_ADRDY;                     // 8. 使能前清 ADRDY
ADC1->CR |= ADC_CR_ADEN;                        // 9. 使能
while (!(ADC1->ISR & ADC_ISR_ADRDY));           //    等待就绪

ADC1->CR |= ADC_CR_ADSTART;                     // 10. 启动
while (!(ADC1->ISR & ADC_ISR_EOC));             // 11. 等转换结束
uint16_t v = ADC1->DR;                          // 12. 读结果（读 DR 自动清 EOC）
```

### 3.2 校准流程（标准步骤）

1. 确保 `ADEN=0`；2. `ADCAL=1`；3. 等 `ADCAL=0`；4. 从 `ADC_DR[6:0]` 读校准系数（掉电/复位会丢，可保存）

### 3.3 使能/禁用 ADC

- 使能：`ISR.ADRDY` 写 1 → `CR.ADEN=1` → 等 `ISR.ADRDY=1`
- 禁用：确认 `ADSTART=0`（否则先 `ADSTP=1` 并等其为 0）→ `ADDIS=1` → 等 `ADEN=0` → （可选）`ADRDY` 写 1

### 3.4 连续模式 / 硬件触发 / 多通道

```c
// 连续模式：CFGR1.CONT=1，其余同上
// 硬件触发：EXTEN[1:0]=01 上升沿 / 10 下降沿 / 11 双沿；EXTSEL[2:0]：
//   000 TIM1_TRGO  001 TIM1_CC4  010 TIM2_TRGO  011 TIM6_TRGO
//   100 TIM1_CC1   101 TIM1_CC2   110 TIM1_CC3   111 IO_TRIG
// 多通道扫描：CHSELR 置多 bit；SCANDIR=0 从低通道号起正向，=1 反向
// 不连续：DISCEN=1，每触发一次转一个通道（与 CONT 互斥）
```

## 4. 模拟看门狗（AWD）

```c
ADC1->TR  = (HT << 16) | LT;                  // 阈值（分辨率<12bit 时低 LSB 必须为 0）
ADC1->CFGR1 |= ADC_CFGR1_AWDEN;               // 使能 AWD（AWDSGL=0 监控全部通道）
// 单通道：AWDSGL=1 + AWDCH[2:0]=通道号
ADC1->IER |= ADC_IER_AWDIE;                   // 可选中断
// ISR.AWD 写 1 清；触发 EXTI8 → ADC1_IRQn
```

## 5. VREFINT 与电压换算

- `ADC_CCR.VREFEN=1` 使能内部参考通道（AIN5）；`ADC_IN5 = VREFINT`
- **VREFINT_CAL 校准值**（25°C，3.3V 下测得）存储于 `0x1FFF_F834`~`0x1FFF_F837`（32 位）
- 实际 VDDA = 3.3 × VREFINT_CAL / VREFINT_S（S=实测值）
- 绝对电压：Vch = VDDA × ADC_DATA / FULL_SCALE（12bit 时 4095）

## 6. Stop 模式 AWD 唤醒（Beeper 定时触发采样）

1. 配 `ADC_CR2.WAKE_EN=1`、`ADC_CFGR1.AWDEN=1`（**不能使能连续/间断模式**）
2. 触发信号来自 Beeper TRGO（无需配 EXTI/EXTSEL）；转换完若 AWD 未置位则自动回 Stop
3. 比较范围由 AWDSGL/AWDCH 决定；`ISR.AWD` 直接送 EXTI8 唤醒，无需 AWDIE
4. Beeper 触发频率 = BEEP 输出频率 /1024（如 1kHz → 约 0.98Hz）

## 7. 注意事项

- `RES[1:0]`（分辨率）只能在 `ADEN=0` 时改；`WAIT` 只能在 `ADSTART=0` 时写
- 配置寄存器（IER/CFGRx/SMPR/TR/CHSELR/CCR）只能在 `ADEN=1 且 ADSTART=0` 时写
- **EOC 清法**：写 1 或**读 ADC_DR**；EOSMP 只能写 1 清
- WAIT=1（等待模式）：上一次数据未被读取或 EOC 未清前不开始新转换，防低频时钟溢出
- AUTOFF=1：空闲自动掉电，触发时自动上电（自动模式不置 ADRDY）
- 差分模式（SDIF=1）：CH0/1、CH2/3 配对，CH4/5 不可用
- 采样结束与转换结束间隔极短，建议轮询/WFE 而非中断+WFI
- ADC 时钟（异步 HSI 源）：`RCC_CFGR4.ADCHSIPRE[30:26]`，值 n → fADC = HSI/(1+0.5n)。
  满足 fADC≤14MHz（数据手册上限）：取 n≥3 → 32M/2.5=12.8MHz；常用 n=4 → 32M/3≈10.7MHz。
  也可选 PCLK/2 或 PCLK/4（`ADC_CFGR2.CKMODE`）作为同步源
- 1MSPS 采样率对应 fADC=14MHz + SMP=1.5（tCONV=14×1/14M=1µs）；降低分辨率可进一步提速
