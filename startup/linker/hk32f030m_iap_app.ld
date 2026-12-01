/*******************************************************************************
 * @file    hk32f030m_iap_app.ld
 * @brief   HK32F030M IAP 双区升级链接脚本 —— APP 区（12KB FLASH / 2KB SRAM）
 * @note    适用器件：HK32F030M（16KB FLASH / 2KB SRAM，硬件 EEPROM 448B）
 *
 *          双区布局（16KB FLASH 全部用于 boot + app）：
 *          0x08000000 ~ 0x08000FFF  BOOT 区  4KB  <- hk32f030m_iap_boot.ld
 *          0x08001000 ~ 0x08003FFF  APP  区  12KB <- 本脚本（示例 examples/41_iap_app）
 *          0x20000000 ~ 0x200007FF  SRAM  2KB  <- boot 与 app 共用
 *          0x0C000000 ~ 0x0C0001BF  EEPROM 448B <- 升级请求标志（IAP 例程使用）
 *
 *          说明：
 *          1. APP 的复位向量必须落在 APP 基址 0x08001000，因此这里 ORIGIN
 *             改为 0x08001000、LENGTH 改为 12K；BOOT 通过读取
 *             0x08001000（初始 MSP 值）/0x08001004（Reset_Handler）实现跳转。
 *          2. Cortex-M0 无 VTOR：APP 必须在 main() 开头把
 *             FLASH->INT_VEC_OFFSET 置为 0x1000（见 examples/41_iap_app/main.c），
 *             之后中断向量按 APP 基址 + 偏移取表；BOOT 跳转前也会代设一次。
 *          3. APP 区末尾 0x08004000 为 FLASH 物理结束，IAP 升级数据不得超过
 *             12KB，否则会覆盖到不存在的地址。
 ******************************************************************************/

ENTRY(Reset_Handler)

/* 栈顶 = SRAM 末尾 */
_estack = ORIGIN(RAM) + LENGTH(RAM);

/* 堆与栈最小需求：本工程使用 bsp_heap(TLSF)，_Min_Heap_Size 置 0 由
 * bsp_heap 自行管理；栈预留 0x100 字节。 */
_Min_Heap_Size  = 0x0;
_Min_Stack_Size = 0x100;

/* 存储器定义：APP 从 FLASH 偏移 0x1000 开始，长度 12KB */
MEMORY
{
  FLASH (rx)  : ORIGIN = 0x08001000, LENGTH = 12K    /* APP 区：0x08001000~0x08003FFF */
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

  /* 中断向量表：链接到 APP 基址 0x08001000，配合 FLASH->INT_VEC_OFFSET=0x1000 */
  .isr_vector :
  {
    . = ALIGN(4);
    KEEP(*(.isr_vector))
    . = ALIGN(4);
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
