/* gic.c - GICv2 driver for the QEMU 'virt' board.
 *
 * virt places the GIC distributor at 0x08000000 and the CPU interface at
 * 0x08010000.
 */
#include "kernel.h"
#include "mmio.h"

#define GICD_BASE   0x08000000UL
#define GICC_BASE   0x08010000UL

/* Distributor registers */
#define GICD_CTLR        (GICD_BASE + 0x000)
#define GICD_ISENABLER   (GICD_BASE + 0x100)  /* per 32 IRQs */
#define GICD_IPRIORITYR  (GICD_BASE + 0x400)  /* per 4 IRQs */
#define GICD_ITARGETSR   (GICD_BASE + 0x800)  /* per 4 IRQs */
#define GICD_ICFGR       (GICD_BASE + 0xc00)

/* CPU interface registers */
#define GICC_CTLR        (GICC_BASE + 0x000)
#define GICC_PMR         (GICC_BASE + 0x004)
#define GICC_IAR         (GICC_BASE + 0x00c)
#define GICC_EOIR        (GICC_BASE + 0x010)

void gic_init(void)
{
    /* Enable the distributor. */
    mmio_write32(GICD_CTLR, 1);

    /* Accept all interrupt priorities and enable the CPU interface. */
    mmio_write32(GICC_PMR, 0xff);
    mmio_write32(GICC_CTLR, 1);
}

void gic_enable_irq(uint32_t irq)
{
    uint32_t reg = irq / 32;
    uint32_t bit = irq % 32;
    mmio_write32(GICD_ISENABLER + reg * 4, (1u << bit));

    /* Highest priority (0) so it is always above the PMR threshold. */
    uintptr_t prio = GICD_IPRIORITYR + (irq & ~3u);
    uint32_t v = mmio_read32(prio);
    v &= ~(0xffu << ((irq % 4) * 8));
    mmio_write32(prio, v);

    /* Route SPIs to CPU 0 (ITARGETSR is read-only/banked for PPIs/SGIs). */
    if (irq >= 32) {
        uintptr_t targ = GICD_ITARGETSR + (irq & ~3u);
        uint32_t t = mmio_read32(targ);
        t |= (1u << ((irq % 4) * 8));
        mmio_write32(targ, t);
    }
}

uint32_t gic_acknowledge(void)
{
    return mmio_read32(GICC_IAR);
}

void gic_end_of_interrupt(uint32_t irq)
{
    mmio_write32(GICC_EOIR, irq);
}
