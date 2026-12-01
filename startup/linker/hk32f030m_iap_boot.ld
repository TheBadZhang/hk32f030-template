/*******************************************************************************
 * @file    hk32f030m_iap_boot.ld
 * @brief   HK32F030M IAP 双区升级链接脚本 —— BOOT 区（4KB FLASH / 2KB SRAM）
 * @note    适用器件：HK32F030M（16KB FLASH / 2KB SRAM，硬件 EEPROM 448B）
 *
 *          双区布局（16KB FLASH 全部用于 boot + app）：
 *          0x08000000 ~ 0x08000FFF  BOOT 区  4KB  <- 本脚本（示例 examples/40_iap_boot）
 *          0x08001000 ~ 0x08003FFF  APP  区  12KB <- hk32f030m_iap_app.ld
 *          0x20000000 ~ 0x200007FF  SRAM  2KB  <- boot 与 app 共用
 *          0x0C000000 ~ 0x0C0001BF  EEPROM 448B <- 升级请求标志（IAP 例程使用）
 *
 *          说明：
 *          1. Cortex-M0 无 VTOR，本芯片用 FLASH->INT_VEC_OFFSET 重映射中断向量表。
 *             手册要求：INT_VEC_OFFSET >= 0x100 时物理地址 0x08000000~0x080000FF
 *             不可访问，而 BOOT 跳转后 APP 会置 INT_VEC_OFFSET = 0x1000。
 *             因此这里把 .isr_vector 之后填充到 0x100，保证 BOOT 代码/数据
 *             全部落在 0x08000100 之后（跳转时序见 iap.c）。
 *          2. BOOT 只负责升级与跳转，面积宝贵，未使用的 printf/RTT 代码会被
 *             --gc-sections 自动裁掉；链接后可用 --print-memory-usage 查看
 *             FLASH 占用（建议留出 >= 0x100 余量）。
 *          3. EEPROM 区不参与升级，供 IAP 标志使用；boot/app 两份脚本中都保留
 *             该区定义以兼容 SDK 的 .eeprom 段约定（本工程未使用 .eeprom）。
 ******************************************************************************/

ENTRY(Reset_Handler)

/* 栈顶 = SRAM 末尾 */
_estack = ORIGIN(RAM) + LENGTH(RAM);

/* 堆与栈最小需求：本工程使用 bsp_heap(TLSF)，_Min_Heap_Size 置 0 由
 * bsp_heap 自行管理；栈预留 0x100 字节（仅 boot 升级流程使用）。 */
_Min_Heap_Size  = 0x0;
_Min_Stack_Size = 0x100;

/* 存储器定义：BOOT 只占 FLASH 前 4KB */
MEMORY
{
  FLASH (rx)  : ORIGIN = 0x08000000, LENGTH = 4K     /* BOOT 区：0x08000000~0x08000FFF */
  RAM   (xrw) : ORIGIN = 0x20000000, LENGTH = 2K     /* SRAM：0x20000000~0x200007FF */
  EEPROM (rx) : ORIGIN = 0x0C000000, LENGTH = 448    /* 硬件 EEPROM 模拟区（IAP 标志） */
}

SECTIONS
{
  /* 硬件 EEPROM 模拟段（SDK 约定，本工程未使用段内容） */
  .eeprom :
  {
    . = ALIGN(4);
    KEEP(*(.eeprom))
    . = ALIGN(4);
  } >EEPROM

  /* 中断向量表：必须位于 FLASH 起始 0x08000000。
   * 填充到 0x100 字节，保证后续 BOOT 代码位于 0x08000100 之后
   * （手册：INT_VEC_OFFSET>=0x100 时 0x08000000~0x080000FF 不可访问）。 */
  .isr_vector :
  {
    . = ALIGN(4);
    KEEP(*(.isr_vector))
    . = ALIGN(0x100);
  } >FLASH

  /* 代码段 */
  .text :
  {
    . = ALIGN(4);
    *(.text)
    *(.text*)
    . = ALIGN(4);
  } >FLASH

  /* 只读数据段 */
  .rodata :
  {
    . = ALIGN(4);
    *(.rodata)
    *(.rodata*)
    . = ALIGN(4);
  } >FLASH

  /* .data 段的加载地址（LMA）位于 FLASH，运行地址（VMA）位于 RAM */
  _sidata = LOADADDR(.data);

  .data :
  {
    . = ALIGN(4);
    _sdata = .;
    *(.data)
    *(.data*)
    . = ALIGN(4);
    _edata = .;
  } >RAM AT> FLASH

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

  /* 用户堆栈段：仅用于静态检查 RAM 是否够用 */
  ._user_heap_stack :
  {
    . = ALIGN(8);
    PROVIDE ( end = . );
    PROVIDE ( _end = . );
    . = . + _Min_Heap_Size;
    . = . + _Min_Stack_Size;
    . = ALIGN(8);
  } >RAM

  /* 丢弃 libc/libm/libgcc 中的重定位相关段（baremetal 由启动代码自己搬运） */
  /DISCARD/ :
  {
    libc.a ( * )
    libm.a ( * )
    libgcc.a ( * )
  }

  .ARM.attributes 0 : { *(.ARM.attributes) }
}
