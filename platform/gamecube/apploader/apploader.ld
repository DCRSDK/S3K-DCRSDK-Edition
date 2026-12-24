/* Flat binary loaded by the IPL at 0x81200000; apploader_entry must be the first instruction. */
OUTPUT_ARCH(powerpc:common)
ENTRY(apploader_entry)
SECTIONS {
    . = 0x81200000;
    .text : { *(.text.entry) *(.text .text.*) }
    .rodata : { *(.rodata .rodata.*) }
    .data : { *(.data .data.* .sdata .sdata.*) }
    .bss : { *(.bss .bss.* .sbss .sbss.* COMMON) }
    /DISCARD/ : { *(.comment) *(.eh_frame) *(.note*) }
}
