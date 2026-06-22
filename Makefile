# phoneOS - bare-metal AArch64 kernel build
CROSS   ?= aarch64-linux-gnu-
CC       = $(CROSS)gcc
OBJCOPY  = $(CROSS)objcopy

CFLAGS  = -ffreestanding -nostdlib -nostdinc -mgeneral-regs-only \
          -mcpu=cortex-a53 -Wall -Wextra -Wno-array-bounds -O2 \
          -fno-stack-protector -fno-pic -Iinclude
ASFLAGS = -Iinclude
LDFLAGS = -nostdlib -static -Wl,-T,linker.ld -Wl,--build-id=none

SRCS_C  = $(wildcard src/*.c)
SRCS_S  = $(wildcard src/*.S)
OBJS    = $(SRCS_S:.S=.o) $(SRCS_C:.c=.o)

KERNEL_ELF = kernel.elf
KERNEL_IMG = kernel8.img

.PHONY: all clean run run-gui

all: $(KERNEL_ELF) $(KERNEL_IMG)

$(KERNEL_ELF): $(OBJS) linker.ld
	$(CC) $(LDFLAGS) -o $@ $(OBJS)

$(KERNEL_IMG): $(KERNEL_ELF)
	$(OBJCOPY) -O binary $< $@

src/%.o: src/%.c
	$(CC) $(CFLAGS) -c $< -o $@

src/%.o: src/%.S
	$(CC) $(ASFLAGS) -c $< -o $@

run: all
	./run.sh

run-gui: all
	./run-gui.sh

clean:
	rm -f $(OBJS) $(KERNEL_ELF) $(KERNEL_IMG)
