/* Linker script for the phoneOS AArch64 kernel.
 * QEMU 'virt' loads -kernel ELF images at their physical load address.
 * RAM on virt starts at 0x40000000; the firmware/loader convention places
 * the kernel at 0x40080000. */

ENTRY(_start)

PHYS_BASE = 0x40080000;

SECTIONS
{
    . = PHYS_BASE;
    __kernel_start = .;

    .text : ALIGN(4096) {
        KEEP(*(.text.boot))
        *(.text .text.*)
    }

    .rodata : ALIGN(4096) {
        *(.rodata .rodata.*)
    }

    .data : ALIGN(4096) {
        *(.data .data.*)
    }

    .bss : ALIGN(16) {
        __bss_start = .;
        *(.bss .bss.*)
        *(COMMON)
        __bss_end = .;
    }

    . = ALIGN(4096);
    . = . + 0x80000;        /* 512 KiB boot stack */
    __stack_top = .;

    __kernel_end = .;

    /DISCARD/ : {
        *(.comment)
        *(.note.*)
        *(.eh_frame)
    }
}
