# 04 NVIC 与 EXTI（中断/事件）

> 依据：用户手册 V1.5 第 10 章。

## 1. NVIC 要点

- 21 个可屏蔽中断、4 级优先级（2 位）。用 CMSIS 函数：`NVIC_EnableIRQ(IRQn)`、`NVIC_SetPriority(IRQn, p)`（0~3）
- 中断向量表见 `01-device-overview.md` 第 6 节
- SysTick 校准值 4000（4MHz 时 1ms）

## 2. EXTI 结构

- **12 根线**：EXTI0~7 = GPIO（经 SYSCFG_EXTICR 选择端口）；EXTI8/9/10/11 = 内部事件（无边沿/软件/挂起寄存器）
  - EXTI8 = ADC AWD 事件（NVIC 通道 = ADC1_IRQn）
  - EXTI9 = USART 唤醒（NVIC 通道 = USART1_IRQn）
  - EXTI10 = I2C 唤醒（NVIC 通道 = I2C1_IRQn）
  - EXTI11 = AWU 唤醒（NVIC 通道 = EXTI11_IRQn）
- EXTI8~10 仅在 **Stop 模式**下采样上升沿产生唤醒；外部线 EXTI0~7 可任意触发
- 16 个 GPIO 映射到 8 根线：PA1~3/PB4~5/PC3~7/PD1~6，通过 `SYSCFG_EXTICR1/2` 的 `EXTIx[3:0]`：0000=PAx 0001=PBx 0010=PCx 0011=PDx

## 3. EXTI 寄存器（基地址 0x4001_0400）

| 偏移 | 寄存器 | 说明 |
|---|---|---|
| 0x00 | IMR | IM0~11：1=允许中断 |
| 0x04 | EMR | EM0~11：1=允许事件（WFE 唤醒用） |
| 0x08 | RTSR | RT0~7、RT11：上升沿触发（EXTI8~10 无） |
| 0x0C | FTSR | FT0~7、FT11：下降沿触发 |
| 0x10 | SWIER | SWI0~7、SWI11：软件触发 |
| 0x14 | PR | PIF0~7、PIF11：挂起标志，**写 1 清除** |

## 4. 配置步骤

### 4.1 GPIO 外部中断（如 KEY1=PC4 → EXTI4）

```c
RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN;             // 开 SYSCFG 时钟（AFIO 时钟）
RCC->AHBENR  |= RCC_AHBENR_GPIOCEN;                // 开 GPIOC 时钟

// 1) 选择 EXTI4 的端口 = PC4
SYSCFG->EXTICR2 = (SYSCFG->EXTICR2 & ~SYSCFG_EXTICR2_EXTI4) | SYSCFG_EXTICR2_EXTI4_PC;

// 2) 触发沿：上升沿
EXTI->RTSR |= EXTI_RTSR_RT4;
EXTI->FTSR &= ~EXTI_FTSR_FT4;

// 3) 开中断屏蔽
EXTI->IMR |= EXTI_IMR_IM4;

// 4) NVIC 使能
NVIC_EnableIRQ(EXTI4_IRQn);

// 5) ISR 里：读 EXTI->PR & EXTI_PR_PR4，写 1 清除
void EXTI4_5_IRQHandler(void) {   // 头文件为 EXTI4_IRQn=9 → 向量名见 startup
    if (EXTI->PR & EXTI_PR_PR4) { EXTI->PR = EXTI_PR_PR4; /* 处理 */ }
}
```

### 4.2 事件模式（WFE 唤醒）

```c
EXTI->EMR |= EXTI_EMR_EM4;      // 事件屏蔽
EXTI->RTSR |= EXTI_RTSR_RT4;    // 边沿
__WFE();                        // 事件自动清除，无挂起位
```

### 4.3 软件触发

```c
EXTI->IMR |= EXTI_IMR_IM0;
EXTI->SWIER |= EXTI_SWIER_SWI0;   // 置位产生中断，PR 对应位会置 1
```

## 5. 唤醒事件管理（WFE）

- 方式 A：外设中断使能 + 不开 NVIC + SCB->SCR |= SCB_SCR_SEVONPEND_Msk；唤醒后需清外设挂起 + NVIC 挂起（NVIC_ClearPendingIRQ）
- 方式 B：EXTI 事件模式（推荐）——唤醒后无需清任何标志

## 6. 注意事项

- 外部中断用 EXTI 前，对应 IO 必须配置为**输入模式**
- 内部 EXTI 线（8~10）只能在 Stop 模式采样，正常运行无意义
- 修改边沿极性可清除挂起位；PR 写 1 清除
