#!/usr/bin/env bash
# Boot phoneOS in QEMU with a serial console (no GUI).
# The shell appears on this terminal. Press Ctrl-A then X to quit.
set -e
cd "$(dirname "$0")"

QEMU=${QEMU:-qemu-system-aarch64}

exec "$QEMU" \
    -machine virt \
    -cpu cortex-a53 \
    -smp 1 \
    -m 256M \
    -kernel kernel.elf \
    -device ramfb \
    -nographic
