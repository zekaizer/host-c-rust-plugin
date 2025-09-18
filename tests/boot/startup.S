// Bare metal boot sequence for ARM AArch64
// QEMU virt machine entry point

.section .text._start
.global _start

_start:
    // Set stack pointer
    // Stack starts at end of RAM (0x40004000)
    ldr x0, =0x40004000
    mov sp, x0

    // Clear BSS section
    ldr x0, =_bss_start
    ldr x1, =_bss_end
    sub x2, x1, x0    // Calculate size
    cbz x2, 2f        // Skip if size is 0

1:
    strb wzr, [x0], #1
    subs x2, x2, #1
    b.ne 1b

2:
    // Initialize CPU state
    // Disable interrupts
    msr daifset, #0xf

    // Set up exception level
    mrs x0, CurrentEL
    and x0, x0, #0xC
    cmp x0, #0xC
    b.eq el3_entry
    cmp x0, #0x8
    b.eq el2_entry
    b el1_entry

el3_entry:
    // Configure EL3
    mov x0, #0x531      // RES1 bits | NS | HCE
    msr scr_el3, x0
    mov x0, #0x3C5      // D | A | I | F | EL1h
    msr spsr_el3, x0
    adr x0, el1_entry
    msr elr_el3, x0
    eret

el2_entry:
    // Configure EL2
    mov x0, #0x80000000
    msr hcr_el2, x0
    mov x0, #0x3C5      // D | A | I | F | EL1h
    msr spsr_el2, x0
    adr x0, el1_entry
    msr elr_el2, x0
    eret

el1_entry:
    // Set up system registers for EL1
    // Enable FP/SIMD
    mov x0, #(3 << 20)
    msr cpacr_el1, x0

    // Set SCTLR_EL1 (System Control Register)
    // Disable MMU, caches for now
    mov x0, #0x0
    msr sctlr_el1, x0

    // Jump to C main
    bl main_app

    // If main returns, halt
halt:
    wfi
    b halt

// Exception vectors (minimal)
.align 11
.global vectors
vectors:
    // Synchronous EL1t
    .align 7
    b halt
    // IRQ EL1t
    .align 7
    b halt
    // FIQ EL1t
    .align 7
    b halt
    // Error EL1t
    .align 7
    b halt

    // Synchronous EL1h
    .align 7
    b halt
    // IRQ EL1h
    .align 7
    b halt
    // FIQ EL1h
    .align 7
    b halt
    // Error EL1h
    .align 7
    b halt

    // Fill remaining vectors with halt
    .align 7
    b halt
    .align 7
    b halt
    .align 7
    b halt
    .align 7
    b halt

    .align 7
    b halt
    .align 7
    b halt
    .align 7
    b halt
    .align 7
    b halt
