/*
Made and tested by Omar-Ashraf-48, you are free to use these examples for
whatever perpose you like :) <3.

The Setup:
Just connect your STM32F103xx to power
connect an LED to PA1 (anode to the pin and cathode to a resistor to GND)

NOTE: if you forget the resistor (1K ohm is okay) the LED or the MCU might be completly damaged.
ANOTHER NOTE: this is the only example that uses hardware PWM, the other ones shows software PWM, just to showcase the two.
*/

#include <stdint.h>

// Refer to RM0008 page 50 on "Memory map"
#define RCC_APB2ENR   (*(volatile uint32_t*)0x40021018UL)
#define RCC_APB1ENR   (*(volatile uint32_t*)0x4002101CUL)
#define RCC_CR (*(volatile uint32_t*)0x40021000UL)
#define RCC_CFGR (*(volatile uint32_t*)0x40021004UL)

#define IOPA 0x40010800UL
#define IOPA_BSRR     (*(volatile uint32_t*)(IOPA + 0x10UL))
#define IOPA_CRL      (*(volatile uint32_t*)(IOPA + 0x00UL))

#define TIM2 0x40000000UL
#define TIM2_CR1 (*(volatile uint32_t*)TIM2)
#define TIM2_SR (*(volatile uint32_t*)(TIM2+0x10U))
#define TIM2_PSC (*(volatile uint32_t*)(TIM2+0x28U))
#define TIM2_ARR (*(volatile uint32_t*)(TIM2+0x2CU))
#define TIM2_CCR2 (*(volatile uint32_t*) (TIM2+0x38UL))
#define TIM2_CCMR1 (*(volatile uint32_t*) (TIM2+0x18UL))
#define TIM2_CCER (*(volatile uint32_t*) (TIM2+0x20UL))

int main () {
    //Refer to RM0008 page 134 on CFGR and page 132 on CR
    RCC_CFGR |= (0x7 << 18); // multiply the internal PLL circuit by 9
    RCC_CFGR |= (1 << 16); // use the external oscilator as the PLL source
    RCC_CFGR &= ~(1 << 17); // NOT divide the HSE by 2
    RCC_CR |= (1 << 16); // enable the HSE oscilator


    // divide the System Clock (SYSCLK) by 2 for the low speed APB1 bus
    //as its maxium frequency is 36MHz.
    RCC_CFGR |= (4 << 8U);

    // Refer to RM0008 page 146 on APB2ENR and 148 on APB1ENR
    RCC_APB2ENR |= (1U << 2); //enabling IOPA bus clocks
    RCC_APB1ENR |= (1U << 0); //enabling TIM2

    // NOTE: if the external oscilator doesn't exist of fails, the system is stuck in this
    // loop, so you know something had gone wrong.
    while (! ((RCC_CR >> 17) & 1)) {} // wait for the HSE to be ready

    RCC_CR |= (1 << 24); // enable the PLL circuit

    // NOTE: if the PLL was not configured correctly the system
    // will be stuck in this loop, so you know something is wrong
    while (!(RCC_CR & (1U << 25U))) {} // wait for the PLL circuit to be ready

    RCC_CFGR |= (1 << 1); // use the PLL as the system clock
    while (((RCC_CFGR >> 2) & (3U)) != 2U) {} // wait for the PLL to be the system clock

    IOPA_CRL &= ~(0xFU << 4); // clearing the CNF and MODE of PA1
    IOPA_CRL |= (10U << 4); // configuering PA1 as push/pull alternate function output

    //NOTE: channel 2 is mapped to PA1 by default, and uses CCR2
    TIM2_CCMR1 &= ~(3U << 8U); // configure timer 2 channel 2 as output, this is the default state anyways
    TIM2_CCER = (1U << 4U); // enable channel 2
    TIM2_CCR2 = 0x3333U;  // selecting a near 20% duty cycle
    TIM2_CCMR1 |= (6U << 12U); // making channel 2 in PWM mode 1

    // Since we did change the system clock to
    //the PLL clock and made the frequency 72 MHz.
    // The output frequency of the Timer (Fout) will be:
    //(systemClock)/((ARR+1)(PSC+1))
    // We need a 1 Hz signal (you can change it if you like).
    TIM2_PSC = 0x044AU; // 1098 in decimal
    TIM2_ARR = 0xFFFFU; // 65535 in decimal
    
    // Refer to RM0008 page 404 on Control Register 1
    TIM2_CR1 |= 1U; //enabling the counter of TIM2

    while (1) {
        // just do nothing :)
    }
    return 0;
}
