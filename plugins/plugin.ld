/* Linker script for bare metal plugins (Position Independent Code) */

OUTPUT_FORMAT("elf64-littleaarch64", "elf64-bigaarch64", "elf64-littleaarch64")
OUTPUT_ARCH(aarch64)

MEMORY
{
    /* Plugin memory region - 2KB max per plugin */
    PLUGIN (rwx) : ORIGIN = 0x0, LENGTH = 2K
}

SECTIONS
{
    . = 0x0;

    /* Code section - position independent */
    .text : {
        _text_start = .;
        KEEP(*(.text._start))
        KEEP(*(.text.plugin_init))
        KEEP(*(.text.plugin_execute))
        KEEP(*(.text.plugin_shutdown))
        KEEP(*(.text.plugin_*))
        *(.text .text.*)
        *(.rodata .rodata.*)
        _text_end = .;
    } > PLUGIN

    /* Data section */
    .data : ALIGN(8) {
        _data_start = .;
        *(.data .data.*)
        _data_end = .;
    } > PLUGIN

    /* BSS section */
    .bss : ALIGN(8) {
        _bss_start = .;
        *(.bss .bss.*)
        *(COMMON)
        _bss_end = .;
    } > PLUGIN

    /* GOT and PLT for PIC */
    .got : ALIGN(8) {
        _got_start = .;
        *(.got)
        *(.got.plt)
        _got_end = .;
    } > PLUGIN

    /* Export table */
    .exports : ALIGN(8) {
        _exports_start = .;
        KEEP(*(.exports))
        _exports_end = .;
    } > PLUGIN

    /* Stack (if needed) */
    .stack : ALIGN(16) {
        _stack_start = .;
        . = . + 0x100;  /* 256 bytes stack */
        _stack_end = .;
    } > PLUGIN

    /* Discard sections */
    /DISCARD/ : {
        *(.comment)
        *(.note*)
        *(.eh_frame*)
        *(.debug*)
        *(.ARM.*)
    }
}

/* Export symbols for plugin use */
PROVIDE(_plugin_start = 0x0);
PROVIDE(_plugin_size = SIZEOF(.text) + SIZEOF(.data) + SIZEOF(.bss));
PROVIDE(_code_size = SIZEOF(.text));
PROVIDE(_data_size = SIZEOF(.data));

/* Ensure plugin fits in 2KB */
ASSERT((_plugin_size <= 2048), "Plugin exceeds 2KB limit!")