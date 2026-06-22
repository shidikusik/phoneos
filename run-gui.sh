#!/usr/bin/env bash
# Boot phoneOS in QEMU with a graphical window showing the ramfb home screen.
# The serial console (shell) is multiplexed onto this terminal.
set -e
cd "$(dirname "$0")"

QEMU=${QEMU:-qemu-system-aarch64}
DISPLAY_BACKEND=${DISPLAY_BACKEND:-gtk}

exec "$QEMU" \
    -machine virt \
    -cpu cortex-a53 \
    -smp 1 \
    -m 256M \
    -kernel kernel.elf \
    -device ramfb \
    -serial mon:stdio \
    -display "$DISPLAY_BACKEND"
