/*
Made and tested by Omar-Ashraf-48, you are free to use these examples for
whatever perpose you like :) <3.

The Setup:
Just connect your STM32F103xx to power and watch the OnChip LED turn on
*/

#include <stdint.h>

//Refer to the provided RM0008 for all register maps and adresses
//see page 50 on "Memory map"
#define RCC 0x40021000UL
#define RCC_APB2ENR (*(volatile unsigned long*)(RCC+0x18))
#define IOPC 0x40011000UL
#define IOPC_CRH (*(volatile unsigned long*) (IOPC + 0x04))
#define IOPC_BSRR (*(volatile unsigned long*) (IOPC + 0x10))

int main () {
    // Refer to RM0008 page 146 on APB2ENR
    RCC_APB2ENR = (1 << 4); // powering Port C, which runs on the APB2 bus
    
    //configuring the Configuration Register High (CRH) to make pin 13 as push/pull output
    //refer to RM0008 page 172 and page 161 (table 20 and 21)
    IOPC_CRH = (0x2 << 20);

    //main loop
    while (1) {
        //the OnChip LED is active low,
        //so we need to set the second half of the BSRR
        //refer to RM0008 page 173 on BSRR
        IOPC_BSRR = (1 << 29);
    }
}
