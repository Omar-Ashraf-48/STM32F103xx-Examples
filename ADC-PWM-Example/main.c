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

//defining boolen type
#define true 1
#define false 0
typedef uint8_t bool;

// Refer to RM0008 page 50 on "Memory map"
#define RCC 0x40021000UL
#define RCC_CR (*(volatile uint32_t*) RCC )
#define RCC_CFGR (*(volatile uint32_t*) (RCC + 0x04UL) )
#define RCC_APB2ENR (*(volatile uint32_t*) (RCC + 0x18UL))
#define RCC_APB1ENR (*(volatile uint32_t*) (RCC + 0x1CUL))

#define ADC1 0x40012400UL
#define ADC1_SR (*(volatile uint32_t*) ADC1)
#define ADC1_CR2 (*(volatile uint32_t*) (ADC1 + 0x08UL))
#define ADC1_DR (*(volatile uint32_t*) (ADC1 + 0x4CUL))

#define IOPC 0x40011000UL
#define IOPC_CRH (*(volatile uint32_t*) (IOPC + 0x04UL))
#define IOPC_BSRR (*(volatile uint32_t*) (IOPC + 0x10UL))

#define IOPA 0x40010800UL
#define IOPA_CRL (*(volatile uint32_t*) (IOPA))
#define IOPA_BSRR (*(volatile uint32_t*) (IOPA + 0x10UL))

#define TIM2 0x40000000UL
#define TIM2_CR1 (*(volatile uint32_t*) TIM2)
#define TIM2_SR (*(volatile uint32_t*) (TIM2 + 0x10UL))
#define TIM2_CCMR1 (*(volatile uint32_t*) (TIM2 + 0x18UL))
#define TIM2_CCR1 (*(volatile uint32_t*) (TIM2 + 0x34UL))
#define TIM2_PSC (*(volatile uint32_t*) (TIM2 + 0x28UL))
#define TIM2_ARR (*(volatile uint32_t*) (TIM2 + 0x2CUL))

//Duty Cycle (between 0 and 100) = ((CCR)/(ARR+1)) * 100
//we just solve for CCR
void setPWMdutyCycle (uint32_t dutyCycle) {
    TIM2_CCR1 = (dutyCycle * (TIM2_ARR + 1)) / 100;
}

int main () {
    // Refer to RM0008 page 146 on APB2ENR and 148 on APB1ENR
    RCC_APB2ENR |= 0x00000215UL; // enable IOPC, IOPA, and ADC1
    RCC_APB1ENR |= (1 << 0); // enable TIM2
    
    // Refer to RM0008 page 172 on CRH and CRL and 161 (table 20 and 21)
    IOPC_CRH &= ~(0xF << 20U); // clearing CRH for PC13 first before writing to it
    IOPC_CRH |= (2 << 20U); // configure PC13 as push/pull output

    IOPA_CRL &= ~(15); // configure PA0 as analog input
 
    // Refer to RM0008 page 240 on ADC_CR2
    ADC1_CR2 |= (1 << 0); // enable ADC1

    //we have to wait at least 2 ADC clock cycles for calibration to take place
    //in this case our ADC runs on 4 MHz (default), we need to wait 0.5 us
    //a nop instruction takes around 0.125 us, so we need four of them
    __asm volatile ("nop");
    __asm volatile ("nop");
    __asm volatile ("nop");
    __asm volatile ("nop");

    ADC1_CR2 |= (1 << 3); // reset calibration
    //the RSTCAL bit is reset by hardware automatically.
    while ((ADC1_CR2 >> 3) & 1U) {} // wait for reset calibration to complete

    ADC1_CR2 |= (1 << 2); // enable calibration
    //the CAL bit is reset by hardware automatically.
    while ((ADC1_CR2 >> 2) & 1U) {} // wait for calibration to complete

    ADC1_CR2 |= (1 << 20U);// enable the external trigger for regular conversions
    ADC1_CR2 |= (0b111 << 17U);// configure the External event select for regular group as SoftWare START (SWSTART)

    // Since we didn't change the system clock it will default to
    //the internal HSI clock, which is an RC oscilator
    //with a frequency of 8 MHz.
    // The output frequency of the Timer (Fout) will be:
    //(systemClock)/((ARR+1)(PSC+1))
    // We need a 1 Hz signal (you can change it if you like).
    TIM2_PSC = 0x0200U; // 512 in decimal
    TIM2_ARR = 0x3D08U; // 15624 in decimal

    TIM2_CR1 |= 1U; // enable the actual timer counter of TIM2

    uint32_t adc = (ADC1_DR * 100)/4095;

    bool state = false;
    while (1) {
        // Refer to RM0008 page 240 on ADC_CR2
        ADC1_CR2 |= (1 << 22U); // start a regular conversion
        
        // Refer to RM0008 page 237 on ADC_SR
        while (!(ADC1_SR & (1 << 1))) {} // check for EOC
        adc = (ADC1_DR * 100)/4095; // update the new value
        adc &= ~(0xFFFFF000UL); // make sure the only usable bits are the first 12
        adc = (adc == 100) ? 99: ((adc == 0) ? 1:adc); // make sure the value is between 1 and 99
        setPWMdutyCycle(adc); // calculate the CCR1 value for the given duty cycle

        //refer to RM0008 page 173 on BSRR
        IOPC_BSRR = (state) ? (1 << 29) : (1 << 13); // turning the PC13 LED on and off according to it's state

        // Refer to RM0008 page 410 on Status Register
        if ((TIM2_SR >> 0) & 1U) { // Checking for the update event
            state = true;
            TIM2_SR &= ~(1U); // The UIF must be cleared by software.
        }

        if ((TIM2_SR >> 1) & 1U) { // Checking for the output compare flag
            state = false;
            TIM2_SR &= ~(1 << 1U); // The CC1IF must be cleared by software.
        }

    }
}
