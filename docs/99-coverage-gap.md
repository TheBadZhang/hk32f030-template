# 99 手册功能 vs SDK 覆盖差异分析（查漏补缺报告）

> 分析对象：官方《HK32F030M 用户手册 V1.5》全部外设功能 vs 本 SDK（`sdk/hklib` 驱动 + `sdk/cmsis/device/include/hk32f030m.h` + `examples/01~29`）。
> 结论先行：**hklib 驱动层覆盖较全（约 380 个 API），但 ① 头文件缺 3 处位定义；② 缺 IOMUX 驱动；③ 约 15 项手册功能无例程示范；④ TIM 驱动缺死区/刹车封装。**

---

## A. 头文件 `hk32f030m.h` 缺失的位定义（必须自行补充，否则位操作编译报错）

### A1. `TIM1_CR1.CC4_ADC_SEL`（bit31）
手册 12.3.1 定义：ADC 的 CC4 触发源选择（0=端口 CH4 信号；1=内部 OC4REF）。头文件**没有**该位宏。

```c
/* 补丁：加在 hk32f030m.h 的 TIM_CR1 位定义区 */
#define TIM_CR1_CC4_ADC_SEL_Pos   (31U)
#define TIM_CR1_CC4_ADC_SEL_Msk   (0x1U << TIM_CR1_CC4_ADC_SEL_Pos)
#define TIM_CR1_CC4_ADC_SEL       TIM_CR1_CC4_ADC_SEL_Msk
```

### A2. IOMUX 全部位宏（5 个寄存器）
`GPIOMUX_TypeDef` 结构体存在（PIN_FUNC_SEL/PKG_PIN_SEL/NRST_PIN_KEY/NRST_PA0_SEL/TIM2_CH0_IN_SEL），
但**没有任何位定义宏**（`Select-String 'PIN_FUNC_SEL_|PKG_PIN_SEL_|...'` 结果为 0）。

```c
/* 补丁（依据手册 9.2 节，基地址 0x4001_7C00） */
/* PIN_FUNC_SEL 0x000 */
#define GPIOMUX_PIN_FUNC_SEL_PC3_TIM1_SEL_Pos  (0U)
#define GPIOMUX_PIN_FUNC_SEL_PC3_TIM1_SEL_Msk  (0x1U << 0U)
#define GPIOMUX_PIN_FUNC_SEL_PC3_TIM1_SEL      GPIOMUX_PIN_FUNC_SEL_PC3_TIM1_SEL_Msk
#define GPIOMUX_PIN_FUNC_SEL_PC4_TIM1_SEL_Pos  (1U)
#define GPIOMUX_PIN_FUNC_SEL_PC4_TIM1_SEL_Msk  (0x1U << 1U)
#define GPIOMUX_PIN_FUNC_SEL_PC4_TIM1_SEL      GPIOMUX_PIN_FUNC_SEL_PC4_TIM1_SEL_Msk
#define GPIOMUX_PIN_FUNC_SEL_PB5_I2C1_SEL_Pos  (2U)
#define GPIOMUX_PIN_FUNC_SEL_PB5_I2C1_SEL_Msk  (0x1U << 2U)
#define GPIOMUX_PIN_FUNC_SEL_PB5_I2C1_SEL      GPIOMUX_PIN_FUNC_SEL_PB5_I2C1_SEL_Msk
/* PKG_PIN_SEL 0x004：NRSTPA0_PIN_SEL[0] PB5_PIN_SEL[2:1] PC4_PIN_SEL[4:3] PD5_PIN_SEL[6:5] PD6_PIN_SEL[8:7] */
#define GPIOMUX_PKG_PIN_SEL_NRSTPA0_PIN_SEL    (0x1U << 0U)
#define GPIOMUX_PKG_PIN_SEL_PB5_PIN_SEL        (0x3U << 1U)
#define GPIOMUX_PKG_PIN_SEL_PC4_PIN_SEL        (0x3U << 3U)
#define GPIOMUX_PKG_PIN_SEL_PD5_PIN_SEL        (0x3U << 5U)
#define GPIOMUX_PKG_PIN_SEL_PD6_PIN_SEL        (0x3U << 7U)
/* NRST_PIN_KEY 0x008：KEY=0x5AE1 */
#define GPIOMUX_NRST_PIN_KEY                    (0xFFFFU)
/* NRST_PA0_SEL 0x00C */
#define GPIOMUX_NRST_PA0_SEL                    (0x1U)
/* TIM2_CH0_IN_SEL 0x010 */
#define GPIOMUX_TIM2_CH0_IN_SEL                 (0x3U)
```

### A3. AWU 全部位宏
`AWU_TypeDef` 结构体存在（CR/SR），但**没有位宏**（`Select-String 'AWU_CR_|AWU_SR_'` 结果为 0）。

```c
/* 补丁（依据手册 15.1 节） */
#define AWU_CR_AWU_CKSEL_Pos  (0U)
#define AWU_CR_AWU_CKSEL      (0x1U << 0U)
#define AWU_CR_AWU_RLR_Pos    (1U)
#define AWU_CR_AWU_RLR_Msk    (0x3FFFFFU << 1U)   /* [22:1] */
#define AWU_CR_AWU_RLR        AWU_CR_AWU_RLR_Msk
#define AWU_CR_RLR_WBUSY_Pos  (31U)
#define AWU_CR_RLR_WBUSY      (0x1U << 31U)
#define AWU_SR_AWU_BUSY_Pos   (0U)
#define AWU_SR_AWU_BUSY       (0x1U << 0U)
```

### A4. 命名不一致提醒（不是缺失，但易踩）
- PWR 参考电压选择寄存器：手册叫 `PWR_VREF_SEL`（偏移 0x68），头文件结构体字段为 `VREF_SEL`，位宏前缀却是 `PWR_WUP_LDO_CFG_VTEST_SEL`（存在，可用）
- RCC_CFGR4 位宏前缀为 `RCC_RCC_CFGR4_*`（双 RCC，照抄即可）
- BEEP 位宏前缀为 `BEEP_CFGR_CKSEL/FREQ/PRE` 与 `BEEP_CR_*`（存在 ✓）
- ADC_CR2 位宏：`ADC_CR2_SDIF`、`ADC_CR2_WAKE_EN`（存在 ✓）

---

## B. 驱动层缺口（手册有功能，hklib 无对应 API 或需直接写寄存器）

| 功能（手册章节） | hklib 状态 | 建议 |
|---|---|---|
| **IOMUX 引脚复用**（第 9 章） | ❌ 无驱动 | 自行操作 `GPIOMUX` 寄存器（补丁 A2）；已写入 `03-gpio-iomux.md` |
| **TIM1 死区 DTG / 刹车 BKE/BKP / 锁定 LOCK**（12.3.18） | ✅ `TIM_BDTRConfig()`/`TIM_BDTRStructInit()` | 例程 17 已示范互补+死区+刹车 |
| **TIM1 互补输出/极性** | ✅ `TIM_OCxInit/OCxNPolarityConfig/CCxNCmd` | - |
| **TIM1 CC4_ADC_SEL**（12.3.1） | ❌ 无 | 直接写 `TIM1->CR1` bit31（补丁 A1） |
| **Flash IVT 重映射 INT_VEC_OFFSET**（3.5.10） | ❌ 无 | 直接写 `FLASH->INT_VEC_OFFSET`（模板见 `10-flash-eeprom.md` §6） |
| **Flash 字节编程 BPG**（3.5.9） | ✅ `FLASH_ProgramByte()`（经 ECR.BPG） | - |
| **EEPROM 擦/写**（3.4） | ✅ `EEPROM_EraseByte()/EEPROM_ProgramByte()` | - |
| **ADC 差分模式**（11.9.11 SDIF） | ✅ `ADC_Diff_Func()` | - |
| **ADC VREFINT**（11.9.10） | ✅ `ADC_VrefintCmd()` | - |
| **ADC AWD Stop 唤醒**（11.9.11 WAKE_EN） | ✅ `ADC_AWDWakeup_Cmd()` | - |
| **I2C SMBus/PEC/超时**（18.2.10~13） | ✅ `I2C_CalculatePEC/SMBusAlertCmd/TimeoutAConfig...` | - |
| **USART LIN/IrDA/智能卡/自动波特率/半双工/Modbus**（19.4） | ✅ 均有对应 API | - |
| **SPI TI 模式/NSS 脉冲/CRC**（20.4.12~14） | ✅ `SPI_TIModeCmd/NSSPulseModeCmd/CalculateCRC` | - |
| **I2S**（20.7） | ✅ `I2S_Init/Cmd` | - |
| **AWU**（15 章） | ✅ `AWU_CLKConfig/TimerCounterAndStart/GetFlagStatus` | - |
| **Beeper TRGO**（21 章） | ✅ `BEEP_SetTRGOPrescaler/TRGOCmd` | - |
| **UID**（22 章） | ✅ `Sys_GetDevice64BitUID()` | - |
| **DBGMCU**（23 章） | ✅ 4 个 API | - |

> 结论：除 **IOMUX 驱动缺失**与 **TIM1 BDTR/刹车无封装** 外，hklib 对手册功能覆盖良好。

---

## C. 例程缺口（手册有功能、SDK examples 无示范）

| 手册功能 | SDK 例程 | 说明 |
|---|---|---|
| **内部 EEPROM**（448B） | ✅ 30（internal_eeprom） | 擦除/编程/回读校验（`EEPROM_EraseByte/ProgramByte`） |
| **UID 读取** | ✅ 30（internal_eeprom） | `Sys_GetDevice64BitUID()` 打印 64 位 UID |
| **Beeper（含 TRGO 触发 ADC）** | ❌ 无（23 只演示 AWU） | 驱动已备，缺例程 |
| **CRC** | ❌ 无 | 驱动已备（`hk32f030m_crc.c`） |
| **TIM2 定时/捕获/PWM** | ❌ 无（15=TIM6、16=TIM1） | 驱动已备 |
| **TIM1 互补 PWM + 死区 + 刹车** | ✅ 17（CH1/CH1N/死区/BKIN 刹车） | - |
| **编码器接口模式** | ❌ 无 | `TIM_EncoderInterfaceConfig()` 已备 |
| **PWM 输入模式** | ❌ 无 | `TIM_PWMIConfig()` 已备 |
| **ADC 差分输入** | ❌ 无 | `ADC_Diff_Func()` 已备 |
| **ADC 扫描+中断/多通道** | ✅ 14（adc_multi） | - |
| **ADC AWD 看门狗** | ❌ 无 | 驱动已备 |
| **ADC Stop 模式 Beeper 定时采样唤醒** | ❌ 无 | 需 Beeper TRGO + AWD_WAKE 组合 |
| **I2C 从模式 / SMBus / PEC** | ❌ 10/11 仅主模式写读 | 驱动已备 |
| **I2C/USART Stop 唤醒**（地址匹配） | ❌ 22/23 仅 EXTI/AWU 唤醒 | `I2C_StopModeCmd`/`USART_STOPModeCmd` 已备 |
| **USART LIN / IrDA / 智能卡 / 自动波特率 / 半双工** | ❌ 02/08/09 仅基础收发 | 驱动已备 |
| **USART Modbus 字符匹配 / 超时** | ❌ 无 | `USART_AddressDetectionConfig` 已备 |
| **SPI 只收/半双工/TI 模式/NSS 脉冲/CRC** | ❌ 12/27 仅全双工基础 | 驱动已备 |
| **IAP（IVT 重映射）** | ❌ 无 | `FLASH->INT_VEC_OFFSET` 直写 |
| **选项字节编程（RDP/WRP/USER/IWDG_RL_IV）** | ✅ 26（flash_protect）覆盖 RDP/WRP | 其余（IWDG_RL_IV、LSI_LP_CTL、DBG_CLK_CTL）未演示 |
| **WWDG EWI 提前唤醒中断** | ❌ 20 仅基础复位 | - |
| **IOMUX（SON8/TSSOP16）** | ❌ 无（开发板是 TSSOP20 用不到） | - |
| **SysTick 中断** | ✅ 06 | - |
| **MCO 输出** | ✅ 04 | - |
| **EXTI 事件唤醒 WFE** | ⚠️ 05 演示中断，WFE 事件模式未单列 | - |
| **SWD 调试 / DBGMCU 冻结定时器** | ❌ 无 | 驱动已备 |

---

## D. 与官方参考库的差异提示（移植注意）

1. 官方参考例程（`2、参考例程`目录）仅到 26；本 SDK 额外移植了 27(max7219)/28(i2s)/29(adc_polling)/30(内部EEPROM+UID)
2. 例程公共 BSP 差异：`bsp_usart.c` 有 6 种变体、`bsp_led.c` 2 种缩进版、`hk32f030m_it.c` 每例程不同——本 SDK 已按例程各放各目录，勿跨例程混用
3. 官方 `08_usart_queue` 用 `__align(4)`（Keil），GCC 下用 `__ALIGN_END`（已处理）

---

## E. 建议新增的例程（按价值排序）

> 已实现：~~30_internal_eeprom~~（内部 448B EEPROM 擦/写/读 + UID 打印，2026-08 新增）

1. **31_tim1_complementary_pwm**：互补输出 + 死区 + 刹车（电机驱动基础）
2. **32_beeper_adc_wakeup**：Stop + Beeper TRGO + ADC AWD 定时采样唤醒（低功耗卖点）
3. **33_i2c_slave**：I2C 从模式应答（配合主机测试）
4. **34_encoder_mode**：TIM2 编码器接口测速/测位置
5. **35_iap**：Bootloader + APP（INT_VEC_OFFSET + 跳转）
