ENTRY(main)
SECTIONS {
    . = 0x80000000;
    .text   : { *(.text*) }
    .rodata : { *(.rodata* .srodata*) }
    .data   : { *(.data* .sdata*) }
    .bss    : { *(.bss* .sbss*) }
}
