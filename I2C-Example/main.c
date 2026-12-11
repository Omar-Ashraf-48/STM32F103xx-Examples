/*
Made and tested by Omar-Ashraf-48, you are free to use these examples for
whatever perpose you like :) <3.

The Setup:
this is just a code that sends generic data over I2C, if you want an working example
there is an SSD1306 OLED display I2C example that uses the same code, check it out
*/

#include <stdint.h>

//defining starting addresses for the used registers refer to RM0008 page 50-52
#define RCC  0x40021000UL
#define RCC_APB2ENR (*(volatile uint32_t*)(RCC + 0x18))
#define RCC_APB1ENR (*(volatile uint32_t*)(RCC + 0x1C))

#define IOPB 0x40010C00UL
#define IOPB_CRL    (*(volatile uint32_t*) (IOPB))

#define I2C  0x40005400UL
#define I2C_CR1     (*(volatile uint32_t*) I2C)
#define I2C_CR2     (*(volatile uint32_t*) (I2C + 0x04))
#define I2C_DR      (*(volatile uint32_t*) (I2C + 0x10))
#define I2C_SR1     (*(volatile uint32_t*) (I2C + 0x14))
#define I2C_SR2     (*(volatile uint32_t*) (I2C + 0x18))
#define I2C_CCR     (*(volatile uint32_t*) (I2C + 0x1C))
#define I2C_TRISE   (*(volatile uint32_t*) (I2C + 0x20))

void send (uint8_t d);                                        // sends a byte through SDA
void startCondition(uint8_t address, uint8_t read_write_bit); // sends the start condition and the address of the slave
void stopCondition ( void );                                  //sends the stop condition

int main () {
    //refer to RM0008 page 112 on APB2ENR
    RCC_APB2ENR |= 1U;             // enabling AFIO
    RCC_APB2ENR |= (1 << 3);       // enabling IOPB
    
    //refer to RM0008 page 115 on APB1ENR
    RCC_APB1ENR |= (1U << 21U);    // enabling I2C1

    // the default I2C pins is PB6 as SCK and PB7 as SDA
    //refer to RM0008 page 181 on I2C1 alternate function remapping
    //refer to RM0008 page 171 on configuration register low (GPIOx_CRL) (x=A..G)
    IOPB_CRL    &= ~(0xFF << 24);  // clear configuration for PB6 and 7
    IOPB_CRL    |=  (0xEE << 24);  // configure PB6 and 7 as open drain alternate function
    
    // We didn't configure the system clock, so it will default to HSI
    // which is an internal oscilator of around 8MHz, and we'll configure I2C
    // to work in SM mode in which the SCK is around 100 kHz

    // refer to RM0008 page:
    // -774 on CR2
    // -781 on CCR
    // -782 on TRISE
    // -772 on CR1
    I2C_CR2      = 0x08U;    // FREQ set, must be the same as APB clock, which is 8MHz default
    I2C_CCR      = 0x28U;    // set CCR, to make around 100kHz clock
    I2C_TRISE    = 0x09U;    // configure maximum rise time
    I2C_CR1     |= 0x01U;    // enable prepheral, this should happen after configuring it

    startCondition(0x3C, 0); // send the START condition and slave address

    // Your data to send and slave configurations should be here

    stopCondition();         // send the STOP condition

    //main loop, useless here
    while (1) {}
}

// For further information on the sending and timing
//refer to RM0008 page 760 on Figure 273. Transfer sequence diagram for master transmitter
void send (const uint8_t data) {
    //refer to RM0008 page 777 on DR
    I2C_DR = data; // data to send should be loaded into the data register
    
    //refer to RM0008 page 760 on Figure 273. Transfer sequence diagram for master transmitter and read more about TxE
    while (!(I2C_SR1 & (1U << 7U))) {} // wait for TxE
}

// For further information on the sending and timing
//refer to RM0008 page 760 on Figure 273. Transfer sequence diagram for master transmitter
void startCondition (uint8_t address, uint8_t read_write_bit) {
    volatile uint32_t temp;

    I2C_CR1 |= (1 << 8U);      // start condition
    while (!(I2C_SR1 & 1U)) {} // wait for the start condition to be sent

    temp = I2C_SR1;

    send((address << 1) | read_write_bit); // send the actual address and R/W# bit (this )
    while (!(I2C_SR1 & 2U)) {}             // wait for ADDR

    //Clear ADDR, it involves a read in SR1 followed by a read in SR2
    temp = I2C_SR1;
    temp = I2C_SR2;

    while (!(I2C_SR1 & (1U << 7U))) {} // wait for TxE
}

// For further information on the sending and timing
//refer to RM0008 page 760 on Figure 273. Transfer sequence diagram for master transmitter
void stopCondition () {
    while (!(I2C_SR1 & (1U << 2U))) {} // wait for BTF
    I2C_CR1 |= (1 << 9U);              // stop condition
}
