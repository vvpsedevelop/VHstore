ENTRY(vh_payload_entry)
SECTIONS
{
  . = 0;
  .text : ALIGN(16) { KEEP(*(.text.vh_payload_entry)) *(.text .text.*) }
  .rodata : ALIGN(16) { *(.rodata .rodata.*) }
  .data : ALIGN(16) { *(.data .data.*) }
  /DISCARD/ : { *(.comment) *(.eh_frame) *(.note*) *(.llvm*) }
}
