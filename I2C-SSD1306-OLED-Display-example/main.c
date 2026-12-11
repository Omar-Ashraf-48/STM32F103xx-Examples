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

void clearDisplay ();
void drawPixel (uint8_t x, uint8_t y);
void fillRect (uint8_t x, uint8_t y, uint8_t w, uint8_t h);
void drawRect (uint8_t x, uint8_t y, uint8_t w, uint8_t h);
void drawCircle(uint8_t x, uint8_t y, uint8_t r);
void fillCircle (uint8_t x, uint8_t y, uint8_t r);
void updateDisplay ();

uint8_t frameBuffer[128][8];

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

    send(0x00U); // control byte

    send(0x8DU); // charge pump setting
    
    send(0x14U); // charge pump enable
    
    send(0xAFU); // display ON

    send(0xA4U); // takes whats in the RAM

    send(0x20U); // start byte for adressing mode

    send(0x02U); // vertical adressing mode

    send(0x21U); // setting the column pointer

    send(0x00U); // column start pointer

    send(127U); // column end pointer
    
    send(0xA1U); // remap segments
    send(0xC8U); // remap COM
    
    send(0x22U); // start byte for page adress
    send(0x00U); // page start
    send(7U); // page end

    startCondition(0x3C, 0);
    send(0x40U); // data byte

    clearDisplay();

    fillCircle(63, 31, 20);
    fillRect(0, 0, 20, 10);

    updateDisplay();

    while (1) {}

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

void clearDisplay () {
    for (int x = 0; x < 128; x++) {
        for (int y = 0; y < 8; y++) {
            frameBuffer[x][y] = 0x00U;
        }
    }
}


void drawPixel (uint8_t x, uint8_t y) {
    if (x > 127 || x < 0 || y > 63 || y < 0) { return; }
    uint8_t page = y / 8;
    frameBuffer[x][page] |= (1 << (y%8));
}

void updateDisplay () {
    for (uint8_t page = 0; page < 8; page++) {
        //update page address here....
        startCondition(0x3C, 0);
        send(0x00U);
        send(0xB0 | page);
        
        startCondition(0x3C, 0);
        send(0x40U);
        for (uint8_t x = 0; x < 128; x++) {
            send(frameBuffer[x][page]);
        }
    }
}

void fillRect (uint8_t x, uint8_t y, uint8_t w, uint8_t h) {
    for (uint8_t i = 0; i < w; i++) {
        for (uint8_t j = 0; j < h; j++) {
            drawPixel(x+i, y+j);
        }
    }
}

void drawRect (uint8_t x, uint8_t y, uint8_t w, uint8_t h) {
    for (uint8_t i = 0; i < w; i++) {
        drawPixel(x+i, y);
        drawPixel(x+i, y+h);
    }

    for (uint8_t i = 0; i < h; i++) {
        drawPixel(x, y+i);
        drawPixel(x+w, y+i);
    }

    drawPixel(x+w, y+h);
}

void drawCircle (uint8_t x, uint8_t y, uint8_t r) {
    for (uint8_t i = 0; i < r*2; i++) {
        for (uint8_t j = 0; j < r*2; j++) {
            if ((i*i)+(j*j) < (r*r) + r && (i*i)+(j*j) > (r*r) - r) {
                drawPixel(x+i, y+j);
                drawPixel(x-i, y+j);
                drawPixel(x+i, y-j);
                drawPixel(x-i, y-j);
            }
        }
    }
}

void fillCircle (uint8_t x, uint8_t y, uint8_t r) {
    for (uint8_t i = 0; i < r*2; i++) {
        for (uint8_t j = 0; j < r*2; j++) {
            if ((i*i)+(j*j) < (r*r)) {
                drawPixel(x+i, y+j);
                drawPixel(x-i, y+j);
                drawPixel(x+i, y-j);
                drawPixel(x-i, y-j);
            }
        }
    }
}
