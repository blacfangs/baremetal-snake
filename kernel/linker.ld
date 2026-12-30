OUTPUT_FORMAT(elf32-i386)
ENTRY(_start)

SECTIONS
{
    . = 0x10000;                     /* KERNEL_ADDR in boot/layout.inc */
    .text   : { *(.text.entry) *(.text*) }
    .rodata : { *(.rodata*) }
    .data   : { *(.data*) }
    .bss    : { __bss_start = .; *(.bss*) *(COMMON) __bss_end = .; }
    /DISCARD/ : { *(.eh_frame) *(.comment) *(.note*) }

    .ctors  : { *(.ctors*) *(.init_array*) }
    ASSERT(SIZEOF(.ctors) == 0, "global constructors are not supported")
    ASSERT(_start == 0x10000, "kernel entry is not first")
    ASSERT(__bss_end <= 0x80000, "kernel collides with the stack region")
}
