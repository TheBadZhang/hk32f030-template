/*============================================================================
 * @file    hk32f030m_flash_32k_4k.ld
 * @brief   HK32F030xMxxA 系列链接脚本：32KB FLASH / 4KB SRAM
 * @note    适用器件：HK32F030MG6U7A / HK32F030ME6U7A / HK32F030MF6U7A /
 *                   HK32F030MF6N7A / HK32F030MF6P7A / HK32F030MG6P7A 等 32KB 型号
 *          FLASH: 0x08000000 - 0x08007FFF (32KB)
 *          SRAM : 0x20000000 - 0x20000FFF (4KB)
 *============================================================================*/

ENTRY(Reset_Handler)

/* 栈顶地址 = RAM 最高地址 */
_estack = ORIGIN(RAM) + LENGTH(RAM);

/* 最小堆/栈大小：堆已禁用（=0，malloc/free 由 TLSF bsp_heap 提供） */
_Min_Heap_Size  = 0x0;
_Min_Stack_Size = 0x200;

MEMORY
{
  FLASH (rx)      : ORIGIN = 0x08000000, LENGTH = 32K
  RAM (xrw)       : ORIGIN = 0x20000000, LENGTH = 4K
  /* HK32F030M 硬件 EEPROM 模拟区（448 字节，掉电不丢失，需专用 FLM 烧录） */
  EEPROM (rx)     : ORIGIN = 0x0C000000, LENGTH = 448
}

SECTIONS
{
  /* 数据存储区（可选）：用 __attribute__((section(".eeprom"))) 存放掉电不丢数据 */
  .eeprom :
  {
    . = ALIGN(4);
    KEEP(*(.eeprom))
    . = ALIGN(4);
  } >EEPROM

  /* 中断向量表 */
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
