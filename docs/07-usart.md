# 07 USART1（通用同步异步收发器）

> 依据：用户手册 V1.5 第 19 章。基地址 `0x4001_3800`（APB2），中断 = USART1_IRQn(27，与 EXTI9 共用)。
> ⚠️ **HK32F030M 数据寄存器是 `RDR`/`TDR`，不是 `DR`！**（头文件已按此定义）

## 1. 特性与实现

- 全双工异步 NRZ；7/8/9 位字长（M[1:0]=10/00/01）；1/1.5/2 停止位
- 16 或 8 倍过采样（OVER8），最高波特率 = USART 时钟/8
- 同步模式（CK 输出）、单线半双工、多机通信（静默模式）、Modbus（字符匹配 CMF）
- LIN 主/从、IrDA SIR、智能卡、**自动波特率检测**、TX/RX 引脚互换（SWAP）、TX/RX 极性反转
- **从 Stop 模式唤醒**（时钟源必须为 HSI）
- 不支持 DMA、不支持 RS232 硬件流控（CTS/RTS 位存在但表注"不支持"）、RS485 DE 驱动使能
- 时钟源：`RCC_CFGR3.USART1SW[1:0]`：00=PCLK 01=SYSCLK 11=HSI（USARTHSIPRE 分频）

## 2. 波特率

- 16 倍过采样（OVER8=0）：`baud = fCK / USARTDIV`，`BRR = USARTDIV`
- 8 倍过采样（OVER8=1）：`baud = 2×fCK / USARTDIV`，`BRR[15:4]=USARTDIV[15:4]`、`BRR[2:0]=USARTDIV[3:0]>>1`、**BRR[3]=0**
- USARTDIV 必须 ≥ 0x10；常用值（fCK=32MHz 16 倍过采样）：9600→0x0D05、115200→0x0116、460800→0x045、921600→0x23、2M→0x10；4Mbps 需 8 倍过采样
- 通信中禁止修改 BRR

## 3. 寄存器速查

| 偏移 | 寄存器 | 复位值 | 关键位 |
|---|---|---|---|
| 0x00 | CR1 | 0 | M1[28] EOBIE[27] RTOIE[26] DEAT[25:21] DEDT[20:16] OVER8[15] CMIE[14] MME[13] M0[12] WAKE[11] PCE[10] PS[9] PEIE[8] TXEIE[7] TCIE[6] RXNEIE[5] IDLEIE[4] TE[3] RE[2] UESM[1]（Stop 唤醒） UE[0] |
| 0x04 | CR2 | 0 | ADD[31:24] RTOEN[23] ABRMOD[22:21] ABREN[20] MSBFIRST[19] DATAINV[18] TXINV[17] RXINV[16] SWAP[15] LINEN[14] STOP[13:12] CLKEN[11] CPOL[10] CPHA[9] LBCL[8] LBDIE[6] LBDL[5] ADDM7[4] |
| 0x08 | CR3 | 0 | WUFIE[22] WUS[21:20] SCARCNT[19:17] DEP[15] DEM[14] OVRDIS[12] ONEBIT[11] CTSIE[10] CTSE[9] RTSE[8] SCEN[5] NACK[4] HDSEL[3] IRLP[2] IREN[1] EIE[0] |
| 0x0C | BRR | 0 | BRR[15:0]（USARTDIV） |
| 0x10 | GTPR | 0 | GT[15:8]（智能卡保护时间） PSC[7:0]（IrDA/智能卡预分频） |
| 0x14 | RTOR | 0 | BLEN[31:24] RTO[23:0]（接收超时，单位=波特时钟） |
| 0x18 | RQR | 0 | TXFRQ[4] RXFRQ[3] MMRQ[2] SBKRQ[1] ABRRQ[0] |
| 0x1C | ISR | 0xC0 | REACK[22] TEACK[21] WUF[20] RWU[19] SBKF[18] CMF[17] BUSY[16] ABRF[15] ABRE[14] EOBF[12] RTOF[11] CTS[10] CTSIF[9] LBDF[8] TXE[7] TC[6] RXNE[5] IDLE[4] ORE[3] NF[2] FE[1] PE[0] |
| 0x20 | ICR | 0 | WUCF[20] CMCF[17] EOBCF[12] RTOCF[11] CTSCF[9] LBDCF[8] TCCF[6] IDLECF[4] ORECF[3] NCF[2] FECF[1] PECF[0]（写 1 清） |
| 0x24 | RDR | 0 | RDR[8:0] 接收数据 |
| 0x28 | TDR | 0 | TDR[8:0] 发送数据 |

## 4. 基本收发模板

```c
// 初始化（8N1，115200，PCLK=32MHz）
RCC->APB2ENR |= RCC_APB2ENR_USART1EN;
RCC->AHBENR  |= RCC_AHBENR_GPIOAEN | RCC_AHBENR_GPIODEN;
GPIOA->AFRL = (GPIOA->AFRL & ~GPIO_AFRL_AFRL3) | (1U << 12);   // PA3 AF1 = TX
GPIOD->AFRL = (GPIOD->AFRL & ~GPIO_AFRL_AFRL6) | (1U << 24);   // PD6 AF1 = RX
GPIOA->MODER |= GPIO_MODER_MODER3_1; GPIOD->MODER |= GPIO_MODER_MODER6_1;  // 复用
GPIOA->OSPEEDR |= GPIO_OSPEEDR_OSPEEDR3_0; GPIOD->OSPEEDR |= GPIO_OSPEEDR_OSPEEDR6_0;

USART1->CR1 &= ~USART_CR1_UE;                 // 关（配置期）
USART1->BRR = 0x0116;                         // 115200 @32MHz
USART1->CR1 = USART_CR1_TE | USART_CR1_RE | USART_CR1_UE;   // 8N1 + 收发 + 使能

// 发送一字节（轮询 TXE）
USART1->TDR = ch;
while (!(USART1->ISR & USART_ISR_TXE));
// 发完最后一字节需等 TC：while(!(USART1->ISR & USART_ISR_TC));

// 接收一字节（轮询 RXNE）
while (!(USART1->ISR & USART_ISR_RXNE));
uint8_t c = USART1->RDR;

// 中断收发
USART1->CR1 |= USART_CR1_RXNEIE | USART_CR1_TXEIE;   // 开中断
NVIC_EnableIRQ(USART1_IRQn);
// ISR：读 ISR 区分 RXNE/TC/TXE/ORE/IDLE 等；RXNE 读 RDR 自动清；错误经 ICR 写 1 清
```

## 5. 常用功能寄存器级配置

| 功能 | 配置 |
|---|---|
| 9 位数据 | `CR1.M[1:0]=01`；8 位 `00`；7 位 `10`（7 位下禁用智能卡/LIN 主/自动波特率） |
| 奇偶校验 | `PCE=1` + `PS`（0 偶 1 奇）；数据位会被校验位替换最高位 |
| 2 停止位 | `CR2.STOP[1:0]=10`；1.5 停止位（智能卡）`11` |
| MSB 先发 | `CR2.MSBFIRST=1` |
| TX/RX 互换 | `CR2.SWAP=1`（TX↔RX 引脚互换） |
| 数据/极性反相 | `CR2.DATAINV`（数据位逻辑反相）/ `TXINV`/`RXINV` |
| 单线半双工 | `CR3.HDSEL=1`（TX 即 RX，需接外部上拉） |
| 同步模式 | `CR2.CLKEN=1` + CPOL/CPHA/LBCL；CK 输出引脚 AF1=PD4/PC3 |
| 静默模式 | `CR1.MME=1` + `WAKE`（0 空闲线 1 地址标记）+ `CR2.ADD/ADDM7`；唤醒：`RQR.MMRQ=1` 进静默，匹配地址自动醒 |
| Modbus 字符匹配 | `CR2.ADD[7:0]` 全字节匹配 → `ISR.CMF=1`（`CMIE` 中断） |
| 自动波特率 | `CR2.ABREN=1` + `ABRMOD`（00 起始位测量 01 下降沿~下降沿）；`RQR.ABRRQ=1` 触发；`ABRF`=完成、`ABRE`=错误 |
| LIN | `CR2.LINEN=1`；`RQR.SBKRQ=1` 发断开（13 位低）；`LBDL` 选 10/11 位检测；`LBDF` 标志 |
| IrDA | `CR3.IREN=1` + `IRLP`（1 低功耗）+ `GTPR.PSC` 分频 |
| 智能卡 | `CR3.SCEN=1` + `NACK` + `SCARCNT`（重试次数）+ `GTPR.GT`（保护时间）+ 1.5 停止位 |
| Stop 唤醒 | `CR1.UESM=1` + 时钟源选 HSI + `CR3.WUS[1:0]`（00 地址匹配 10 起始位 11 RXNE）；`WUF` 标志、`WUCF` 清；**唤醒后需重新配置 USART** |
| 超时检测 | `CR2.RTOEN=1` + `RTOR.RTO`；`RTOF` 标志 |
| 单次采样 | `CR3.ONEBIT=1`（禁噪声检测 NF） |
| 溢出检测关闭 | `CR3.OVRDIS=1`（新数据覆盖 RDR） |
| DE 驱动使能 | `CR3.DEM=1` + `DEP` 极性 + `CR1.DEAT/DEDT`（提前/滞后时间，单位采样时钟 1/8 或 1/16 位） |

## 6. 注意事项

- **TE=1 后先发一个空闲帧**再发数据（首次通信前导）；TE 置位到开始有 1 位延迟
- TXE=1 表示 TDR 空可写；TC=1 表示停止位已发完（发完最后一个字节必须等 TC 再关/切）
- RXNE 读 RDR 自动清；其他标志全部通过 `ICR` 写 1 清（**不是写 0**）
- ORE（溢出）：RXNE=1 时又收一字节；可通过 `OVRDIS` 关闭检测
- 大多数配置位（M/OVER8/PCE/PS/WAKE/SWAP/STOP/CPOL/CPHA 等）**只能在 UE=0 时改**
- 若发现收不到：检查 `USART1SW` 时钟源 + AF 映射（RX 默认 PD6=AF1，TX 默认 PA3=AF1）+ `SWAP` 未误置
- 7 位模式禁止：智能卡、LIN 主、自动波特率（0x7F/0x55 帧检测）
