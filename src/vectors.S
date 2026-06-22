/* vectors.S - AArch64 exception vector table.
 *
 * The table must be 2 KiB aligned and each of the 16 entries occupies
 * 0x80 bytes. We save the full general-purpose register state, call into
 * C, then restore and eret.
 */

.macro save_regs
    sub     sp, sp, #256
    stp     x0,  x1,  [sp, #16 * 0]
    stp     x2,  x3,  [sp, #16 * 1]
    stp     x4,  x5,  [sp, #16 * 2]
    stp     x6,  x7,  [sp, #16 * 3]
    stp     x8,  x9,  [sp, #16 * 4]
    stp     x10, x11, [sp, #16 * 5]
    stp     x12, x13, [sp, #16 * 6]
    stp     x14, x15, [sp, #16 * 7]
    stp     x16, x17, [sp, #16 * 8]
    stp     x18, x19, [sp, #16 * 9]
    stp     x20, x21, [sp, #16 * 10]
    stp     x22, x23, [sp, #16 * 11]
    stp     x24, x25, [sp, #16 * 12]
    stp     x26, x27, [sp, #16 * 13]
    stp     x28, x29, [sp, #16 * 14]
    str     x30,      [sp, #16 * 15]
.endm

.macro restore_regs
    ldp     x0,  x1,  [sp, #16 * 0]
    ldp     x2,  x3,  [sp, #16 * 1]
    ldp     x4,  x5,  [sp, #16 * 2]
    ldp     x6,  x7,  [sp, #16 * 3]
    ldp     x8,  x9,  [sp, #16 * 4]
    ldp     x10, x11, [sp, #16 * 5]
    ldp     x12, x13, [sp, #16 * 6]
    ldp     x14, x15, [sp, #16 * 7]
    ldp     x16, x17, [sp, #16 * 8]
    ldp     x18, x19, [sp, #16 * 9]
    ldp     x20, x21, [sp, #16 * 10]
    ldp     x22, x23, [sp, #16 * 11]
    ldp     x24, x25, [sp, #16 * 12]
    ldp     x26, x27, [sp, #16 * 13]
    ldp     x28, x29, [sp, #16 * 14]
    ldr     x30,      [sp, #16 * 15]
    add     sp, sp, #256
.endm

/* One vector slot: branch to handler, padded to 0x80. */
.macro ventry label
    .align  7
    b       \label
.endm

.section ".text"
.align 11
.global vector_table
vector_table:
    /* Current EL with SP_EL0 */
    ventry  el1_sync_invalid    /* Synchronous */
    ventry  el1_irq_invalid     /* IRQ */
    ventry  el1_fiq_invalid     /* FIQ */
    ventry  el1_err_invalid     /* SError */

    /* Current EL with SP_ELx */
    ventry  el1_sync            /* Synchronous */
    ventry  el1_irq             /* IRQ */
    ventry  el1_fiq_invalid     /* FIQ */
    ventry  el1_err_invalid     /* SError */

    /* Lower EL, AArch64 */
    ventry  el0_sync_invalid
    ventry  el0_irq_invalid
    ventry  el0_fiq_invalid
    ventry  el0_err_invalid

    /* Lower EL, AArch32 */
    ventry  el0_sync_invalid
    ventry  el0_irq_invalid
    ventry  el0_fiq_invalid
    ventry  el0_err_invalid

el1_sync:
    save_regs
    mrs     x0, esr_el1
    mrs     x1, elr_el1
    bl      handle_sync
    restore_regs
    eret

el1_irq:
    save_regs
    bl      handle_irq
    restore_regs
    eret

/* All unexpected vectors route here with a distinguishing reason code. */
el1_sync_invalid:
    save_regs
    mov     x0, #0
    b       bad_exception_common
el1_irq_invalid:
    save_regs
    mov     x0, #1
    b       bad_exception_common
el1_fiq_invalid:
    save_regs
    mov     x0, #2
    b       bad_exception_common
el1_err_invalid:
    save_regs
    mov     x0, #3
    b       bad_exception_common
el0_sync_invalid:
    save_regs
    mov     x0, #4
    b       bad_exception_common
el0_irq_invalid:
    save_regs
    mov     x0, #5
    b       bad_exception_common
el0_fiq_invalid:
    save_regs
    mov     x0, #6
    b       bad_exception_common
el0_err_invalid:
    save_regs
    mov     x0, #7
    b       bad_exception_common

bad_exception_common:
    mrs     x1, esr_el1
    mrs     x2, elr_el1
    bl      handle_invalid
    restore_regs
    eret
