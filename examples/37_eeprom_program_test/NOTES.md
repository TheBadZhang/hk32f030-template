# 37_eeprom_program_test —— 内部 EEPROM 编程/擦除读写测试（字节读写变体）

## 一、原厂来源

| 项目 | 内容 |
| --- | --- |
| 原厂工程根 | `HK32F030M_SDK/reference/app_hk32-master/app_hk32f030m/project/` |
| 主变体原目录 | `5 E2 program_Erase Test/EEPROM/1_EEPROM_WriteAndRead_byte/` |
| 主变体源文件 | `src/main.c`、`src/eeprom.c`、`src/usart.c`、`inc/main.h`、`inc/eeprom.h`、`inc/usart.h`、`inc/define.h`、`inc/hk32f030m_conf.h` |
| 另一变体原目录 | `5 E2 program_Erase Test/EEPROM/2_EEPROM_WR_Test/`（高低温耐久测试版） |

原厂例程功能：内部 EEPROM（`0x0C000000` 起、448 字节）按偏移地址
"擦 1 字节 → 写 1 字节 → 回读校验"；主变体用初始化标志 0x19 判断是否首次运行，
并在前 30 / 后 30 字节写入测试数据后打印。变体 2 反复整片擦写并校验，
失败即停止并打印首个出错的偏移。

## 二、文件映射（原厂 → 本目录）

| 原厂文件 | 本目录文件 | 说明 |
| --- | --- | --- |
| `1_EEPROM_WriteAndRead_byte/src/main.c` | `main.c` | 保留原厂流程与打印，改用 SDK BSP；修正 3 处原厂瑕疵（见第四节） |
| `1_EEPROM_WriteAndRead_byte/src/eeprom.c` | `eeprom.c` | 逻辑不变，注释重写为 UTF-8，补充 `address` 越界比较的显式转换 |
| `1_EEPROM_WriteAndRead_byte/inc/eeprom.h` | `eeprom.h` | 原注释为 GBK 乱码，重写为 UTF-8；宏值/原型不变 |
| `1_EEPROM_WriteAndRead_byte/inc/main.h` | `main.h` | SDK 模板头：`hk32f030m.h` + `define.h` |
| `1_EEPROM_WriteAndRead_byte/src/usart.c` | `bsp_usart.c`（SDK 提供） | 原厂 `USART_Configurature()` → SDK `USART_Config()` |
| 原厂 `fputc/fgetc` 重定向 | `bsp_debug.c`（SDK 提供） | mpaland printf 的 `_putchar`（RTT + USART1） |
| `2_EEPROM_WR_Test/src/main.c` | `variants/2_EEPROM_WR_Test/main.c` | 耐久测试变体（参考源码，不参与默认构建，复用本目录 `eeprom.c/h`） |
| 原厂 `hk32f030m_it.c` / device / stdlib / CMSIS / conf / 启动文件 | 不提供 / 不拷贝 | 本实现无应用级中断；其余全部由 `sdk/` 提供 |

## 三、API 适配点

1. **串口初始化**：`USART_Configurature()` → SDK `USART_Config()`（PA3/PD6、115200）。
2. **printf 重定向**：删除原厂 `fputc/fgetc`，统一使用 mpaland printf
   （`printf.h`）+ `bsp_debug.c` 的 `_putchar`（RTT + USART1 双通道）。
3. **`strlen` 移除**：原厂 `USART_SendStringLen(..., strlen(...))` 依赖 newlib，
   本 SDK 为 `-nostdlib -nolibc`，改为 `printf("this is a Test!\r\n")`。
4. **EEPROM 底层 API**：`EEPROM_EraseByte()` / `EEPROM_ProgramByte()`
   由 `sdk/hklib/src/hk32f030m_flash.c` 提供（头文件 `hk32f030m_flash.h`），
   `HK32F030M_EE_BEGIN=0x0C000000`、容量 448 字节与原厂一致。
5. **`eeprom.h` 编码**：原厂头文件中文注释为 GBK（乱码），重写为 UTF-8；
   宏与函数原型保持原值。
6. **不需 `hk32f030m_it.c`**：`bsp_usart.c` 自带强定义 `USART1_IRQHandler`，
   `bsp_delay.c` 提供弱定义 `SysTick_Handler`，不会与启动文件弱符号冲突。

## 四、与原厂的差异（原厂瑕疵修正）

1. **初始化标志被覆盖**：原厂先写偏移 0 = 0x19，随后数据段循环
   `for(i=0;i<30;i++) EEPROM_WriteByte(i, i)` 又用 0 覆盖偏移 0，
   导致复位后永远检测不到 0x19（永远打印 "EEPROM need init..."）。
   本移植将数据段改为从偏移 1 开始写 `for(i=1;i<30;i++)`。
2. **尾部地址越界**：原厂读写尾部用 `HK32F030M_EE_SIZE - i`，i=0 时为 448，
   而有效偏移是 0~447（`EEPROM_*Byte` 对 >=448 直接返回失败）。
   本移植改为 `HK32F030M_EE_SIZE - 1 - i`（447~418）。
3. **恒不成立的判断**：原厂第二段尾部写入包在 `if(i == 0)` 里，但此时
   `i == 30`，该分支永远不执行；本移植按原意改为 `if(i == 30)`，
   使"尾部写入 + 成功提示"能真正执行。
4. 其余流程、打印字符串、LED(PC7) 行为保持原厂风格。

## 五、构建说明

- 本目录源码由 xmake 目标编译，需要构建方在 `xmake.lua` 中登记 target
  （例如 `sdk_firmware("37_eeprom_program_test", "examples/37_eeprom_program_test")`），
  本移植未修改 `xmake.lua`。
- `sdk_firmware()` 只收集目标目录顶层 `*.c`：本目录顶层为
  `main.c`、`eeprom.c`、`bsp_usart.c`、`bsp_debug.c`、`bsp_delay.c`；
  `variants/` 子目录不参与编译。
- 如需构建变体 2：用 `variants/2_EEPROM_WR_Test/main.c` 替换顶层 `main.c`
  后重新构建（`eeprom.c/h`、BSP 均复用本目录）。

## 六、未实测说明

- 本移植**未运行 xmake 构建**（按任务约定由 lead 统一构建），
  **未在实机/仿真器上运行验证**。
- 未验证点：EEPROM 擦写时序与寿命、`0x0C000000` EEPROM 区映射、
  LSI/主频对擦写等待的影响、串口打印与复位后 PASS 流程；
  修正后的主变体首次运行会打印 "need init" 并写入数据，
  复位后应打印 "EEPROM init flag check: PASS!"。
- `variants/2_EEPROM_WR_Test/main.c` 仅为移植参考源码，未单独编译验证；
  其内部 `__nop()` 已替换为 GCC 可用的 `__NOP()`，`%0x02x` 笔误已改为 `%02x`。
