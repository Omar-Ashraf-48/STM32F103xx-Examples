

.syntax unified
.cpu cortex-m3
.thumb

.section .isr_vector,"a",%progbits
.word 0x20005000
.word Reset_Handler

.section .text.Reset_Handler
.global Reset_Handler
.thumb_func

Reset_Handler:
    bl main

hang:
    b hang
