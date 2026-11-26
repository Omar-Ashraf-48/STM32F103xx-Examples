#!/bin/bash
arm-none-eabi-gcc -mcpu=cortex-m3 -mthumb -ffreestanding -nostdlib -T linker.ld startup.s main.c -o firmware.elf -lm
