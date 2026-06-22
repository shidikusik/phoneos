/* kprintf.c - tiny formatted output over the UART.
 * Supports: %c %s %d %u %x %p %% and width-zero padding like %08x.
 */
#include "kernel.h"

/* Freestanding varargs via compiler builtins (avoids needing <stdarg.h>
 * while building with -nostdinc). */
typedef __builtin_va_list va_list;
#define va_start(ap, last) __builtin_va_start(ap, last)
#define va_arg(ap, type)   __builtin_va_arg(ap, type)
#define va_end(ap)         __builtin_va_end(ap)

void kputs(const char *s)
{
    while (*s)
        uart_putc(*s++);
}

static void print_uint(uint64_t value, unsigned base, bool upper,
                       int pad, char padc)
{
    char buf[32];
    const char *digits = upper ? "0123456789ABCDEF" : "0123456789abcdef";
    int i = 0;

    if (value == 0)
        buf[i++] = '0';
    while (value) {
        buf[i++] = digits[value % base];
        value /= base;
    }
    while (i < pad)
        buf[i++] = padc;
    while (i--)
        uart_putc(buf[i]);
}

static void print_int(int64_t value, int pad, char padc)
{
    if (value < 0) {
        uart_putc('-');
        if (pad > 0)
            pad--;
        print_uint((uint64_t)(-value), 10, false, pad, padc);
    } else {
        print_uint((uint64_t)value, 10, false, pad, padc);
    }
}

void kprintf(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);

    for (const char *p = fmt; *p; p++) {
        if (*p != '%') {
            uart_putc(*p);
            continue;
        }

        p++;
        char padc = ' ';
        int pad = 0;

        if (*p == '0') {
            padc = '0';
            p++;
        }
        while (*p >= '0' && *p <= '9') {
            pad = pad * 10 + (*p - '0');
            p++;
        }

        switch (*p) {
        case 'c':
            uart_putc((char)va_arg(ap, int));
            break;
        case 's': {
            const char *s = va_arg(ap, const char *);
            if (!s)
                s = "(null)";
            kputs(s);
            break;
        }
        case 'd':
            print_int(va_arg(ap, int), pad, padc);
            break;
        case 'l':
            /* handle %ld / %lu / %lx */
            p++;
            if (*p == 'u')
                print_uint(va_arg(ap, uint64_t), 10, false, pad, padc);
            else if (*p == 'x')
                print_uint(va_arg(ap, uint64_t), 16, false, pad, padc);
            else
                print_int(va_arg(ap, int64_t), pad, padc);
            break;
        case 'u':
            print_uint(va_arg(ap, unsigned int), 10, false, pad, padc);
            break;
        case 'x':
            print_uint(va_arg(ap, unsigned int), 16, false, pad, padc);
            break;
        case 'X':
            print_uint(va_arg(ap, unsigned int), 16, true, pad, padc);
            break;
        case 'p':
            kputs("0x");
            print_uint((uint64_t)va_arg(ap, void *), 16, false, 16, '0');
            break;
        case '%':
            uart_putc('%');
            break;
        default:
            uart_putc('%');
            uart_putc(*p);
            break;
        }
    }

    va_end(ap);
}
