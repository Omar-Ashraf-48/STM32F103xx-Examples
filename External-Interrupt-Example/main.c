/*
Made and tested by Omar-Ashraf-48, you are free to use these examples for
whatever perpose you like :) <3.

The Setup:
connect a passive push button between PA0 and VDD, just like that

NOTE:
there is no button debouncing in this example
*/

#include <stdint.h>

//Defining registers addresses, refer to RM0008 on Memory map
//and DUI0552 on NVIC
#define RCC 0x40021000UL
#define RCC_APB2ENR (*(volatile uint32_t*) (RCC + 0x18UL))

#define NVIC_ISER0 (*(volatile uint32_t*) 0xE000E100)

#define EXTI 0x40010400UL
#define EXTI_IMR  (*(volatile uint32_t*) EXTI)
#define EXTI_RTSR (*(volatile uint32_t*) (EXTI + 0x08))
#define EXTI_PR   (*(volatile uint32_t*) (EXTI + 0x14))

#define AFIO 0x40010000UL
#define AFIO_EXTICR1 (*(volatile uint32_t*) (AFIO + 0x08UL))

#define IOPA 0x40010800UL
#define IOPA_CRL  (*(volatile uint32_t*) (IOPA + 0x0UL))
#define IOPA_BSRR (*(volatile uint32_t*) (IOPA + 0x10UL))
#define IOPA_ODR (*(volatile uint32_t*) (IOPA + 0x0CUL))

#define IOPC 0x40011000UL
#define IOPC_CRH   (*(volatile uint32_t*) (IOPC + 0x04UL))
#define IOPC_BSRR  (*(volatile uint32_t*) (IOPC + 0x10UL))

volatile uint8_t flag = 1;

void EXTI0_IRQHandler ( void ) {
    EXTI_PR = 1U; // each pending bit has to be cleared by software (if the hardware sets it that is)
    flag = !flag; // inversing the flag
}

int main () {
    //refer to RM0008 on RCC and APB2ENR
    RCC_APB2ENR |= 1U; // enable AFIO
    RCC_APB2ENR |= (1U << 2); // enable IOPA
    RCC_APB2ENR |= (1U << 4); // enable IOPC

    //refer to RM00008 on NVIC vector table for the positions and
    //DUI0552 on NVIC and ISER
    NVIC_ISER0 |= (1U << 6); // enable EXTI0

    // configure PA0 as alternate function pull down input
    IOPA_CRL &= ~(0xFU);
    IOPA_CRL |= (0x8U);
    IOPA_ODR &= ~(1U);

    // enable the external interrupt and set it at rising edge
    EXTI_IMR  |= 1U;
    EXTI_RTSR |= 1U;

    //configuring PC13 as a general purpose push pull ouput
    IOPC_CRH &= ~(0xFU << 20);
    IOPC_CRH |=  (0x2U << 20);

    //setting PA0 as the alternate function (for EXTI)
    AFIO_EXTICR1 &= ~(0xFU);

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
