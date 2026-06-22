/* shell.c - a tiny interactive shell over the UART. */
#include "kernel.h"

#define LINE_MAX 128

static void psci_reset(void)
{
    register uint64_t x0 __asm__("x0") = 0x84000009; /* SYSTEM_RESET */
    __asm__ volatile("hvc #0" : "+r"(x0) :: "memory");
}

static void cmd_help(void)
{
    kputs(
        "Commands:\n"
        "  help            show this help\n"
        "  about           about phoneOS\n"
        "  clear           clear the screen\n"
        "  echo <text>     print text\n"
        "  ticks           timer tick count\n"
        "  uptime          seconds since boot\n"
        "  home            redraw the home screen (framebuffer)\n"
        "  meminfo         kernel memory layout\n"
        "  reboot          restart the machine (PSCI)\n");
}

static void cmd_about(void)
{
    kputs(
        "phoneOS - a bare-metal AArch64 hobby kernel\n"
        "Runs on the QEMU 'virt' board; structured for real ARM SoCs.\n"
        "Features: PL011 UART, GICv2, generic timer, ramfb framebuffer.\n");
}

static void cmd_meminfo(void)
{
    extern char __kernel_start[], __kernel_end[], __bss_start[], __bss_end[];
    kprintf("kernel : %p - %p (%lu KiB)\n",
            (void *)__kernel_start, (void *)__kernel_end,
            ((uint64_t)(__kernel_end - __kernel_start)) / 1024);
    kprintf("bss    : %p - %p\n", (void *)__bss_start, (void *)__bss_end);
}

static void execute(char *line)
{
    while (*line == ' ')
        line++;
    if (*line == 0)
        return;

    if (strcmp(line, "help") == 0) {
        cmd_help();
    } else if (strcmp(line, "about") == 0) {
        cmd_about();
    } else if (strcmp(line, "clear") == 0) {
        kputs("\033[2J\033[H");
    } else if (strncmp(line, "echo ", 5) == 0) {
        kputs(line + 5);
        uart_putc('\n');
    } else if (strcmp(line, "echo") == 0) {
        uart_putc('\n');
    } else if (strcmp(line, "ticks") == 0) {
        kprintf("ticks: %lu\n", timer_ticks());
    } else if (strcmp(line, "uptime") == 0) {
        kprintf("uptime: %lu s\n", timer_ticks() / 100);
    } else if (strcmp(line, "home") == 0) {
        if (fb_available()) {
            homescreen_draw();
            kputs("home screen redrawn on the framebuffer.\n");
        } else {
            kputs("no framebuffer (start QEMU with -device ramfb).\n");
        }
    } else if (strcmp(line, "meminfo") == 0) {
        cmd_meminfo();
    } else if (strcmp(line, "reboot") == 0) {
        kputs("rebooting...\n");
        psci_reset();
    } else {
        kprintf("unknown command: %s (try 'help')\n", line);
    }
}

void shell_run(void)
{
    char line[LINE_MAX];
    size_t len = 0;

    kputs("\nphoneOS shell - type 'help'\n");
    kputs("phoneOS> ");

    for (;;) {
        int ci = uart_getc();
        if (ci < 0)
            continue;
        char c = (char)ci;

        if (c == '\r' || c == '\n') {
            uart_putc('\n');
            line[len] = 0;
            execute(line);
            len = 0;
            kputs("phoneOS> ");
        } else if (c == 0x7f || c == 0x08) { /* backspace */
            if (len > 0) {
                len--;
                kputs("\b \b");
            }
        } else if (len < LINE_MAX - 1 && c >= 0x20 && c < 0x7f) {
            line[len++] = c;
            uart_putc(c);
        }
    }
}
