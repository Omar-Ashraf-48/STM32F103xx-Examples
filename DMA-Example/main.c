/*
Made and tested by Omar-Ashraf-48, you are free to use these examples for
whatever perpose you like :) <3.

this is a very simple example, where the DMA is used to copy the contents of an array
to another on, no use here, its just to let you know how to use the basic registers of the DMA
*/

#include <stdint.h>

//refer to RM0008 on memory map
#define RCC 0x40021000UL
#define RCC_AHBENR (*(volatile uint32_t*) (RCC + 0x14UL))
#define RCC_APB2ENR (*(volatile uint32_t*) (RCC + 0x18UL))

#define DMA 0x40020000UL
#define DMA_CCR (*(volatile uint32_t*) (DMA + 0x08UL))
#define DMA_CNDTR (*(volatile uint32_t*) (DMA + 0x0CUL))
#define DMA_CPAR (*(volatile uint32_t*) (DMA + 0x10UL))
#define DMA_CMAR (*(volatile uint32_t*) (DMA + 0x14UL))
#define DMA_ISR (*(volatile uint32_t*) (DMA + 0x00UL))
#define DMA_IFCR (*(volatile uint32_t*) (DMA + 0x04UL))

#define IOPC 0x40011000UL
#define IOPC_CRH (*(volatile uint32_t*) (IOPC + 0x04UL))
#define IOPC_BSRR (*(volatile uint32_t*) (IOPC + 0x10UL))

int main () {
    //RM0008 on AHBENR and APB2ENR
    RCC_AHBENR |= 1U; // enables DMA1
    RCC_APB2ENR |= (1U << 4); // enables IOPC

    //configuring PC13
    IOPC_CRH &= ~(0xFU << 20);
    IOPC_CRH |=  (0x2U << 20);

    volatile uint8_t array1[] = {1, 2, 3};
    volatile uint8_t array2[] = {0, 0, 0};

    DMA_CCR |= (1U << 14); // enable MEM2MEM
    DMA_CCR &= ~(0x3U << 10); // 8-bit data mode
    DMA_CCR &= ~(0x3U << 8); // 8-bit data mode
    DMA_CCR |= (1U << 6); //enable PINC
    DMA_CCR |= (1U << 7); //enable MINC

    DMA_CNDTR = 0x3U; // number of transfers

    DMA_CMAR = (uint32_t)&array2[0]; // destination
    DMA_CPAR = (uint32_t)&array1[0]; // source

    DMA_CCR |= 1U; //enables the DMA

    while (!(DMA_ISR & (1U << 1))) {}
    DMA_IFCR = 2U;
    IOPC_BSRR = (1 << 13);

    while (1) {
        for (int i = 0; i < 3; i++) {
            if (array1[i] != array2[i]) {
                while (1) {} // infinite loop in case the DMA fails
            }
        }
        IOPC_BSRR = (1 << 29);
    }
}

void SystemInit ( void ) {}
