/* uart.c - PL011 UART driver for the QEMU 'virt' board.
 *
 * The PL011 lives at 0x09000000 on virt. QEMU has it preconfigured, but we
 * set the baud divisors and line control anyway so the same code works on
 * real PL011-equipped hardware.
 */
#include "kernel.h"
#include "mmio.h"

#define UART0_BASE   0x09000000UL

#define UART_DR      (UART0_BASE + 0x00)  /* Data */
#define UART_FR      (UART0_BASE + 0x18)  /* Flag */
#define UART_IBRD    (UART0_BASE + 0x24)  /* Integer baud rate */
#define UART_FBRD    (UART0_BASE + 0x28)  /* Fractional baud rate */
#define UART_LCRH    (UART0_BASE + 0x2c)  /* Line control */
#define UART_CR      (UART0_BASE + 0x30)  /* Control */
#define UART_IMSC    (UART0_BASE + 0x38)  /* Interrupt mask */

#define FR_TXFF      (1 << 5)             /* Transmit FIFO full */
#define FR_RXFE      (1 << 4)             /* Receive FIFO empty */

#define LCRH_FEN     (1 << 4)             /* Enable FIFOs */
#define LCRH_WLEN8   (3 << 5)             /* 8-bit words */

#define CR_UARTEN    (1 << 0)
#define CR_TXE       (1 << 8)
#define CR_RXE       (1 << 9)

void uart_init(void)
{
    /* Disable UART while configuring. */
    mmio_write32(UART_CR, 0);

    /* 115200 baud assuming a 24 MHz reference clock (QEMU virt default).
     * divisor = 24e6 / (16 * 115200) = 13.0208 -> IBRD=13, FBRD=1 */
    mmio_write32(UART_IBRD, 13);
    mmio_write32(UART_FBRD, 1);

    /* 8N1, FIFOs enabled. */
    mmio_write32(UART_LCRH, LCRH_FEN | LCRH_WLEN8);

    /* Mask all interrupts for now (polled I/O). */
    mmio_write32(UART_IMSC, 0);

    mmio_write32(UART_CR, CR_UARTEN | CR_TXE | CR_RXE);
}

void uart_putc(char c)
{
    if (c == '\n')
        uart_putc('\r');
    while (mmio_read32(UART_FR) & FR_TXFF)
        ;
    mmio_write32(UART_DR, (uint32_t)(uint8_t)c);
}

int uart_getc(void)
{
    while (mmio_read32(UART_FR) & FR_RXFE)
        ;
    return (int)(mmio_read32(UART_DR) & 0xff);
}

int uart_getc_nonblock(void)
{
    if (mmio_read32(UART_FR) & FR_RXFE)
        return -1;
    return (int)(mmio_read32(UART_DR) & 0xff);
}
