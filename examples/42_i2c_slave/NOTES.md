# 42_i2c_slave —— I2C1 从机例程移植说明

本目录把原厂 SDK 应用工程 `20_I2Cslave` 移植为 HK32F030M_SDK 的 xmake 例程：
只依赖 `sdk/hklib`（外设库）+ 本目录 BSP，不拷贝原厂 device/stdlib/CMSIS/conf/启动文件。
I2C 从机收发、寄存器模型与中断状态机保持原厂逻辑，仅替换串口、printf、延时等板级设施。

## 1. 原厂来源

- 原厂工程目录：
  `HK32F030M_SDK/reference/app_hk32-master/app_hk32f030m/project/20_I2Cslave/HK32F030M_Project`
  - `inc/`：`define.h`、`hk32f030m_conf.h`、`hk32f030m_it.h`、`iic.h`、`main.h`、`usart.h`
  - `src/`：`hk32f030m_it.c`、`iic.c`、`main.c`、`usart.c`
  - `MDK-ARM/`：Keil 工程文件（未移植）
- 原厂文件为 GBK 编码（Keil 工程），本移植按 UTF-8 重写为 SDK 风格。
- 原厂功能：I2C1 从机，地址 0xB0（8 位写地址形式），10 字节“测试寄存器”，
  中断方式收发，主循环通过串口打印收发内容。

## 2. 文件映射

| 本目录文件 | 原厂来源 | 说明 |
| --- | --- | --- |
| `main.c` | `src/main.c` | 保留主流程；`HKUsart_Init()`→`USART_Config()`，软件 `delay()`→`delay_init()/delay_ms()` |
| `main.h` | `inc/main.h` | 原厂为空壳（只有 include guard）；按 SDK 例程约定加入 `hk32f030m.h` + `define.h` |
| `iic.c` | `src/iic.c` | 从机初始化 `HKIIC_Init()` 保留；`HKIIC_Read/Write`（主机模式）保留但未调用 |
| `iic.h` | `inc/iic.h` | 保留 3 个函数原型；原厂无地址宏，新增 `I2C_SLAVE_ADDR 0xB0` |
| `hk32f030m_it.c` | `src/hk32f030m_it.c` | **核心**：只保留 `I2C1_IRQHandler` 从机状态机（逻辑逐行一致） |
| `hk32f030m_it.h` | `inc/hk32f030m_it.h` | 只声明 `I2C1_IRQHandler`（SDK 约定：未用中断由 startup 弱定义兜底） |
| `bsp_usart.c/.h` | `examples/12_spi_flash/bsp_usart.c/.h` | 替代原厂 `src/usart.c` + `inc/usart.h`；`USART_Config()`、USART1 环形队列 |
| `bsp_debug.c/.h` | `examples/13_adc_single/bsp_debug.c/.h` | 为 mpaland printf 提供 `_putchar`：SEGGER RTT ch0 + USART1 |
| `bsp_delay.c/.h` | `template/bsp_delay.c/.h` | SysTick 1ms 时基，替代原厂 `delay()` 软件循环 |
| 未移植 `inc/define.h` | → `sdk/include/define.h` | SDK 头已有等价定义（byte/BOOL/u8int/u16int/u32int、FALSE/TRUE、BITx、ONOFF_TYPE） |
| 未移植 `inc/hk32f030m_conf.h` | → `sdk/include/hk32f030m_conf.h` | 用 SDK 版本（原厂仅 LSI_VALUE 114000 与 SDK 128000 等差异） |
| 未移植 `src/usart.c`、`inc/usart.h` | → `bsp_usart.c/.h` | USART1 初始化、中断与 fputc 全部由 SDK BSP 替代 |
| 未移植 启动文件/device/stdlib/CMSIS | → `sdk/cmsis`、`startup/startup_hk32f030m.s` | 由 SDK 统一提供，禁止拷贝 |

## 3. I2C 从机参数

### 3.1 从机地址

- 原厂地址写在 `iic.c`：`I2C_InitStructure.I2C_OwnAddress1 = 0xB0;`
  **原厂 `inc/iic.h` 中并没有地址宏**，本移植在 `iic.h` 中新增 `I2C_SLAVE_ADDR`（值为 0xB0）。
- `0xB0` 是 8 位写地址形式：`I2C_Init()` 把该值原样写入 `OAR1.OA1[9:0]`，
  硬件在 7 位地址模式下取 `OA1[7:1] = 0x58`，
  即 **7 位从机地址 = 0x58**，主机写事务地址字节 `0xB0`、读事务地址字节 `0xB1`。
  （同理 SDK 的 EEPROM 例程把 `0xA0` 作为 8 位形式，对应 7 位地址 0x50。）
- 同理 `I2C_TransferHandling()` 把 `Address` 原样写入 `CR2.SADD[9:0]`、不做左移，
  因此主模式辅助函数传入的也必须是 8 位写地址形式。

### 3.2 引脚与时钟

| 信号 | 引脚 | 复用 | 配置 |
| --- | --- | --- | --- |
| I2C1_SDA | **PC5** | AF0 | `GPIO_Mode_AF` / `GPIO_OType_OD` / `GPIO_PuPd_UP` / `GPIO_Speed_Level_2`(10MHz) |
| I2C1_SCL | **PC6** | AF0 | 同上 |

- 时钟：`RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOC)`、`RCC_APB1PeriphClockCmd(RCC_APB1Periph_I2C1)`。
- `I2C_Timing = 0x00210507`（SYSCLK 32MHz 下约 400kHz，沿用原厂值）；模拟滤波开、数字滤波 0。
- 中断：`I2C1_IRQn`，抢占优先级 1；打开 `TXI|ERRI|TCI|STOPI|NACKI|ADDRI|RXI`。

### 3.3 从机“寄存器”模型（与原厂一致）

- 主机写事务：`START + 0xB0 + [寄存器地址] + 数据... + STOP`
  - 首字节为寄存器地址，存入 `I2C_DEVICE_REGADDRESS`；
  - 后续数据写入 `I2C_REG_RECEIVE_TEST[偏移]`，偏移自增，到达 10 后回绕到 0。
- 主机读事务：`START + 0xB0 + [寄存器地址] + RESTART + 0xB1 + 读数据... + STOP`
  - 从 `I2C_REG_SEND_TEST[偏移]` 顺序输出（初值 `0x20~0x29`），偏移到 10 回绕；
  - 寄存器地址非 `0x00`：一律返回 `0xFA`（无此寄存器）；
  - 代码中“读偏移越界返回 `0xFB`”分支在原厂逻辑里因偏移到 10 即回绕而实际不可达，
    原样保留（主机读超过 10 字节时会从头重复输出 `0x20~0x29`）。
- 一次“读”事务实际包含一次写（设置寄存器地址）+ 一次读，会先后产生两个 ADDR 中断，
  状态机用 `ISR.DIR` 区分方向。
- 每次 STOPF 更新 `send_data_lens` / `receive_data_lens`，主循环检测后打印并清零。

## 4. API 适配

1. **串口**：原厂 `HKUsart_Init()` → SDK `USART_Config()`（`bsp_usart.c`）。
   USART1 默认 115200 8-N-1，TX=PA3(AF1)、RX=PD6(AF1)；需要交换/换引脚时改 `bsp_usart.h` 中的
   `UART_PORT_*` 宏。原厂 `USART1_IRQHandler`/`fputc` 由 `bsp_usart.c` 的接收环形队列 +
   弱回调 `USART1_RxCpltCallback()` 替代。
2. **printf**：原厂 newlib printf + `fputc`（重定向 USART1）→ SDK 的 mpaland printf
   （`third_party/printf`，`printf.h` 经 `sdk/include/define.h` 引入）。
   `bsp_debug.c` 的 `_putchar()` 同时输出到 SEGGER RTT 通道 0 与 USART1。
   格式串仅保留 mpaland 支持的写法（`%x`、`%04X`、`%s` 等，不支持浮点 `%f`）。
3. **延时**：原厂 `main.c` 的 `delay(uint32_t i)` 软件循环 → `bsp_delay.c/.h`：
   `delay_init()` 配 SysTick 1ms，`delay_ms(10)` 降低主循环空转频率。
   **注意**：`bsp_delay.c` 提供 `__attribute__((weak)) SysTick_Handler()` 并调用 `hal_tick_inc()`；
   `startup_hk32f030m.s` 未提供 SysTick 汇编弱定义（见其注释），因此本目录 `hk32f030m_it.c`
   **不能**再定义 `SysTick_Handler`，否则 `delay_ms()` 会因 tick 不增长而死等。
4. **中断文件**：原厂 `src/hk32f030m_it.c` 中 NMI/HardFault/SVC/PendSV/SysTick 空函数已移除，
   遵循 SDK 例程约定（startup 提供弱定义兜底；`I2C1_IRQHandler` 若缺失会落到默认死循环）。
5. **Keil 扩展**：原厂 `__packed typedef struct {...} I2C_DEVICE_TypeDef;` 中的 `__packed`
   是 ARMCC 扩展；该结构体只有 3 个 `uint32_t`，GCC 下无填充差异，移植时省略。
6. **地址形式**：见 3.1 —— 统一使用 8 位写地址形式（0xB0），不是 7 位 0x58。
7. **清理**：删除原厂无行为影响的遗留代码——`iic.c` 中未引用的 `sEE_*` 超时常量与
   `sEETimeout` 变量、注释掉的 `I2C1_IRQHandler` 占位；`hk32f030m_it.c` 中未使用的
   `extern uint8_t I2C_REG_TEST[]` 声明；`main.c` 中未使用的 `EEPROMAddr`/`receivebuf`/`delay()`。

## 5. 与 SDK 库/工程的差异

- 原厂基于 Keil + 独立 device/stdlib 工程；本移植使用 SDK 的 `sdk/hklib` 外设库
  （API 名称/参数与原厂编译库一致）与 `startup_hk32f030m.s`、链接脚本
  `hk32f030m_flash_16k_2k.ld`（16KB Flash / 2KB SRAM）。
- 原厂 `define.h` 与 SDK `sdk/include/define.h` 内容重复（数值类型、BOOL、BITx、ONOFF_TYPE），
  直接使用 SDK 头，不拷贝原厂文件；原厂 `hk32f030m_conf.h` 同理使用 SDK 版本。
- 原厂 `usart.c/h` 被 SDK `bsp_usart.c/h` 取代；printf 从 newlib 换成 mpaland printf。
- 原厂 `iic.c` 中的 `HKIIC_Read/HKIIC_Write` 是主机模式辅助函数（从 EEPROM 模板遗留），
  本从机例程不调用；`-ffunction-sections/--gc-sections` 链接时会丢弃未引用代码。
  请勿在从机模式下调用这两个函数（会改写 CR2，破坏从机状态）。
- 本目录尚未在根 `xmake.lua` 注册目标（按任务要求未修改 `xmake.lua`，由 lead 统一构建）。

## 6. 未实测硬件说明与遗留风险

- **验证方式**：用仓库同款 `arm-none-eabi-gcc`（Arm GNU Toolchain 15.2）加 `xmake.lua`
  中的全局参数（`-mcpu=cortex-m0 -mthumb -Os -flto -Werror -Wall -Wextra -std=c23`、
  `-DHK32F030MF4P6 -DPRINTF_DISABLE_SUPPORT_FLOAT` 等）对全部 6 个 `.c` 单文件编译
  （`-c`）验证通过；完整链接由 lead 统一 xmake 构建验证。
- **未实测**：本移植仅完成代码级迁移与编译验证，没有连接 I2C 主机实测时序/数据；
  也没有 J-Link 实测 SEGGER RTT 输出。验证建议：用 USB-I2C 适配器或另一块 MCU 作主机，
  按 3.3 节读写 0x58 地址，确认从机 ACK、返回数据 `0x20~0x29` 与回写数据。
- **上拉电阻**：当前用 MCU 内部上拉（约 30~50kΩ，较弱）。400kHz 下建议外部 2.2~4.7kΩ 上拉。
- **地址核对**：若主机不应答，可先用 `I2C_GetAddressMatched(I2C1)`（SDK 提供）读 `ADDCODE`
  核对实际匹配的 7 位地址；OAR1 写入的 0xB0 在 7 位模式下对应 0x58。
- **错误恢复**：从机未实现总线错误恢复（BUSY 卡死复位、时钟超时）；BERR/ARLO/OVR 只清标志并
  置 `I2C_DEVICE_FLAG_ERROR`，与原厂一致。
- **打印竞争**：主循环打印期间若主机再次发起事务，`send_data_lens`/`receive_data_lens`
  可能丢失一次“打印事件”（数据本身仍更新）；偏移回绕为 0 时也不会打印。
  这是原厂主循环+STOPF 计数逻辑的固有限制，移植时原样保留。
- **时序参数**：`I2C_Timing` 依赖 SYSCLK=32MHz，若系统时钟修改需重新计算。
- **未修改范围**：未修改 `xmake.lua`、`sdk/`、其它 examples、`docs`。
