# 41_iap_app —— IAP 双区升级 APP（12KB 用户区）

本示例把原厂 HK32F030M IAP 参考工程里的 **APP 侧用户逻辑**移植到本 SDK：
程序链接在 0x08001000，`main()` 开头把中断向量表重映射到 APP 基址；
提供串口单字符命令，可主动写 EEPROM 升级标志并软复位进入 BOOT 串口升级，
也可直接跳回 BOOT。升级协议（START/DATA/END/ABORT + CRC16）见
[`examples/40_iap_boot/NOTES.md`](../40_iap_boot/NOTES.md)。

> **未实测说明**：本移植为 best-effort 适配，只完成了代码 / 链接层面的验证，
> **未在真实硬件上跑过升级流程**。

## 来源

| 原厂工程 | 移植内容 |
| --- | --- |
| `HK32F030M_SDK\reference\app_hk32-master\app_hk32f030m\project\18 IAP_withoutApp_boot\IAP_App\` | APP 布局（0x08001000、12KB）、APP 主体结构 |
| `HK32F030M_SDK\reference\app_hk32-master\app_hk32f030m\project\19_IAP_withboot_App\01_APP\` | `FLASH->INT_VEC_OFFSET` 设置与「跳回 BOOT 前先清偏移」的写法 |
| `HK32F030M_SDK\examples\13_adc_single\bsp_debug.c/h` | `_putchar` 后端（RTT + UART），使 `printf` 可用（原样复制） |
| `HK32F030M_SDK\examples\01_led_blink\bsp_led.c/h` | LED 心跳（原样复制） |
| `HK32F030M_SDK\examples\12_spi_flash\bsp_usart.c/h` | USART1 115200-8N1 + 接收中断环形缓冲（原样复制） |
| `HK32F030M_SDK\template\bsp_delay.c/h` | 1ms SysTick 延时（原样复制） |

原厂 APP 工程只有 LED 闪烁 + 跳回 BOOT 演示，没有升级请求标志 / 串口命令 /
内存信息打印，这些为本 SDK 新写；只依赖 `sdk\hklib` + 例程自带 BSP。

## 本目录文件

| 文件 | 说明 |
| --- | --- |
| `main.c` | APP 入口：向量表重映射、板级初始化、命令处理循环、跳转 BOOT |
| `main.h` | 双区地址 / EEPROM 标志地址 / 串口命令字定义 |
| `bsp_usart.c/h` | USART1 驱动（复制自 `examples/12_spi_flash`） |
| `bsp_delay.c/h` | SysTick 延时（复制自 `template`） |
| `bsp_led.c/h` | LED 心跳（复制自 `examples/01_led_blink`） |
| `bsp_debug.c/h` | `printf` 后端 + RTT（复制自 `examples/13_adc_single`） |

链接脚本：`startup/linker/hk32f030m_iap_app.ld`（FLASH ORIGIN = 0x08001000，LENGTH = 12K）。
`printf` 走 mpaland printf + `bsp_debug.c` 的 `_putchar`，**必须保留 bsp_debug.c，
否则链接会缺 `_putchar`**。

## 内存布局

| 区域 | 起始地址 | 大小 | 说明 |
| --- | --- | --- | --- |
| BOOT FLASH | 0x08000000 | 4 KB | `examples/40_iap_boot` |
| APP FLASH | 0x08001000 | 12 KB | 本工程，链接脚本 `hk32f030m_iap_app.ld` |
| SRAM | 0x20000000 | 2 KB | boot/app 共用，栈顶 0x20000800 |
| 硬件 EEPROM | 0x0C000000 | 448 B | 升级请求标志只用前 4 字节 |

## 向量表偏移（关键）

Cortex-M0 没有 VTOR 寄存器；本芯片通过 **`FLASH->INT_VEC_OFFSET`** 重映射中断
向量表。SDK 的 `sdk/cmsis/device/source/system_hk32f030m.c` 里
`VECT_TAB_OFFSET` 固定为 `0x0`（`SystemInit()` 会把该寄存器写回 0），
链接期无法改成 0x1000，因此：

```c
int main(void)
{
  /* ① 必须最先执行：APP 位于 0x08001000，向量表偏移 0x1000 */
  FLASH->INT_VEC_OFFSET = IAP_APP_VECTOR_OFFSET;  /* 0x1000 */
  __enable_irq();                                  /* BOOT 跳转时 PRIMASK=0，这里再兜底 */
  ...
}
```

- BOOT 跳转前已代设一次 `FLASH->INT_VEC_OFFSET = 0x1000`，APP 再设一次是为了
  APP 被单独烧录/调试/直接复位时也能正常工作；
- APP 单独复位时 `SystemInit()` 会把寄存器写回 0，随后 `main()` 第一行立即改回
  0x1000，期间所有外设中断都未使能，不会取错向量表；
- 从 APP 跳回 BOOT 前必须**先**把偏移清 0 再读 BOOT 向量表：偏移为 0x1000 时
  物理地址 0x08000000~0x080000FF 不可访问（见 `app_jump_to_boot()`）。

## 串口命令（USART1，115200-8N1，TX=PA3 / RX=PD6，单字符、无需回车）

| 命令 | 功能 | 说明 |
| --- | --- | --- |
| `U` / `u` | 请求升级 | 在 EEPROM 0x0C000000 写标志 `A5 5A 3C C3`，`NVIC_SystemReset()` 软复位，BOOT 检测到标志后进入串口升级模式 |
| `B` / `b` | 跳回 BOOT | 不写标志；先清 `INT_VEC_OFFSET`，校验 BOOT 的 MSP/入口后跳转。若 BOOT 有效，BOOT 会先打印提示、等待 2s 无升级命令后再跳回 APP（即"重启"一次 APP） |
| `I` / `i` | 打印信息 | APP/BOOT 基址、RAM 范围、`FLASH->INT_VEC_OFFSET`、APP 初始 MSP/Reset_Handler、SystemCoreClock |
| `H` / `h` / `?` | 帮助 | 打印命令列表 |
| 其它可打印字符 | 提示未知命令 | `\r` `\n` 被忽略 |

LED2（绿色 PC7）每 500ms 翻转一次，表示 APP 运行中。

## 升级流程（与 BOOT 配合）

1. 板上已有本 APP：串口发 `U` → APP 写 EEPROM 标志 → `NVIC_SystemReset()`；
2. BOOT 上电读到标志 → 直接进入串口升级模式（打印 `IAP MODE`）；
3. 上位机按 [`40_iap_boot/NOTES.md`](../40_iap_boot/NOTES.md) 的帧格式发送
   `41_iap_app.bin`（START/DATA/END，CRC16-CCITT-FALSE）；
4. BOOT 校验通过后清 EEPROM 标志 → `FLASH->INT_VEC_OFFSET = 0x1000` → 跳转新 APP。

APP 与 BOOT 的 EEPROM 标志地址、魔数、协议常量必须保持一致（本项目两处各写一份，
修改时两边同步）。

## 跳转到 BOOT 的实现

`main.c: app_jump_to_boot()`

1. 打印提示并 `delay_ms(20)` 等串口发完；
2. `__disable_irq()`；
3. **`FLASH->INT_VEC_OFFSET = 0`**（先切回 BOOT 向量表，否则 0x08000000 起不可读）；
4. 读 `0x08000000`（BOOT 初始 MSP）/ `0x08000004`（BOOT Reset_Handler），
   校验 MSP 落在 2KB SRAM、入口在 `[0x08000000, 0x08001000)` 且 bit0=1；
5. 失败：恢复 `INT_VEC_OFFSET = 0x1000`、`__enable_irq()`、留在 APP 并打印错误；
6. 成功：与 BOOT 侧相同的 `app_peripherals_deinit()`（关 SysTick、清 NVIC、
   复位 USART1、`RCC_DeInit()`）→ `__set_MSP(boot_sp)` → `__set_PRIMASK(0)`
   → 函数指针跳转。

## 构建（本地验证）

本地用与 xmake 相同的参数（arm-none-eabi-gcc 15.2.1，`-Os -flto -Werror` 等）
编译链接验证通过：**FLASH 6568 B / 12288 B（53%）**，RAM 736 B / 2048 B，
`.bin` 6568 字节；向量表符号 `g_pfnVectors = 0x08001000`，首字 = 初始 MSP
`0x20000800`，第二字 = `Reset_Handler | 1`，均在 BOOT 的校验范围内。

```bash
# 需先在 SDK xmake.lua 注册本目标（sdk_firmware("41_iap_app", "examples/41_iap_app",
#   "startup/linker/hk32f030m_iap_app.ld", nil, "sdk")）
xmake build 41_iap_app
# 首次可用 J-Link 直接烧到 0x08001000（hk32f030m_iap_app.ld 的 FLASH ORIGIN，
# jlink-bin 会自动解析基地址）；之后用 BOOT 的串口 IAP 升级
```

> 本次移植按任务要求**没有修改 xmake.lua**，目标注册由仓库维护者统一添加；
> 本地已用等价参数单独编译/链接验证通过（未运行 xmake build）。

## 与上游例程的差异

- 原厂 APP 只闪 LED 并跳回 BOOT；本示例增加了 EEPROM 升级标志写入、软复位
  请求升级、串口单字符命令、内存/向量表信息打印、升级提示（printf）。
- 向量表偏移写法与原厂 19 一致（`FLASH->INT_VEC_OFFSET`），但增加了
  「main 第一行重设 + 跳 BOOT 前清 0」的完整时序说明。
- 跳转前增加了外设复位流程（SysTick/NVIC/USART1/RCC_DeInit），避免 BOOT
  残留状态影响（原厂仅 `__set_MSP` + 函数指针）。

## 注意

- **未在真实硬件上实测**；仅验证编译、链接、体积、符号地址与校验逻辑一致性。
- APP 区最大 12KB（0x08001000~0x08003FFF）；40/41 两个例程的常量必须成对修改。
- APP 与 BOOT **不能同时放在同一调试会话中断点混调**（共用 2KB SRAM、向量表
  由 `FLASH->INT_VEC_OFFSET` 切换）；调试 APP 时需直接烧录 APP 并在 main 开头让
  向量表偏移生效，串口/log 行为与本说明一致。
- 首次烧录建议：先烧 BOOT（0x08000000），再烧 APP（0x08001000）；之后统一用
  BOOT 的串口 IAP 升级。
