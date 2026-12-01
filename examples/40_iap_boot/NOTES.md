# 40_iap_boot —— IAP 双区升级 BOOT（4KB 引导区）

本示例把原厂 HK32F030M IAP 参考工程里的 **BOOT 侧用户逻辑**移植到本 SDK：
上电后按 EEPROM 升级标志 / 串口命令进入升级模式，通过 USART1 接收升级帧，
用 `sdk\hklib` 的 FLASH/EEPROM 库把 APP 镜像写入 0x08001000，校验通过后
跳转到 APP；无升级请求时直接跳转已有 APP。

> **未实测说明**：本移植为 best-effort 适配，只完成了代码 / 链接层面的验证
> （见下文「构建与验证」），**未在真实硬件上跑过升级流程**。

## 来源

| 原厂工程 | 移植内容 |
| --- | --- |
| `HK32F030M_SDK\reference\app_hk32-master\app_hk32f030m\project\18 IAP_withoutApp_boot\IAP_Boot\` | 双区布局（APP 基址 0x08001000）、`__set_MSP` + 函数指针跳转骨架 |
| `HK32F030M_SDK\reference\app_hk32-master\app_hk32f030m\project\19_IAP_withboot_App\02_BOOT\` | `FLASH->INT_VEC_OFFSET` 重映射向量表的写法 |
| `HK32F030M_SDK\template\bsp_delay.c` | 1ms SysTick 延时（原样复制） |
| `HK32F030M_SDK\examples\12_spi_flash\bsp_usart.c/h` | USART1 115200-8N1 + 接收中断环形缓冲（原样复制） |

原厂 18/19 两个工程都**只有 LED 闪烁 + 跳转演示**，没有串口升级、EEPROM 标志、
CRC 校验逻辑；因此本示例的升级命令处理、内部 FLASH 编程、CRC16 校验、
APP 有效性检查均为按本 SDK 风格新写，只依赖 `sdk\hklib`。

## 本目录文件

| 文件 | 说明 |
| --- | --- |
| `main.c` | 例程入口：初始化、升级窗口、跳转/升级分支 |
| `main.h` | 器件头文件 + `iap.h` 聚合头 |
| `iap.c` | 核心实现：APP 校验/跳转、FLASH 擦写、CRC16、串口升级状态机、EEPROM 标志 |
| `iap.h` | 双区地址、升级标志、协议命令字、接口声明 |
| `bsp_usart.c/h` | 复制自 `examples/12_spi_flash`（USART1 驱动 + 128B 接收环形缓冲） |
| `bsp_delay.c/h` | 复制自 `template`（SysTick 1ms 节拍 / 微秒延时） |

链接脚本：`startup/linker/hk32f030m_iap_boot.ld`（不在本目录，位于 SDK `startup/linker`）。
**BOOT 不链接 printf/RTT、不使用 LED**（4KB 空间限制，见「体积」一节），
串口提示由 `iap_puts()` 直接调用 `Usart_SendByte` 输出。

## 内存布局

| 区域 | 起始地址 | 大小 | 说明 |
| --- | --- | --- | --- |
| BOOT FLASH | 0x08000000 | 4 KB | 本工程，链接脚本 `hk32f030m_iap_boot.ld` |
| APP FLASH | 0x08001000 | 12 KB | `examples/41_iap_app`，结尾 0x08004000 |
| SRAM | 0x20000000 | 2 KB | boot/app 共用，栈顶 0x20000800 |
| 硬件 EEPROM | 0x0C000000 | 448 B | 升级请求标志只用前 4 字节 |

32KB FLASH / 4KB SRAM 的 HK32F030M A 系列器件不适用本双区布局（本示例按
16KB/2KB 的 `HK32F030MF4P6` 划分：boot 4K + app 12K = 16K）。

## 跳转实现（BOOT → APP）

`iap.c: iap_jump_to_app()`

1. `iap_app_check()` 读取 0x08001000 / 0x08001004 处的 **初始 MSP 与 Reset_Handler**：
   - MSP 必须 4 字节对齐且落在 `(0x20000000, 0x20000800]`；
   - 入口必须 Thumb 地址（bit0=1）且落在 `[0x08001000, 0x08004000)`；
   - 0xFFFFFFFF 视为空片（主 FLASH 擦除值为 0xFF）。
2. `__disable_irq()` 关总中断。
3. `iap_peripherals_deinit()` 复位 BOOT 用过的资源：
   - `SysTick->CTRL/LOAD/VAL = 0`（关 bsp_delay 节拍）；
   - `NVIC->ICER[0]` / `NVIC->ICPR[0] = 0xFFFFFFFF`（Cortex-M0 只有 32 根中断线）；
   - `RCC_APB2PeriphResetCmd(RCC_APB2Periph_USART1, ENABLE/DISABLE)`；
   - `RCC_DeInit()` 复位时钟树（HSI 保持开启，APP 的 `SystemInit()` 会重配 32MHz）。
4. **`FLASH->INT_VEC_OFFSET = 0x1000`**（Cortex-M0 无 VTOR，本芯片用该寄存器重映射
   中断向量表到 APP 基址；APP 的 `main()` 开头也会再设一次）。
5. `__set_MSP(app_sp)` 切栈 → `__set_PRIMASK(0)` 开中断 → 用函数指针
   `((void (*)(void))app_entry)();` 跳转，效果等价于复位时从向量表取 SP/PC。

### 为什么 `.isr_vector` 要填充到 0x100

手册（`docs/10-flash-eeprom.md` §6）规定：`FLASH->INT_VEC_OFFSET` 的最低 2 位必须为 0、
最小值为 4；当偏移 ≥ 0x100 时，物理地址 `0x08000000 ~ 0x080000FF` 不再可访问，
**Boot 中在设置偏移之后还要执行的代码必须位于 0x08000100 之后**。
BOOT 跳转函数 `iap_jump_to_app()` 在写完 `INT_VEC_OFFSET` 后还要执行
`__set_MSP` / 函数指针调用，因此 `hk32f030m_iap_boot.ld` 在 `.isr_vector`
末尾执行 `. = ALIGN(0x100);`，让全部 BOOT 代码从 0x08000100 开始。

## 串口升级协议

物理层沿用 `bsp_usart` 默认配置：**USART1，115200-8N1，TX=PA3，RX=PD6**
（可在 `bsp_usart.h` 中改 `UART_PORT_TX_*` 宏切换到 PD1/PB4）。

进入升级模式的条件（任一）：

1. 上电/复位后 `IAP_WINDOW_MS = 2000ms` 内从串口收到字符 `U` / `u`；
2. 硬件 EEPROM 标志有效（APP 写标志后软复位，见 41_iap_app 的 `U` 命令）。

升级模式下的帧格式（**所有多字节字段小端**，每帧主机先发命令字节）：

| 帧 | 命令 | 负载 | 从机应答 | 说明 |
| --- | --- | --- | --- | --- |
| START | 0x01 | `len`(u32, 镜像字节数) + `crc16`(u16) | ACK / NAK | 校验 8 ≤ len ≤ 12288 后擦除 len 覆盖的 128B 页 |
| DATA | 0x02 | `offset`(u16) + `n`(u8) + n 字节数据 | ACK / NAK | 必须顺序写：offset 等于已写长度、offset 为偶数、1 ≤ n ≤ 48 |
| END | 0x03 | `crc16`(u16) | ACK / NAK | 校验已写长度、START 与 END 的 CRC 一致、读回 FLASH 重算 CRC、APP 有效性；全部通过后清 EEPROM 标志并跳转 APP |
| ABORT | 0x04 | — | ACK | 放弃本次升级，继续等待新帧 |

- 应答：`ACK = 0x06`，`NAK = 0x15`，每帧只回 1 字节；
- CRC16 算法：**CCITT-FALSE**（poly=0x1021，init=0xFFFF，不反转，不异或输出）；
- 帧内单字节超时 `IAP_BYTE_TIMEOUT_MS = 1000ms`，空闲超时不重新擦除、只等待下一帧；
- 主 FLASH 只做半字（16bit）编程：DATA 数据两两成半字写入，**最后一帧为奇数
  长度时末字节补 0xFF 凑半字**（主 FLASH 擦除值为 0xFF，补位不影响校验）；
  因此除最后一帧外，DATA 帧负载长度应为偶数；
- 镜像 = `examples/41_iap_app` 编译出的 `41_iap_app.bin`（链接地址 0x08001000，
  `.bin` 已不含地址信息，起始地址 0x08001000 由 BOOT 固定写在 `IAP_APP_BASE`）。

上位机流程示意（Python / pyserial 由用户自备）：

```
1. 打开串口 115200-8N1；复位板子后 2s 内发 'U'（或先让 APP 执行 U 命令写标志）
2. 等 "IAP MODE"
3. 发 START: 01 + len(4B LE) + crc16(bin, 4B 前 2B)     -> 等 ACK
4. 按 48 字节/帧发 DATA: 02 + offset(2B LE) + n(1B) + data -> 每帧等 ACK
   （偏移顺序递增；除最后一帧外 n 为偶数）
5. 发 END: 03 + crc16(2B LE)                            -> 等 ACK，随后 BOOT 打印 "CRC OK" 并跳 APP
```

## EEPROM 升级标志

| 项 | 值 |
| --- | --- |
| 地址 | `0x0C000000`（硬件 EEPROM 起始，共 448B，本示例只占前 4 字节） |
| 内容 | `A5 5A 3C C3` |
| 置位 | APP 的 `U` 命令：`FLASH_Unlock()` → 逐个 `EEPROM_EraseByte()` → 逐个 `EEPROM_ProgramByte()` → `FLASH_Lock()`，然后 `NVIC_SystemReset()` |
| 清除 | 升级 END 校验通过后由 BOOT 调用 `iap_upgrade_flag_clear()`：擦除首字节后写入 0x00 |
| 注意 | EEPROM **擦除后为随机值**（不是 0xFF），必须先擦再写；标志掉电保持，升级失败（超时/断电）时标志仍有效，下次上电继续进入升级模式，便于重试 |

`examples/30_internal_eeprom` 的测试区也从 `0x0C000000` 开始（64B），两个例程
不要在同一块板子上混跑测试；实际产品可把标志挪到 448B 区域内未被占用的地址。

## 体积（4KB BOOT 空间）

BOOT 区只有 4KB，因此本示例做了裁剪：

- 不链接 `printf` / SEGGER RTT（串口提示用 `iap_puts()` 直接发）；
- 不使用 LED；
- 升级提示字符串保持最短，未用的 hklib 函数由 `--gc-sections` 裁掉。

本地用与 xmake 相同的编译参数（arm-none-eabi-gcc 15.2.1，`-Os -flto -Werror`
等）编译链接验证结果：**FLASH 3768 B / 4096 B（92%）**，RAM 456 B / 2048 B，
`.bin` 3768 字节。距离 4KB 上限约 328B 余量，后续新增提示文字/功能时需重新确认。

## 构建与验证

```bash
# 需先在 SDK xmake.lua 注册本目标（sdk_firmware("40_iap_boot", "examples/40_iap_boot",
#   "startup/linker/hk32f030m_iap_boot.ld", nil, "sdk")）
xmake build 40_iap_boot
# 烧录：J-Link 烧 hex/bin，裸 bin 的基地址由链接脚本 FLASH ORIGIN（0x08000000）自动解析
xmake flash 40_iap_boot
```

> 本次移植按任务要求**没有修改 xmake.lua**，目标注册由仓库维护者统一添加；
> 本地已用等价参数单独编译/链接验证通过（未运行 xmake build）。

## 与上游例程的差异

- 原厂 18/19 的 BOOT 只闪 LED 后无条件跳 APP；本示例增加了：上位机串口升级
  （START/DATA/END/ABORT + ACK/NAK + CRC16）、EEPROM 升级请求标志、APP 有效性
  （栈顶/入口）检查、升级成功后清标志、无 APP 时停留等待升级。
- 原厂用 USART（无协议）与 LED；本示例沿用 SDK `bsp_usart` 的 USART1 115200-8N1
  与 `bsp_delay` 的 1ms SysTick，LED/printf 因 4KB 空间被裁掉。
- 跳转时序比原厂多做了「外设复位（SysTick/NVIC/USART1/RCC_DeInit）」与
  「0x100 向量表填充」，其余核心跳转骨架（`__set_MSP` + 函数指针 + PRIMASK）
  与原厂一致。

## 注意

- **未在真实硬件上实测**升级/跳转流程；仅完成编译、链接、体积与符号地址验证。
- 升级过程中掉电会留下不完整 APP：BOOT 的 `iap_app_check()` 会判定 APP 无效，
  不会跳转，而是停在升级模式等待重新升级（此时串口仍可用）。
- BOOT 设置 `INT_VEC_OFFSET` 后不能再执行 0x08000000~0x080000FF 的代码，
  修改链接脚本/代码布局时请保留 `.isr_vector` 的 `ALIGN(0x100)`。
- APP 的 `main()` 开头必须重新设置 `FLASH->INT_VEC_OFFSET = 0x1000`：SDK 的
  `system_hk32f030m.c` 里 `VECT_TAB_OFFSET` 固定为 0x0，`SystemInit()` 会把该
  寄存器写回 0（链接期无法改，见 41_iap_app 说明）。
