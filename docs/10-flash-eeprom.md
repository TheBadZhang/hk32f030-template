# 10 Flash / EEPROM / 选项字节

> 依据：用户手册 V1.5 第 3 章。寄存器基地址 `0x4002_2000`（AHB，FLASH_R_BASE）。

## 1. 结构

- 主 Flash：16KB = 128 页 × 128B（Page0: 0x0800_0000；写半字/字节，读 32 位）
- EEPROM：448B @ `0x0C00_0000`~`0x0C00_01BF`（按字节擦/写，编程 30µs/擦除 4ms 典型）
- 选项字节：24B @ `0x1FFF_F800`~`0x1FFF_F817`；系统区 40B @ `0x1FFF_F818`~`0x1FFF_F83F`（出厂不可改）
- 寿命 10 万次擦除、数据保存 10 年@85℃
- ⚠️ **HK32F030M Flash 擦除后为随机值（非 0xFF）**
- Flash 操作要求 HSI 开启；操作期间不能取指/访问 Flash（中断被挂起）

## 2. Flash 等待周期（FLASH_ACR.LATENCY[2:0]，偏移 0x00）

| VDD | HCLK ≤16MHz | 16<HCLK≤24MHz | 24<HCLK≤32MHz | 24<HCLK≤48MHz |
|---|---|---|---|---|
| 1.8~2.4V | 0 | 1 | 1 | - |
| 2.4~3.6V | 0 | 0 | 1 | 1 |

## 3. 寄存器速查（FLASH_R_BASE=0x4002_2000）

| 偏移 | 寄存器 | 复位值 | 关键位 |
|---|---|---|---|
| 0x00 | ACR | 0 | LATENCY[2:0] |
| 0x04 | KEYR | X（只写） | 解锁关键字 |
| 0x08 | OPTKEYR | X（只写） | 选项字节解锁关键字 |
| 0x0C | SR | 0 | EOP[5]（操作完成，写1清） WRPRTERR[4] BSY[0] |
| 0x10 | CR | 0x80 | EOPIE[12] ERRIE[10] OPTWRE[9] LOCK[7] STRT[6] OPTER[5] OPTPG[4] MER[2] PER[1] PG[0] |
| 0x14 | AR | 0 | FAR[31:0] 目标地址（BSY=1 时禁写） |
| 0x1C | OBR | X | DATA1[31:24] DATA0[23:16] nRST_STOP[9] WDG_SW[8] RDPRT[2:1] OPTERR[0] |
| 0x20 | WRPR | X | WRP[31:0]（读保护状态镜像） |
| 0x70 | ECR | 0 | EEPROM_BPG[2]（EEPROM 字节编程） EEPROM_ER[1]（EEPROM 字节擦除） BPG[0]（Flash 字节编程） |
| 0x74 | INT_VEC_OFFSET | 0x4 | INT_VEC_OFFSET[13:0] IVT 重映射偏移（低 2 位必须 0） |

## 4. 关键序列

### 4.1 解锁（所有写/擦除前）

```c
FLASH->KEYR = 0x45670123;    // KEY1
FLASH->KEYR = 0xCDEF89AB;    // KEY2（顺序错误 → 锁死直到复位；写错触发 HardFault）
// 检查 LOCK 位已清（FLASH->CR & FLASH_CR_LOCK）
```

### 4.2 页擦除

```c
while (FLASH->SR & FLASH_SR_BSY);         // 1. 等空闲
FLASH->CR |= FLASH_CR_PER;                // 2. 页擦除选择
FLASH->AR  = 0x08000000 + page*128;       // 3. 页地址
FLASH->CR |= FLASH_CR_STRT;               // 4. 启动
FLASH->CR &= ~FLASH_CR_PER;               // 5. 恢复
while (FLASH->SR & FLASH_SR_BSY);         // 6. 等完成
if (FLASH->SR & FLASH_SR_EOP) FLASH->SR = FLASH_SR_EOP;   // 7. 清 EOP
```

### 4.3 整片擦除

```c
while (FLASH->SR & FLASH_SR_BSY);
FLASH->CR |= FLASH_CR_MER;                // 整片擦除
FLASH->CR |= FLASH_CR_STRT;
FLASH->CR &= ~FLASH_CR_MER;
while (FLASH->SR & FLASH_SR_BSY);
if (FLASH->SR & FLASH_SR_EOP) FLASH->SR = FLASH_SR_EOP;
```

### 4.4 半字编程（主 Flash 一次 16 位）

```c
while (FLASH->SR & FLASH_SR_BSY);
FLASH->CR |= FLASH_CR_PG;                 // 半字写使能
*(volatile uint16_t *)0x08000000 = 0x1234; // 写半字（写 8 位/32 位 → HardFault！）
FLASH->CR &= ~FLASH_CR_PG;
while (FLASH->SR & FLASH_SR_BSY);
if (FLASH->SR & FLASH_SR_EOP) FLASH->SR = FLASH_SR_EOP;
// 写保护区域 → WRPRTERR
```

### 4.5 EEPROM 字节擦除/编程（0x0C00_0000 起）

```c
// 擦除一字节
while (FLASH->SR & FLASH_SR_BSY);
FLASH->ECR |= FLASH_ECR_EEPROM_ER;
FLASH->AR = 0x0C000000 + addr;            // 地址必须在 EEPROM 范围内
FLASH->CR |= FLASH_CR_STRT;
while (FLASH->SR & FLASH_SR_BSY);
FLASH->ECR &= ~FLASH_ECR_EEPROM_ER;

// 编程一字节
while (FLASH->SR & FLASH_SR_BSY);
FLASH->ECR |= FLASH_ECR_EEPROM_BPG;
*(volatile uint8_t *)(0x0C000000 + addr) = data;
while (FLASH->SR & FLASH_SR_BSY);
FLASH->ECR &= ~FLASH_ECR_EEPROM_BPG;
```

### 4.6 选项字节解锁 + 编程（半字） / 擦除（字节）

```c
// 解锁选项字节（需先解锁 Flash）
FLASH->OPTKEYR = 0x45670123;
FLASH->OPTKEYR = 0xCDEF89AB;              // 成功后 CR.OPTWRE=1
// 编程：CR.OPTPG=1 → 写半字到目标地址 → 等 BSY → OPTPG=0
// 擦除：CR.OPTER=1 → AR=目标地址 → STRT=1 → 等 BSY → OPTER=0
// 完成后建议重新上电（选项字节在复位时装载）
```

## 5. 选项字节结构（0x1FFF_F800 起，24 字节 = 12 个半字）

| 地址 | [31:24] | [23:16] | [15:8] | [7:0] |
|---|---|---|---|---|
| 0x1FFF_F800 | nUSER | USER | nRDP | RDP |
| 0x1FFF_F804 | nDATA1 | DATA1 | nDATA0 | DATA0 |
| 0x1FFF_F808 | nWRP1 | WRP1 | nWRP0 | WRP0 |
| 0x1FFF_F80C | nWRP3 | WRP3 | nWRP2 | WRP2 |
| 0x1FFF_F810 | IWDG_INI_KEY[15:0] | 保留 | IWDG_RL_IV[11:0] |
| 0x1FFF_F814 | DBG_CLK_CTL[15:0] | LSI_LP_CTL[15:0] |

- **USER**（OBR[9:8]）：bit17=nRST_STOP（0=进 Stop 复位）、bit16=WDG_SW（0=硬件看门狗 1=软件）
- **RDP**：0xAA=Level0（无保护）/ 其它=Level1（默认，调试口禁读主 Flash）/ 0xCC=Level2（不可恢复，禁调试）
- **WRP0~3**：每 bit 保护 4 页（WRP0=页0~31、WRP1=页32~63、WRP2=页64~95、WRP3=页96~127）；0=保护 1=不保护
- **IWDG_INI_KEY=0x5B1E** 时 IWDG_RL_IV（IWDG 初始重载值）生效——**注意：值太小且未喂狗会导致芯片无法烧录！**
- **DBG_CLK_CTL=0x12DE** 时关闭内部调试时钟（SWD 无法访问 MCU！）
- **LSI_LP_CTL=0x369C**：使能 IWDG 后进 Stop 可按 LSION 关 LSI（否则 Stop 会被 IWDG 周期唤醒）
- 选项字更新需复位生效；nX=按位取反，装载时校验不一致 → OPTERR=1 并强制 0xFF
- RDP 从 Level1 回 Level0 会触发**整片擦除**

## 6. IVT 重映射（IAP）

- 偏移 0x74：`INT_VEC_OFFSET[13:0]`（最低 2 位为 0，最小 4）
- 设 Y：CPU 访问 0x0800_0000~0x0800_00FF ↔ 实际 (0x0800_0000+Y)~(0x0800_00FF+Y)
- Y≥0x100 后物理 0x0800_0000~0x0800_00FF 不可访问；Boot 调用的函数须放 0x0800_00FF 之后
- 也可用 SYSCFG_CFGR1.MEM_MODE=11 把 SRAM 映射到 0x0000_0000（IVT 拷到 SRAM）

## 7. 读保护（RDP）级别速查

| 级别 | RDP 值 | 调试口访问主 Flash | 备注 |
|---|---|---|---|
| Level0 | 0xAA | 允许 | 出厂默认应写入 0xAA |
| Level1 | 其它（默认） | 禁止（读触发 HardFault） | 用户代码内可正常读写 |
| Level2 | 0xCC | 调试口全禁 | 不可逆！ |

## 8. 注意事项

- 所有操作先等 `BSY=0`；`STRT` 只在 BSY=0 时自动清 0
- 主 Flash 写只能**半字**（写其他宽度 HardFault）；EEPROM 才能字节
- 擦除后为随机值，校验时勿假设 0xFF
- Flash 操作期间 HSI 必须开着；FLITFCLK 必须 2~6MHz（见 02-clock-reset.md）
- `SR.WRPRTERR`：写保护区域操作报错；`SR.EOP` 成功完成标志（写 1 清）
- 选项字节操作全程可在线完成；改 RDP 到 0xAA 会整片擦除（用于量产解锁注意备份）
