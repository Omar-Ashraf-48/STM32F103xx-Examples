/*
Made and tested by Omar-Ashraf-48, you are free to use these examples for
whatever perpose you like :) <3.

The Setup:
Just connect your STM32F103xx to power and watch the OnChip
LED blink with the selected duty cycle
*/

#include <stdint.h>

// Refer to RM0008 page 50 on "Memory map"
#define RCC_APB2ENR   (*(volatile uint32_t*)0x40021018UL)
#define RCC_APB1ENR   (*(volatile uint32_t*)0x4002101CUL)
#define RCC_CR (*(volatile uint32_t*)0x40021000UL)
#define RCC_CFGR (*(volatile uint32_t*)0x40021004UL)

#define IOPC_BSRR     (*(volatile uint32_t*)0x40011010UL)
#define IOPC_CRH      (*(volatile uint32_t*)0x40011004UL)

#define TIM2 0x40000000UL
#define TIM2_CR1 (*(volatile uint32_t*)TIM2)
#define TIM2_SR (*(volatile uint32_t*)(TIM2+0x10U))
#define TIM2_PSC (*(volatile uint32_t*)(TIM2+0x28U))
#define TIM2_ARR (*(volatile uint32_t*)(TIM2+0x2CU))
#define TIM2_CCR1 (*(volatile uint32_t*) (TIM2+0x34UL))
#define TIM2_CCMR1 (*(volatile uint32_t*) (TIM2+0x18UL))

int main () {
    //Refer to RM0008 page 134 on CFGR and page 132 on CR
    RCC_CFGR |= (0x7 << 18); // multiply the internal PLL circuit by 9
    RCC_CFGR |= (1 << 16); // use the external oscilator as the PLL source
    RCC_CFGR &= ~(1 << 17); // NOT divide the HSE by 2
    RCC_CR |= (1 << 16); // enable the HSE oscilator

    // NOTE: if the external oscilator doesn't exist of fails, the system is stuck in this
    // loop, so you know something had gone wrong.
    while (! ((RCC_CR >> 17) & 1)) {} // wait for the HSE to be ready

    RCC_CR |= (1 << 24); // enable the PLL circuit

    // NOTE: if the PLL was not configured correctly the system
    // will be stuck in this loop, so you know something is wrong
    while (! ((RCC_CR & (2)) == 2U )) {} // wait for the PLL to be ready

    RCC_CFGR |= (1 << 1); // use the PLL as the system clock
    
    // divide the System Clock (SYSCLK) by 2 for the low speed APB1 bus
    //as its maxium frequency is 36MHz.
    RCC_CFGR |= (4 << 8U);

    // Refer to RM0008 page 146 on APB2ENR and 148 on APB1ENR
    RCC_APB2ENR = (1U << 4); //enabling IOPC bus clocks
    RCC_APB1ENR = (1U << 0); //enabling TIM2
    IOPC_CRH = (1U << 20); // configuering PC13 as push/pull output

    // Refer to RM0008 page 404 on Control Register 1
    TIM2_CR1 |= 1U; //enabling the counter of TIM2

    TIM2_CCR1 = 0x3333U;  // selecting a near 20% duty cycle
    TIM2_CCMR1 = 0x0000U; // reseting the CCMR

    // Since we did change the system clock to
    //the PLL clock and made the frequency 72 MHz.
    // The output frequency of the Timer (Fout) will be:
    //(systemClock)/((ARR+1)(PSC+1))
    // We need a 1 Hz signal (you can change it if you like).
    TIM2_PSC = 0x044AU; // 1098 in decimal
    TIM2_ARR = 0xFFFFU; // 65535 in decimal

    // we will do a software PWM for simpilcity
    // hardware PWM will be in future example.
    while (1) {
        // Refer to RM0008 page 410 on Status Register
        if ((TIM2_SR >> 0) & 1U) { // Checking for the update event
            IOPC_BSRR = (1U << 29); // activating the OnChip LED (it's active low)
            TIM2_SR &= ~(1 << 0); // The UIF must be cleared by software.
        } else if ((TIM2_SR >> 1) & 1U) { // Checking for the output compare flag
            IOPC_BSRR = (1U << 13); // deactivating the OnChip LED (it's active low)
            TIM2_SR &= ~(1 << 1); // The CC1IF must be cleared by software.
        }
    }
    return 0;
}
