/*
Made and tested by Omar-Ashraf-48, you are free to use these examples for
whatever perpose you like :) <3.

The Setup:
connect a potentiometer terminals 1 and 2 across the 3.3V and GND
terminal 2 (middle terminal usually) goes to pin PA0
NOTE: don't connect the potentiometer to an external supply above 3.3V
or it would damage the ADC
*/

#include <stdint.h>

// Refer to RM0008 page 50 on "Memory map"
#define RCC 0x40021000UL
#define RCC_APB2ENR (*(volatile uint32_t*) (RCC + 0x18UL))

#define ADC1 0x40012400UL
#define ADC1_SR (*(volatile uint32_t*)ADC1)
#define ADC1_CR2 (*(volatile uint32_t*)(ADC1 + 0x08UL))
#define ADC1_DR (*(volatile uint32_t*) (ADC1 + 0x4CUL))

#define IOPA 0x40010800UL
#define IOPA_CRL (*(volatile uint32_t*) (IOPA))
#define IOPA_BSRR (*(volatile uint32_t*) (IOPA + 0x10UL))

#define IOPC 0x40011000UL
#define IOPC_CRH (*(volatile uint32_t*) (IOPC + 0x04UL))
#define IOPC_BSRR (*(volatile uint32_t*) (IOPC + 0x10UL))

int main () {
    // Refer to RM0008 page 146 on APB2ENR and 148 on APB1ENR
    RCC_APB2ENR |= (1 << 0); // enable AFIO
    RCC_APB2ENR |= (1 << 2); // enable IO Port A
    RCC_APB2ENR |= (1 << 4); // enable IO Port C
    RCC_APB2ENR |= (1 << 9); // enable ADC1

    // Refer to RM0008 page 172 on CRH and CRL and 161 (table 20 and 21)
    IOPC_CRH |= (0x2 << 20); // configure PC13 as push/pull output
    IOPA_CRL &= ~(0x8 << 20);// configure PA0  as analog input

    // Refer to RM0008 page 240 on ADC_CR2
    ADC1_CR2 |= (1 << 0); // enable ADC1
    ADC1_CR2 |= (7 << 17);// configure the External event select for regular group as SoftWare START (SWSTART)

    uint32_t rawADC = 0; // a variable to hold the ADC converted value

    uint8_t state = 0;
    
    while (1) {
        // Refer to RM0008 page 240 on ADC_CR2
        ADC1_CR2 |= (1 << 22); // start a regular conversion

        // Refer to RM0008 page 237 on ADC_SR
        if ((ADC1_SR >> 1) & 1U) { // check for EOC
            rawADC = ADC1_DR; // update the new value
            rawADC &= ~(0xFFFFF000UL); // make sure the only usable bits are the first 12

            state = (rawADC >= 2000) ? 1 : 0; // change the state according to the threshold
        }

        // Refer to RM0008 page 173 on BSRR
        if (state) {
            IOPC_BSRR = (1 << 29);
        } else {
            IOPC_BSRR = (1 << 13);
        }
    }
}
