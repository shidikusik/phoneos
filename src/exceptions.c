/* exceptions.c - C-level exception handlers. */
#include "kernel.h"

void handle_irq(void)
{
    uint32_t irq = gic_acknowledge();
    uint32_t id = irq & 0x3ff;

    /* ARM generic timer (PPI 14) on the QEMU virt board => INTID 30. */
    if (id == 30) {
        timer_irq();
    }

    if (id < 1020)
        gic_end_of_interrupt(irq);
}

void handle_sync(uint64_t esr, uint64_t elr)
{
    uint32_t ec = (uint32_t)((esr >> 26) & 0x3f);
    kprintf("\n[sync exception] ESR=0x%lx EC=0x%x ELR=0x%lx\n", esr, ec, elr);
    kprintf("System halted.\n");
    for (;;)
        wfi();
}

void handle_invalid(uint64_t reason, uint64_t esr, uint64_t elr)
{
    static const char *names[] = {
        "EL1t sync", "EL1t irq", "EL1t fiq", "EL1t serror",
        "EL0 sync",  "EL0 irq",  "EL0 fiq",  "EL0 serror",
    };
    const char *name = reason < 8 ? names[reason] : "unknown";
    kprintf("\n[invalid exception: %s] ESR=0x%lx ELR=0x%lx\n", name, esr, elr);
    kprintf("System halted.\n");
    for (;;)
        wfi();
}
