/*
Made and tested by Omar-Ashraf-48, you are free to use these examples for
whatever perpose you like :) <3.
*/

#include <stdint.h>

//Defining registers addresses, refer to RM0008 on Memory map
//and DUI0552 on NVIC
#define RCC 0x40021000UL
#define RCC_APB2ENR (*(volatile uint32_t*) (RCC + 0x18UL))
#define RCC_APB1ENR (*(volatile uint32_t*) (RCC + 0x1CUL))

#define TIM2 0x40000000UL
#define TIM2_CR1 (*(volatile uint32_t*) TIM2)
#define TIM2_DIER (*(volatile uint32_t*) (TIM2 + 0x0CUL))
#define TIM2_PSC (*(volatile uint32_t*) (TIM2 + 0x28UL))
#define TIM2_ARR (*(volatile uint32_t*) (TIM2 + 0x2CUL))
#define TIM2_EGR (*(volatile uint32_t*) (TIM2 + 0x14UL))
#define TIM2_SR (*(volatile uint32_t*) (TIM2 + 0x10UL))

#define IOPC 0x40011000UL
#define IOPC_CRH (*(volatile uint32_t*) (IOPC + 0x04UL))
#define IOPC_BSRR (*(volatile uint32_t*) (IOPC + 0x10UL))

#define NVIC_ISER0 (*(volatile uint32_t*) 0xE000E100)

volatile uint8_t flag = 0;

void TIM2_IRQHandler () {
    flag = !flag; // inversing the flag
    //refer to RM0008 on Timers status register
    TIM2_SR &= ~(1U); // the update flag of a timer has to be cleared by software
}

int main () {
    //refer to RM0008 on RCC APB1ENR and APB2ENR
    RCC_APB2ENR |= (1U << 4);//enables IOPC
    RCC_APB1ENR |= 1U; // enables TIM2

    //refer to RM00008 on NVIC vector table for the positions and
    //DUI0552 on NVIC and ISER
    NVIC_ISER0 = (1U << 28); // enabling TIM2 interrupt

    //refer to RM0008 TIM2 to TIM5 registers
    TIM2_DIER |= 1U; // enable interrupts
    //we didn't configure the system clock, so it will default to the
    //8MHz HSI
    //remember: output frequency = (SYSCLK)/((ARR+1)(PSC+1))
    TIM2_PSC = 0x03E7U; //set prescaler
    TIM2_ARR = 0x0F9FU; //set auro-reload register
    TIM2_EGR |= 1U; // generate an update interrupt
    TIM2_CR1 |= 1U; // enables the counter of TIM2

    //configure the On Chip LED (PC13) as a general purpose push pull output
    IOPC_CRH &= ~(0x0FU << 20);
    IOPC_CRH |=  (0x02U << 20);

    while (1) {
        switch (flag) {
            case 1:
                IOPC_BSRR = (1U << 29);
                break;
            default:
                IOPC_BSRR = (1U << 13);
        }
    }
}

void SystemInit ( void ) {}
