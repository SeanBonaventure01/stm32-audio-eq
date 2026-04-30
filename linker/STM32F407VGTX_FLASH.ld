/*
******************************************************************************
**
** @file        : STM32F407VGTX_FLASH.ld
**
** @brief       : Linker script for STM32F407VGTx
**                      1024Kbytes ROM  (Flash @ 0x0800 0000)
**                        64Kbytes CCMRAM (@ 0x1000 0000)
**                       128Kbytes RAM   (SRAM  @ 0x2000 0000)
**
**  Derived from the STM32CubeIDE-generated template. The /DISCARD/ section
**  has been removed so that newlib-nano (--specs=nano.specs) and libgcc
**  symbols are resolved normally during the final link step.
**
******************************************************************************
*/

/* Entry Point */
ENTRY(Reset_Handler)

/* Highest address of the user mode stack */
_estack = ORIGIN(RAM) + LENGTH(RAM);

_Min_Heap_Size  = 0x400;   /* 1 KB minimum heap  */
_Min_Stack_Size = 0x800;   /* 2 KB minimum stack */

/* Memories definition */
MEMORY
{
  CCMRAM  (xrw)  : ORIGIN = 0x10000000, LENGTH = 64K
  RAM     (xrw)  : ORIGIN = 0x20000000, LENGTH = 128K
  ROM     (rx)   : ORIGIN = 0x08000000, LENGTH = 1024K
}

/* Sections */
SECTIONS
{
  /* Vector table – must be first in ROM */
  .isr_vector :
  {
    . = ALIGN(4);
    KEEP(*(.isr_vector))
    . = ALIGN(4);
  } >ROM

  /* Code and read-only data */
  .text :
  {
    . = ALIGN(4);
    *(.text)
    *(.text*)
    *(.glue_7)
    *(.glue_7t)
    *(.eh_frame)
    KEEP(*(.init))
    KEEP(*(.fini))
    . = ALIGN(4);
    _etext = .;
  } >ROM

  .rodata :
  {
    . = ALIGN(4);
    *(.rodata)
    *(.rodata*)
    . = ALIGN(4);
  } >ROM

  .ARM.extab (READONLY) :
  {
    . = ALIGN(4);
    *(.ARM.extab* .gnu.linkonce.armextab.*)
    . = ALIGN(4);
  } >ROM

  .ARM (READONLY) :
  {
    . = ALIGN(4);
    __exidx_start = .;
    *(.ARM.exidx*)
    __exidx_end = .;
    . = ALIGN(4);
  } >ROM

  .preinit_array (READONLY) :
  {
    . = ALIGN(4);
    PROVIDE_HIDDEN(__preinit_array_start = .);
    KEEP(*(.preinit_array*))
    PROVIDE_HIDDEN(__preinit_array_end = .);
    . = ALIGN(4);
  } >ROM

  .init_array (READONLY) :
  {
    . = ALIGN(4);
    PROVIDE_HIDDEN(__init_array_start = .);
    KEEP(*(SORT(.init_array.*)))
    KEEP(*(.init_array*))
    PROVIDE_HIDDEN(__init_array_end = .);
    . = ALIGN(4);
  } >ROM

  .fini_array (READONLY) :
  {
    . = ALIGN(4);
    PROVIDE_HIDDEN(__fini_array_start = .);
    KEEP(*(SORT(.fini_array.*)))
    KEEP(*(.fini_array*))
    PROVIDE_HIDDEN(__fini_array_end = .);
    . = ALIGN(4);
  } >ROM

  /* Load address of .data – used by startup to copy to RAM */
  _sidata = LOADADDR(.data);

  /* Initialised data: stored in ROM, copied to RAM at startup */
  .data :
  {
    . = ALIGN(4);
    _sdata = .;
    *(.data)
    *(.data*)
    *(.RamFunc)
    *(.RamFunc*)
    . = ALIGN(4);
    _edata = .;
  } >RAM AT> ROM

  /* CCM-RAM section – placed in Core-Coupled Memory for low-latency access */
  _siccmram = LOADADDR(.ccmram);
  .ccmram :
  {
    . = ALIGN(4);
    _sccmram = .;
    *(.ccmram)
    *(.ccmram*)
    . = ALIGN(4);
    _eccmram = .;
  } >CCMRAM AT> ROM

  /* Uninitialised data: zeroed at startup */
  . = ALIGN(4);
  .bss :
  {
    _sbss = .;
    __bss_start__ = _sbss;
    *(.bss)
    *(.bss*)
    *(COMMON)
    . = ALIGN(4);
    _ebss = .;
    __bss_end__ = _ebss;
  } >RAM

  /* Heap and stack size check */
  ._user_heap_stack :
  {
    . = ALIGN(8);
    PROVIDE(end   = .);
    PROVIDE(_end  = .);
    . = . + _Min_Heap_Size;
    . = . + _Min_Stack_Size;
    . = ALIGN(8);
  } >RAM

  .ARM.attributes 0 : { *(.ARM.attributes) }
}
