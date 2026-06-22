/* timer.c - ARM generic timer (EL1 physical timer, PPI 14 / INTID 30). */
#include "kernel.h"

static volatile uint64_t g_ticks;
static uint64_t g_interval;   /* counter ticks between firings */

static inline uint64_t read_cntfrq(void)
{
    uint64_t v;
    __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(v));
    return v;
}

static inline uint64_t read_cntpct(void)
{
    uint64_t v;
    __asm__ volatile("mrs %0, cntpct_el0" : "=r"(v));
    return v;
}

static inline void write_cval(uint64_t v)
{
    __asm__ volatile("msr cntp_cval_el0, %0" :: "r"(v));
}

static inline void enable_timer(void)
{
    /* CNTP_CTL_EL0: ENABLE=1, IMASK=0 */
    uint64_t v = 1;
    __asm__ volatile("msr cntp_ctl_el0, %0" :: "r"(v));
}

void timer_init(uint32_t hz)
{
    uint64_t freq = read_cntfrq();
    g_interval = freq / hz;
    g_ticks = 0;

    gic_enable_irq(30);          /* EL1 physical timer PPI */
    write_cval(read_cntpct() + g_interval);
    enable_timer();
}

void timer_irq(void)
{
    g_ticks++;
    write_cval(read_cntpct() + g_interval);
}

uint64_t timer_ticks(void)
{
    return g_ticks;
}
