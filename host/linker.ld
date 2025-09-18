/* Linker script for bare metal host */

OUTPUT_FORMAT("elf64-littleaarch64", "elf64-bigaarch64", "elf64-littleaarch64")
OUTPUT_ARCH(aarch64)
ENTRY(_start)

MEMORY
{
    /* QEMU virt machine memory layout */
    /* Total 16KB for entire system */
    ROM (rx)  : ORIGIN = 0x40000000, LENGTH = 8K   /* Host code */
    RAM (rwx) : ORIGIN = 0x40002000, LENGTH = 8K   /* Plugin slots + data */
}

SECTIONS
{
    /* Code section */
    .text : {
        _text_start = .;
        *(.text._start)      /* Entry point first */
        *(.text .text.*)
        *(.rodata .rodata.*)
        _text_end = .;
    } > ROM

    /* Data section */
    .data : {
        _data_start = .;
        *(.data .data.*)
        _data_end = .;
    } > RAM AT > ROM

    /* BSS section */
    .bss : {
        _bss_start = .;
        *(.bss .bss.*)
        *(COMMON)
        _bss_end = .;
    } > RAM

    /* Stack */
    .stack : {
        _stack_start = .;
        . = . + 0x800;   /* 2KB stack */
        _stack_end = .;
    } > RAM

    /* Plugin memory (2KB for 2 slots) */
    .plugins : ALIGN(16) {
        _plugins_start = .;
        . = . + 0x800;   /* 2KB */
        _plugins_end = .;
    } > RAM

    /* Debug sections (not loaded) */
    /DISCARD/ : {
        *(.comment)
        *(.note*)
        *(.eh_frame*)
        *(.debug*)
    }
}

/* Export symbols */
PROVIDE(_heap_start = _bss_end);
PROVIDE(_heap_end = _stack_start);

/* Ensure we fit in 16KB */
ASSERT((_text_end - _text_start) <= 8192, "Host code exceeds 8KB!")
ASSERT((_plugins_end - _data_start) <= 8192, "RAM usage exceeds 8KB!")