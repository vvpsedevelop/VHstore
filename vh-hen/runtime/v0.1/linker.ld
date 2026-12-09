ENTRY(vh_payload_entry)
SECTIONS
{
  . = 0;
  .text : ALIGN(16)
  {
    KEEP(*(.text.vh_payload_entry))
    *(.text .text.*)
    *(.rodata .rodata.*)
    *(.data .data.*)
  }
  /DISCARD/ : { *(.comment) *(.eh_frame) *(.note*) *(.llvm*) }
}
ASSERT(SIZEOF(.text) > 0, "VH HEN payload is empty")
