/*
Made and tested by Omar-Ashraf-48, you are free to use these examples for
whatever perpose you like :) <3.

The Setup:
Just connect your STM32F103xx to power and watch the OnChip LED Blink
*/

#include <stdint.h>

// Refer to RM0008 page 50 on "Memory map"
#define RCC_APB2ENR   (*(volatile uint32_t*)0x40021018UL)
#define RCC_APB1ENR   (*(volatile uint32_t*)0x4002101CUL)
#define IOPC_BSRR     (*(volatile uint32_t*)0x40011010UL)
#define IOPC_CRH      (*(volatile uint32_t*)0x40011004UL)
#define TIM2 0x40000000UL
#define TIM2_CR1 (*(volatile uint32_t*)TIM2)
#define TIM2_SR (*(volatile uint32_t*)(TIM2+0x10U))
#define TIM2_PSC (*(volatile uint32_t*)(TIM2+0x28U))
#define TIM2_ARR (*(volatile uint32_t*)(TIM2+0x2CU))

int main () {
    // Refer to RM0008 page 146 on APB2ENR and 148 on APB1ENR
    RCC_APB2ENR |= (1U << 4); //enable Port C on the APB2 Bus
    RCC_APB1ENR |= (1U << 0); // enable TIM2 on the APB1 Bus

    // Refer to RM0008 page 172 on CRH and 161 (table 20 and 21)
    IOPC_CRH |= (1U << 20); //configure PC13 as push/pull output

    // Since we didn't change the system clock it will default to
    //the internal HSI clock, which is an RC oscilator
    //with a frequency of 8 MHz.
    // The output frequency of the Timer (Fout) will be:
    //(systemClock)/((ARR+1)(PSC+1))
    // We need a 0.5 Hz signal (you can change it if you like).
    //since we will toggle the LED every update event
    TIM2_PSC = 0x003CU; // 60 decimal
    TIM2_ARR = 0xFFFFU; // 65535 decimal

    // Refer to RM0008 page 404 on Control Register 1
    TIM2_CR1 |= 1U; // enable the TIM2 counter

    int state = 0;
    while (1) {
        // Refer to RM0008 page 410 on Status Register
        if (TIM2_SR & 1U) { //Checking for the update event
            state = (state == 0) ? 1 : 0;
            TIM2_SR = 0x0U; // The UIF must be cleared by software.
        }
        
        // Refer to RM0008 page 173 on BSRR
        if (state == 1) {
            IOPC_BSRR = (1U << 29);
        } else {
            IOPC_BSRR = (1U << 13);
        }
    }
    return 0;
}
