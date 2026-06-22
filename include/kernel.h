#ifndef PHONEOS_KERNEL_H
#define PHONEOS_KERNEL_H

#include "types.h"

/* --- string / mem utilities (string.c) --- */
void   *memset(void *dst, int c, size_t n);
void   *memcpy(void *dst, const void *src, size_t n);
size_t  strlen(const char *s);
int     strcmp(const char *a, const char *b);
int     strncmp(const char *a, const char *b, size_t n);

/* --- UART (uart.c) --- */
void uart_init(void);
void uart_putc(char c);
int  uart_getc(void);          /* blocking */
int  uart_getc_nonblock(void); /* -1 if no byte available */

/* --- formatted output (kprintf.c) --- */
void kputs(const char *s);
void kprintf(const char *fmt, ...);

/* --- exception handling (exceptions.c) --- */
void handle_sync(uint64_t esr, uint64_t elr);
void handle_irq(void);
void handle_invalid(uint64_t reason, uint64_t esr, uint64_t elr);

/* --- GIC (gic.c) --- */
void gic_init(void);
void gic_enable_irq(uint32_t irq);
uint32_t gic_acknowledge(void);
void gic_end_of_interrupt(uint32_t irq);

/* --- timer (timer.c) --- */
void     timer_init(uint32_t hz);
void     timer_irq(void);
uint64_t timer_ticks(void);

/* --- framebuffer (fb.c) --- */
bool     fb_init(uint32_t width, uint32_t height);
void     fb_clear(uint32_t color);
void     fb_fill_rect(int x, int y, int w, int h, uint32_t color);
void     fb_draw_char(int x, int y, char c, uint32_t fg, uint32_t bg);
void     fb_draw_text(int x, int y, const char *s, uint32_t fg, uint32_t bg);
void     fb_draw_text_scaled(int x, int y, const char *s, uint32_t fg, uint32_t bg, int scale);
uint32_t fb_width(void);
uint32_t fb_height(void);
bool     fb_available(void);

/* --- home screen / UI (homescreen.c) --- */
void homescreen_draw(void);

/* --- shell (shell.c) --- */
void shell_run(void);

/* CPU helpers */
static inline void enable_irqs(void)  { __asm__ volatile("msr daifclr, #2" ::: "memory"); }
static inline void disable_irqs(void) { __asm__ volatile("msr daifset, #2" ::: "memory"); }
static inline void wfi(void)          { __asm__ volatile("wfi"); }

#endif /* PHONEOS_KERNEL_H */
