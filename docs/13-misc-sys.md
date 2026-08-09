# 13 其他外设：SYSCFG / CRC / UID / DBGMCU

> 依据：用户手册 V1.5 第 4、7、22、23 章。

## 1. SYSCFG（基地址 0x4001_0000，APB2，时钟 APB2ENR.SYSCFGEN）

| 偏移 | 寄存器 | 复位值 | 位 |
|---|---|---|---|
| 0x00 | CFGR1 | 0 | LOCKUP_LOCK[31]（1=Cortex-M0 LOCKUP 接到 TIM1 Break） MEM_MODE[1:0]（x0=主 Flash 映射 0x0000_0000；11=SRAM 映射） |
| 0x08 | EXTICR1 | 0 | EXTI0[3:0]~EXTI3[3:0]：x000=PAx x001=PBx x010=PCx x011=PDx |
| 0x0C | EXTICR2 | 0 | EXTI4[3:0]~EXTI7[3:0]：同上 |

- 用途：SRAM 启动重映射（IAP）、EXTI 端口选择、LOCKUP→TIM1 刹车联动
- 使用 EXTI 时必须开 SYSCFGEN（手册特别强调）

## 2. CRC（基地址 0x4002_3000，AHB，时钟 AHBENR.CRCEN）

| 偏移 | 寄存器 | 复位值 | 说明 |
|---|---|---|---|
| 0x00 | DR | 0xFFFF_FFFF | 写=输入数据；读=CRC 结果 |
| 0x04 | IDR | 0 | 8 位通用临时存储（不受 RESET 影响） |
| 0x08 | CR | 0 | REV_OUT[7] REV_IN[6:5]（00 无 01 字节 10 半字 11 字翻转） RESET[0]（软复位并载入 INIT） |
| 0x10 | INIT | 0xFFFF_FFFF | 初值（写 INIT 自动初始化 DR） |

- 多项式：CRC-32 = 0x4C11DB7（以太网）；8/16/32 位数据均可；32 位计算 4 个 HCLK
- 用法：`CRC->CR |= CRC_CR_RESET;`（或写 INIT）→ 依次写数据 → 读 DR 得结果

## 3. UID 唯一设备 ID（基地址 0x1FFF_F838，64 位）

- U_ID0 @ 0x1FFF_F838（低 32 位）、U_ID1 @ 0x1FFF_F83C（高 32 位）
- 出厂编程不可改；可作序列号/加密密钥/防盗用
- 读取：`*(volatile uint32_t*)0x1FFFF838` 与 `...0x1FFFF83C`

## 4. DBGMCU（基地址 0x4001_5800，时钟 APB2ENR.DBGMCUEN）

| 偏移 | 寄存器 | 复位值 | 位 |
|---|---|---|---|
| 0x000 | IDCODE | 0x1000_0003 | REV_ID[31:16]（航顺序列号，HK32F030Mx4=0x1000） DEV_ID[11:0]（=0x003） |
| 0x004 | CR | 0（POR） | DBG_STOP[1]：1=Stop 保持 HCLK/FCLK 供调试 |
| 0x008 | APB1_FZ | 0（POR） | DBG_I2C1_SMBUS_TIMEOUT[21] DBG_IWDG_STOP[12] DBG_WWDG_STOP[11] DBG_TIM6_STOP[4] DBG_TIM2_STOP[1] DBG_TIM1_STOP[0]（1=内核停止时冻结外设计数器） |

- 调试支持：SW-DP（SWCLK=PB5、SWDIO=PD5）、BPU 断点、DWT 数据观察点
- 低功耗调试：进 Stop 前置 DBG_STOP=1 保持时钟；唤醒后时钟配置同复位需重配
- 器件识别：读 `DBGMCU->IDCODE & 0xFFF` == 0x003

## 5. 常用寄存器级速查补充

- 软件复位：`SCB->AIRCR = 0x05FA0000 | SCB_AIRCR_SYSRESETREQ_Msk`（见 core_cm0.h）
- WFE 唤醒：`SCB->SCR |= SCB_SCR_SEVONPEND_Msk`（见 04-nvic-exti.md）
- SysTick：`SysTick->LOAD=4000; SysTick->VAL=0; SysTick->CTRL=...`（HCLK/8=4MHz → 1ms）
