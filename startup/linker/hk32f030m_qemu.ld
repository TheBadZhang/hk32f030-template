/*============================================================================
 * @file    hk32f030m_qemu.ld
 * @brief   针对 QEMU 模拟器（microbit 机器，Cortex-M0）的链接脚本
 * @note    用于在无硬件的环境下验证编译产物能否正常运行：
 *          - QEMU microbit 机器（nRF51 内核为 Cortex-M0，与 HK32F030M 同架构）
 *          - FLASH 映射到 0x00000000（256KB），RAM 从 0x20000000 开始（16KB）
 *          - 用法：qemu-system-arm -machine microbit -kernel <app>.bin -semihosting
 *          - RAM 起始地址 0x20000000 与真实 HK32F030M 一致，便于对比
 *============================================================================*/

ENTRY(Reset_Handler)

/* 栈顶地址 = RAM 最高地址 */
_estack = ORIGIN(RAM) + LENGTH(RAM);

/* 最小堆/栈大小：堆已禁用（=0，malloc/free 由 TLSF bsp_heap 提供） */
_Min_Heap_Size  = 0x0;
_Min_Stack_Size = 0x400;

MEMORY
{
  /* QEMU microbit: nRF51 FLASH 256KB，从 0x0 映射 */
  FLASH (rx)      : ORIGIN = 0x00000000, LENGTH = 256K
  /* QEMU microbit: nRF51 RAM 16KB，从 0x20000000 映射（与 HK32F030M 相同基址） */
  RAM (xrw)       : ORIGIN = 0x20000000, LENGTH = 16K
}

SECTIONS
{
  /* 中断向量表（QEMU 从 0x0 加载，复位后从这里取 MSP 与 PC） */
  .isr_vector :
  {
    . = ALIGN(4);
    KEEP(*(.isr_vector))
    . = ALIGN(4);
  } >FLASH

  /* 程序代码 */
  .text :
  {
    . = ALIGN(4);
    *(.text)
    *(.text*)
    . = ALIGN(4);
  } >FLASH

  /* 只读数据 */
  .rodata :
  {
    . = ALIGN(4);
    *(.rodata)
    *(.rodata*)
    . = ALIGN(4);
  } >FLASH

  /* .data 段初始值在 FLASH 中的加载地址 */
  _sidata = LOADADDR(.data);

  /* 已初始化数据段（由启动文件从 FLASH 拷贝到 SRAM） */
  .data :
  {
    . = ALIGN(4);
    _sdata = .;
    *(.data)
    *(.data*)
    . = ALIGN(4);
    _edata = .;
  } >RAM AT> FLASH

  /* 未初始化数据段（由启动文件清零） */
  .bss :
  {
    . = ALIGN(4);
    _sbss = .;
    __bss_start__ = _sbss;
    *(.bss)
    *(.bss*)
    *(COMMON)
    . = ALIGN(4);
    _ebss = .;
    __bss_end__ = _ebss;
  } >RAM

  /* 堆与栈（不实际占用空间，仅保证地址范围） */
  ._user_heap_stack :
  {
    . = ALIGN(8);
    PROVIDE ( end = . );
    PROVIDE ( _end = . );
    . = . + _Min_Heap_Size;
    . = . + _Min_Stack_Size;
    . = ALIGN(8);
  } >RAM

  /* 移除 C 库默认的异常/退出代码（避免与启动文件冲突） */
  /DISCARD/ :
  {
    libc.a ( * )
    libm.a ( * )
    libgcc.a ( * )
  }

  /* ARM 工具链属性段 */
  .ARM.attributes 0 : { *(.ARM.attributes) }
}
