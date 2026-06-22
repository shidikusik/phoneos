/* kmain.c - C entry point. Brings up subsystems then runs the shell. */
#include "kernel.h"

static void banner(void)
{
    kputs("\n");
    kputs("  ____  _                  ___  ____\n");
    kputs(" |  _ \\| |__   ___  _ __  / _ \\/ ___|\n");
    kputs(" | |_) | '_ \\ / _ \\| '_ \\| | | \\___ \\\n");
    kputs(" |  __/| | | | (_) | | | | |_| |___) |\n");
    kputs(" |_|   |_| |_|\\___/|_| |_|\\___/|____/\n");
    kputs("\n  bare-metal AArch64 hobby OS\n\n");
}

void kmain(void)
{
    uart_init();
    banner();

    kputs("[boot] UART up\n");

    gic_init();
    kputs("[boot] GICv2 initialised\n");

    timer_init(100);          /* 100 Hz tick */
    kputs("[boot] generic timer @ 100 Hz\n");

    enable_irqs();
    kputs("[boot] interrupts enabled\n");

    if (fb_init(480, 800)) {
        homescreen_draw();
        kputs("[boot] framebuffer 480x800 (ramfb) - home screen drawn\n");
    } else {
        kputs("[boot] no framebuffer (run QEMU with -device ramfb)\n");
    }

    kputs("[boot] ready\n");

    shell_run();

    for (;;)
        wfi();
}
