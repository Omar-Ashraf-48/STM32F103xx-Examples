#!/bin/bash
arm-none-eabi-gcc -mcpu=cortex-m3 -mthumb -ffreestanding -nostdlib -T linker.ld startup.s  *.c -o firmware.elf -O0 -g
