/* STM32F407VET6 (LQFP100): 512 KiB flash, 112+16 KiB contiguous SRAM. */
ENTRY(Reset_Handler)
MEMORY {
  FLASH (rx) : ORIGIN = 0x08000000, LENGTH = 512K
  RAM (rwx) : ORIGIN = 0x20000000, LENGTH = 128K
}
/* 64 KiB of additional CCM RAM at 0x10000000 is not used here. */
_estack = ORIGIN(RAM)+LENGTH(RAM);
SECTIONS {
 .isr_vector : { KEEP(*(.isr_vector)) } > FLASH
 ASSERT(SIZEOF(.isr_vector) == 392, "STM32F407 vector table must contain 98 entries")
 .text : { *(.text*) *(.rodata*) . = ALIGN(4); } > FLASH
 .ARM.exidx : { *(.ARM.exidx*) } > FLASH
 .data : {
   . = ALIGN(4); _sdata = ABSOLUTE(.); *(.data*) . = ALIGN(4); _edata = ABSOLUTE(.);
 } > RAM AT> FLASH
 _sidata = LOADADDR(.data);
 .bss (NOLOAD) : {
   . = ALIGN(4); _sbss = ABSOLUTE(.); *(.bss*) *(COMMON) . = ALIGN(4); _ebss = ABSOLUTE(.);
 } > RAM
 ASSERT(_ebss+2048 <= _estack, "Not enough stack space")
 /DISCARD/ : { *(.note.GNU-stack) *(.comment) }
}
