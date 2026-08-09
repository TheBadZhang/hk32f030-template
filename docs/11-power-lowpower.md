# 11 电源控制 PWR / 自动唤醒 AWU / 蜂鸣器 Beeper

> 依据：用户手册 V1.5 第 5、15、21 章。

## 1. PWR（基地址 0x4000_7000，时钟 APB1ENR.PWREN）

| 偏移 | 寄存器 | 复位值 | 位 |
|---|---|---|---|
| 0x00 | CR | 0 | LPDS[0]：Stop 模式下调节器低功耗模式（1=低功耗，唤醒更慢但更省电） |
| 0x68 | VREF_SEL | 0x8000 | VTEST_SEL[15:14]：10=0.8V 参考输出到 ADC，11=LDO 电压输出到 ADC（默认 1.2V），其它=关闭 |

- 电源：VDD/VDDA 1.8~3.6V，内部 LDO 输出 1.2V 内核电压；VDDA/VSSA 必须接 VDD/VSS
- POR/PDR 内置，无需外部复位电路

### 1.1 低功耗模式

| 模式 | 进入 | 唤醒 | 说明 |
|---|---|---|---|
| Sleep | WFI/WFE（SLEEPDEEP=0） | 任意 IRQ/事件 | CPU 停，外设继续；唤醒无延时 |
| DeepSleep | 切 LSI 为 SYSCLK + WFI/WFE（SLEEPDEEP=0） | IRQ/事件 | 系统时钟降至 114kHz，CPU 停外设工作 |
| Stop | `PWR_CR.LPDS` + `SCB->SCR |= SLEEPDEEP` + WFI/WFE | EXTI（外部线/内部事件 8~11） | 全时钟停、HSI 关、SRAM/寄存器保留；唤醒后 HSI 自动为 SYSCLK |

进入/退出 Stop 模板：

```c
RCC->APB1ENR |= RCC_APB1ENR_PWREN;
// （可选）配置唤醒源：EXTI 线（见 04）或 AWU/Beeper/ADC AWD/USART/I2C 唤醒
SCB->SCR |= SCB_SCR_SLEEPDEEP_Msk;   // 深睡眠使能
PWR->CR |= PWR_CR_LPDS;              // 可选：低功耗调节器
__WFI();
// 唤醒后：SCB->SCR 清 SLEEPDEEP；系统时钟回到 HSI 32MHz（若之前改了时钟需重配）
```

- 唤醒源：任意 EXTI 线；EXTI8(ADC AWD)/9(USART)/10(I2C)/11(AWU)；Beeper 触发 ADC 预唤醒
- 选项字节 nRST_STOP=0 时进 Stop 会产生低功耗复位（RCC_CSR.LPWRRSTF）
- Stop 下 IWDG 仍工作（VDD 供电区）；LSI 受 LSI_LP_CTL 选项字节控制

## 2. AWU 自动唤醒定时器（基地址 0x4000_7800，时钟 APB1ENR.AWUEN）

| 偏移 | 寄存器 | 位 | 说明 |
|---|---|---|---|
| 0x000 | CR | RLR_WBUSY[31] AWU_RLR[22:1] AWU_CKSEL[0] | 重载值 22 位；CKSEL：0=114kHz LSI 1=GPIO 外部时钟 |
| 0x004 | SR | AWU_BUSY[0]（只读） | 1=AWU 计时中 |

- 进入 Stop 时自动加载 AWU_RLR 并开始向下计数，计满产生 AWUCNT_INT（=EXTI11）唤醒
- `AWU_RLR=0 或 1 时装载不发生且 AWU 不启动`
- RLR_WBUSY=1 时禁止再次写 AWU_RLR
- ⚠️ **二次 Stop 意外唤醒**：第一次 Stop 被其它事件唤醒后 AWU 仍在计时（延迟段），此时若再次 WFI/WFE 可能被残留 AWUCNT_INT 立即唤醒。
  解决：第二次 WFI/WFE 前读 `AWU_SR.AWU_BUSY`，为 1 则等其为 0，并清 EXTI PR11 的挂起（AWU_INT 通过 EXTI 模块访问清除）

配置模板：

```c
RCC->APB1ENR |= RCC_APB1ENR_AWUEN | RCC_APB1ENR_PWREN;
RCC->CSR |= RCC_CSR_LSION; while(!(RCC->CSR & RCC_CSR_LSIRDY));
AWU->CR = (awu_cycles << 1) | 0;      // 用 LSI：Awake 时间 = AWU_RLR/114000 s
// 中断：EXTI->IMR |= EXTI_IMR_IM11; EXTI->RTSR |= EXTI_RTSR_RT11; NVIC_EnableIRQ(EXTI11_IRQn);
// 或事件：EXTI->EMR |= EXTI_EMR_EM11;
SCB->SCR |= SCB_SCR_SLEEPDEEP_Msk; __WFI();
```

## 3. Beeper（基地址 0x4000_7C00，时钟 APB1ENR.BEEPEREN）

| 偏移 | 寄存器 | 位 | 说明 |
|---|---|---|---|
| 0x000 | CFGR | TRGO_PRE[4:3] BEEP_FREQ[2:1] BEEP_CKSEL[0] | 见下表 |
| 0x004 | CR | CR_WBUSY[31](只读) TRGO_EN[1] BEEP_EN[0] | 写前先确认 CR_WBUSY=0 |

- BEEP_FREQ[2:1] / TRGO_PRE[4:3] 编码（相对 114kHz 时钟源）：
  - 00 → 1kHz（128 分频） / 01 → 2kHz（64） / 10 → 4kHz（32） / 11 → 8kHz（16）
- BEEP_CKSEL：0=LSI 1=GPIO 外部输入时钟
- 输出引脚：BEEP（AF6）——PA0/PA1/PA2/PA3/PB4/PB5/PC3~7/PD1~6 均可，见 14-pinmap.md
- **TRGO 定时触发 ADC**：Stop 模式下 Beeper 持续工作，TRGO 频率 = 蜂鸣输出频率/1024（如 1kHz→≈0.98Hz），用于 ADC AWD 预唤醒采样（见 05-adc.md 第 6 节）

配置模板：

```c
RCC->APB1ENR |= RCC_APB1ENR_BEEPEREN;
RCC->CSR |= RCC_CSR_LSION; while(!(RCC->CSR & RCC_CSR_LSIRDY));
// 引脚配 AF6
BEEP->CFGR = (1U << 0) | (0 << 1);    // BEEP_CKSEL=LSI, 1kHz
BEEP->CR = BEEP_CR_EN;                // 开蜂鸣器（CR_WBUSY=1 期间写无效）
BEEP->CR |= BEEP_CR_TRGO;             // 开 TRGO（给 ADC 预唤醒）
```

## 4. 低功耗调试支持

- `DBGMCU_CR.DBGM_STOP[1]`：Stop 模式保持 HCLK/FCLK（内部 RC 保持）以便调试；唤醒后时钟配置同复位
- `DBGMCU_APB1_FZ`：DBG_TIM1/2/6_STOP、DBG_IWDG_STOP、DBG_WWDG_STOP、DBG_I2C1_SMBUS_TIMEOUT 冻结
