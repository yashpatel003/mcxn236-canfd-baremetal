/*
 * mcxn236_flash.ld - hand-written linker script for MCXN236 (run from internal flash).
 *
 *   FLASH 1 MB   @ 0x0000_0000  : vector table, code, constants, .data initial values
 *   RAM   224 KB @ 0x2000_0000  : .data, .bss, stack (at the top, grows down)
 *
 * RAM size is 224 KB (0x38000) because startup.c turns RAM ECC off, as NXP does.
 */
ENTRY(Reset_Handler)

STACK_SIZE = 0x800;   /* 2 KB main stack; MSPLIM traps an overflow */

MEMORY
{
  FLASH (rx)  : ORIGIN = 0x00000000, LENGTH = 0x00100000
  RAM   (rwx) : ORIGIN = 0x20000000, LENGTH = 0x00038000
}

SECTIONS
{
  /* Vector table must be first in flash: the boot ROM reads SP/PC from 0x0. */
  .isr_vector :
  {
    KEEP(*(.isr_vector))
  } > FLASH

  .text :
  {
    . = ALIGN(4);
    *(.text*)
    *(.rodata*)
    . = ALIGN(4);
  } > FLASH

  /* Unwind tables (libgcc may bring some in). */
  .ARM.exidx :
  {
    *(.ARM.exidx* .gnu.linkonce.armexidx.*)
  } > FLASH

  /* .data lives in RAM but its initial values are stored in flash (AT > FLASH). */
  .data :
  {
    . = ALIGN(4);
    __data_start__ = .;
    *(.data*)
    . = ALIGN(4);
    __data_end__ = .;
  } > RAM AT > FLASH
  __data_load__ = LOADADDR(.data);

  .bss (NOLOAD) :
  {
    . = ALIGN(4);
    __bss_start__ = .;
    *(.bss*)
    *(COMMON)
    . = ALIGN(4);
    __bss_end__ = .;
  } > RAM

  /* Stack at the very top of RAM. */
  __StackTop   = ORIGIN(RAM) + LENGTH(RAM);
  __StackLimit = __StackTop - STACK_SIZE;
  ASSERT(__bss_end__ <= __StackLimit, "RAM overflow: .data + .bss collide with the stack")

  .ARM.attributes 0 : { *(.ARM.attributes) }
}
