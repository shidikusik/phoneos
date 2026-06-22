/* boot.S - AArch64 entry point.
 *
 * Responsibilities:
 *   - park all secondary CPU cores
 *   - drop to EL1 if we were entered at EL2
 *   - install the boot stack
 *   - zero the BSS
 *   - install the exception vector table
 *   - hand control to kmain()
 */

.section ".text.boot"
.global _start

_start:
    /* Only the primary core (affinity 0) continues; park the rest. */
    mrs     x0, mpidr_el1
    and     x0, x0, #0xff
    cbnz    x0, park_core

    /* Determine the current exception level. */
    mrs     x0, CurrentEL
    lsr     x0, x0, #2
    cmp     x0, #2
    b.eq    drop_to_el1
    cmp     x0, #1
    b.eq    el1_entry
    /* Anything else (EL3) is unexpected on QEMU virt; just park. */
    b       park_core

drop_to_el1:
    /* EL1 executes in AArch64. */
    mov     x0, #(1 << 31)
    msr     hcr_el2, x0

    /* Sane reset value for SCTLR_EL1 (MMU/caches off). */
    mov     x0, #0x0800
    movk    x0, #0x30d0, lsl #16
    msr     sctlr_el1, x0

    /* Return into EL1h with D,A,I,F masked. */
    mov     x0, #0x3c5
    msr     spsr_el2, x0
    adr     x0, el1_entry
    msr     elr_el2, x0
    eret

el1_entry:
    /* Set up the stack pointer. */
    ldr     x0, =__stack_top
    mov     sp, x0

    /* Zero the BSS section. */
    ldr     x0, =__bss_start
    ldr     x1, =__bss_end
1:  cmp     x0, x1
    b.hs    2f
    str     xzr, [x0], #8
    b       1b
2:

    /* Install the exception vector table. */
    ldr     x0, =vector_table
    msr     vbar_el1, x0
    isb

    /* Into C. */
    bl      kmain

park_core:
    wfe
    b       park_core
