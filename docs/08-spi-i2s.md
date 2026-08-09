# 08 SPI / I2S

> 依据：用户手册 V1.5 第 20 章。基地址 `0x4001_3000`（APB2），中断 = SPI1_IRQn(25)。

## 1. 特性

- SPI：4~16 位帧、主/从、全双工/半双工/单工（RXONLY/BIDIMODE）、最高 16Mbps（fPCLK/2）
- 32 位 TXFIFO/RXFIFO（8 位帧时 TX 最多 3 帧、RX 4 帧）；数据打包（≤8bit 时 16 位访问打包 2 字节）
- NSS 硬件/软件管理、NSS 脉冲模式、TI 模式、硬件 CRC（8/16 位）
- I2S：Philips/MSB 对齐/LSB 对齐/PCM 标准；主/从、收发；16/24/32 位数据；MCK 输出
- **I2S 时钟 = SYSCLK 直驱**（不受 PCLK 影响）；SPI 时钟 = PCLK

## 2. 寄存器速查（SPIx）

| 偏移 | 寄存器 | 复位值 | 关键位 |
|---|---|---|---|
| 0x00 | CR1 | 0x0000 | BIDIMODE[15] BIDIOE[14] CRCEN[13] CRCNEXT[12] CRCL[11] RXONLY[10] SSM[9] SSI[8] LSBFIRST[7] SPE[6] BR[5:3] MSTR[2] CPOL[1] CPHA[0] |
| 0x04 | CR2 | 0x0000 | FRXTH[12] DS[11:8] TXEIE[7] RXNEIE[6] ERRIE[5] FRF[4] NSSP[3] SSOE[2] |
| 0x08 | SR | 0x0002 | FTLVL[12:11] FRLVL[10:9] FRE[8] BSY[7] OVR[6] MODF[5] CRCERR[4] UDR[3] CHSIDE[2] TXE[1] RXNE[0] |
| 0x0C | DR | 0x0000 | DR[15:0]（读=RXFIFO，写=TXFIFO） |
| 0x10 | CRCPR | 0x0007 | CRCPOLY[15:0] |
| 0x14 | RXCRCR | 0 | RXCRC[15:0] |
| 0x18 | TXCRCR | 0 | TXCRC[15:0] |
| 0x1C | I2SCFGR | 0x0000 | I2SMOD[11] I2SE[10] I2SCFG[9:8] PCMSYNC[7] I2SSTD[5:4] CKPOL[3] DATLEN[2:1] CHLEN[0] |
| 0x20 | I2SPR | 0x0002 | MCKOE[9] ODD[8] I2SDIV[7:0]（不能为 0/1） |

## 3. SPI 配置与收发

### 3.1 主模式（PD3=SCK、PD4=MOSI、PD6=MISO 或 PA2/PC5/PD3 等，全部 AF2）

```c
RCC->APB2ENR |= RCC_APB2ENR_SPI1EN;
RCC->AHBENR  |= RCC_AHBENR_GPIODEN;
// 引脚配 AF2（见 14-pinmap.md），SCK/MOSI 复用输出，MISO 复用输入
GPIOD->AFRL = (GPIOD->AFRL & ~(GPIO_AFRL_AFRL3|GPIO_AFRL_AFRL4|GPIO_AFRL_AFRL6))
            | (2U<<12) | (2U<<16) | (2U<<24);   // PD3/PD4/PD6 = AF2
GPIOD->MODER |= GPIO_MODER_MODER3_1|GPIO_MODER_MODER4_1|GPIO_MODER_MODER6_1;

SPI1->CR1 = SPI_CR1_MSTR | SPI_CR1_SPE            // 主模式 + 使能
          | SPI_CR1_BR_0;                          // 分频 PCLK/4 = 8MHz
SPI1->CR1 &= ~(SPI_CR1_CPOL | SPI_CR1_CPHA);       // 模式0
SPI1->CR2 = (0x7U << 8);                           // DS=8 位
SPI1->CR2 |= SPI_CR2_FRXTH;                        // 8 位访问阈值（读 8 位必须置 FRXTH=1）

// 收发一字节
SPI1->DR = tx;
while (!(SPI1->SR & SPI_SR_TXE));                  // 等发送缓冲空
while (!(SPI1->SR & SPI_SR_RXNE));                 // 等接收
uint8_t rx = SPI1->DR;
```

### 3.2 从模式

```c
SPI1->CR1 = SPI_CR1_SPE;            // MSTR=0 → 从模式
SPI1->CR2 = (0x7U << 8) | SPI_CR2_FRXTH;
// NSS 管理：硬件（SSOE=0 输入）或软件（SSM=1+SSI=1 高电平）
SPI1->CR1 |= SPI_CR1_SSM | SPI_CR1_SSI;   // 软件 NSS=高
```

### 3.3 NSS 硬件输出 / 脉冲 / TI / 单工 / CRC

```c
SPI1->CR2 |= SPI_CR2_SSOE;              // 主模式 NSS 硬件输出（单主时）
SPI1->CR2 |= SPI_CR2_NSSP;              // NSS 脉冲模式（需 CPHA=0 且非 TI 模式）
SPI1->CR2 |= SPI_CR2_FRF;               // TI 模式（NSSP 必须为 0）
SPI1->CR1 |= SPI_CR1_RXONLY;            // 只收（2 线单工）
SPI1->CR1 |= SPI_CR1_BIDIMODE | SPI_CR1_BIDIOE;  // 半双工输出（BIDIOE=0 则只收）
SPI1->CR1 |= SPI_CR1_CRCEN;             // CRC 使能（空闲 SCK 时配 CRCL）
SPI1->CRCPR = poly;                     // 多项式
```

## 4. I2S 配置（主发送，Philips 标准，16 位）

```c
// 引脚：PA2/PC5/PD3 = I2S_CK、PD4/PC6/PD2 = I2S_SD、PA3/PD7 = I2S_WS、PB4/PC4/PC7/PD6 = I2S_MCK（全 AF2）
SPI1->I2SCFGR &= ~SPI_I2SCFGR_I2SE;                       // 先关
SPI1->I2SPR  = (0 << 9) | (0 << 8) | (8 << 0);            // MCKOE=0, ODD=0, I2SDIV=8
SPI1->I2SCFGR = SPI_I2SCFGR_I2SMOD                       // I2S 模式
              | SPI_I2SCFGR_I2SCFG_0 | SPI_I2SCFGR_I2SCFG_1   // I2SCFG=10 主发送
              | SPI_I2SCFGR_I2SSTD_0                     // 默认 Philips (I2SSTD=00)
              | SPI_I2SCFGR_CHLEN;                        // 声道 32 位（16bit 数据扩展）
SPI1->I2SCFGR |= SPI_I2SCFGR_I2SE;                        // 使能
// 发送：SPI1->DR = 左声道数据; 等 TXE; 写右声道; CHSIDE 指示声道
```

- I2S 时钟公式：采样率 fs = I2SxCLK / [(2×I2SDIV+ODD)×8×2×CHLEN...]，具体按手册 20.7.5 时钟发生器
- 关闭 I2S 需等 TXE=1 且 BSY=0（或按数据/声道配置的特殊序列）

## 5. 状态标志与错误

- TXE=1：TXFIFO ≤ 1/2 容量可写；RXNE=1：RXFIFO ≥ 阈值（FRXTH=0 半满 16 位 / =1 四分之一 8 位）
- BSY：忙标志（主模式单工接收时恒 0）；**建议用 TXE/RXNE 而非 BSY 处理数据**
- 错误：OVR（RXFIFO 满再收，丢新数据）、MODF（主模式 NSS 拉低 → SPE/MSTR 自动清 0）、CRCERR、FRE（TI 从模式 NSS 异常）、UDR（I2S 欠载）
- OVR 清除：读 SR 再读 DR；MODF：MODF=1 时读/写 SR，再写 CR1（期间 NSS 拉高）
- **禁用 SPI 标准序列**（全双工/只发）：等 RXNE=1（收最后数据）→ 等 TXE=1 → 等 BSY=0 → SPE=0 → 读数据

## 6. 注意事项

- 8 位帧 + 8 位访问必须 `FRXTH=1`，否则 RXNE 阈值错导致丢数据；读访问宽度必须与阈值一致
- 数据打包：≤8bit 帧做 16 位读写自动打包 2 字节（先低字节后高字节）
- 使能从机前 SCK 必须稳定为所选极性的空闲电平；从机须预先把待发数据写入 DR/TXFIFO
- 主器件只收模式（RXONLY=1）使能后立即开始输出时钟
- 片选 CS 常用 GPIO 手动控制（如开发板 PD7=SPI_CS）；用硬件 NSS 则配 SSOE
- SPI 主模式写 DR 与 BSY 置位间有 2 个 APB 周期延迟
