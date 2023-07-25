/**
 * @file i2c_driver.c
 * @brief Register-Level I2C Driver Implementation for STM32F767ZI
 */

#include "i2c_driver.h"

/**
 * MODULE 1: Clock & GPIO Initialization
 * Target Pins: PB6 (SCL), PB7 (SDA)
 * Alternate Function: AF4 (I2C1)
 */
void I2C1_Init(void) {
    /* 1. Enable Clock for GPIOB and I2C1 */
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;
    RCC->APB1ENR |= RCC_APB1ENR_I2C1EN;

    /* 2. Configure PB6 and PB7 for Alternate Function */
    // MODER: 10 = Alternate Function Mode
    GPIOB->MODER &= ~((3U << (6 * 2)) | (3U << (7 * 2)));
    GPIOB->MODER |=  ((2U << (6 * 2)) | (2U << (7 * 2)));

    /* 3. Set Open-Drain output for PB6 and PB7 */
    // OTYPER: 1 = Open-Drain (Required for I2C)
    GPIOB->OTYPER |= (1U << 6) | (1U << 7);

    /* 4. Set High Speed for the pins */
    // OSPEEDR: 11 = Very High Speed
    GPIOB->OSPEEDR |= (3U << (6 * 2)) | (3U << (7 * 2));

    /* 5. Enable Pull-ups for PB6 and PB7 */
    // PUPDR: 01 = Pull-up
    GPIOB->PUPDR &= ~((3U << (6 * 2)) | (3U << (7 * 2)));
    GPIOB->PUPDR |=  ((1U << (6 * 2)) | (1U << (7 * 2)));

    /* 6. Configure Alternate Function AF4 for PB6 and PB7 */
    // AFR[0] is AFRL (Pins 0-7), AFR[1] is AFRH (Pins 8-15)
    GPIOB->AFR[0] &= ~((0xFU << (6 * 4)) | (0xFU << (7 * 4)));
    GPIOB->AFR[0] |=  ((0x4U << (6 * 4)) | (0x4U << (7 * 4)));

    /* 
     * MODULE 2: Timing Logic (TIMINGR)
     * 
     * MATH SECTION (Teaching Note):
     * The prompt mentioned I2C_CCR and I2C_TRISE. In older STM32s (like F4):
     * F_scl = PCLK / (2 * CCR) => 100kHz = 42MHz / (2 * CCR) => CCR = 210
     * TRISE = (Max Rise Time / PCLK_period) + 1 => (1000ns / 23.8ns) + 1 = 43
     * 
     * On STM32F7 (I2C V2), we use I2C_TIMINGR. 
     * Assuming PCLK1 = 42MHz, we set PRESC, SCLDEL, SDADEL, SCLH, and SCLL.
     * Calculated values for 100kHz Standard Mode:
     * PRESC = 7 (42MHz / 8 = 5.25MHz)
     * SCLL = 0x13 (19)
     * SCLH = 0x0F (15)
     * SDADEL = 0x2
     * SCLDEL = 0x4
     */
    
    I2C1->CR1 &= ~I2C_CR1_PE; // Disable I2C before config
    
    // Values derived for standard 100kHz @ 42MHz
    I2C1->TIMINGR = (7U << 28) |  // PRESC
                    (4U << 20) |  // SCLDEL
                    (2U << 16) |  // SDADEL
                    (0x0FU << 8) | // SCLH
                    (0x13U << 0);  // SCLL

    I2C1->CR1 |= I2C_CR1_PE; // Enable I2C
}

/**
 * MODULE 3: Communication State Machine
 * Simplified V2 Peripheral Logic
 */

void I2C_Start(uint8_t saddr, uint8_t direction) {
    /* 
     * ST Timing/Event Note: 
     * V2 peripheral handles Start, Address, and Direction in one step.
     */
    I2C1->CR2 &= ~(I2C_CR2_SADD | I2C_CR2_NBYTES | I2C_CR2_RD_WRN);
    
    I2C1->CR2 |= (saddr << 1); // Slave Address
    if (direction) I2C1->CR2 |= I2C_CR2_RD_WRN; // Read set bit
    I2C1->CR2 |= (1U << 16); // 1 byte to start (for reg address)
    
    I2C1->CR2 |= I2C_CR2_START;
}

void I2C_Write(uint8_t data) {
    while (!(I2C1->ISR & I2C_ISR_TXIS)); // Wait for TXDR empty
    I2C1->TXDR = data;
}

uint8_t I2C_Read(uint8_t ack) {
    while (!(I2C1->ISR & I2C_ISR_RXNE)); // Wait for RXNE
    return (uint8_t)I2C1->RXDR;
}

void I2C_Stop(void) {
    I2C1->CR2 |= I2C_CR2_STOP;
    while (I2C1->CR2 & I2C_CR2_STOP); // Wait for stop to finish
}

uint8_t I2C_ReadRegister(uint8_t devAddr, uint8_t regAddr) {
    uint8_t data;

    /* 1. Send device address + Write bit, then Register address */
    I2C1->CR2 &= ~I2C_CR2_NBYTES;
    I2C1->CR2 |= (1U << 16) | (devAddr << 1);
    I2C1->CR2 &= ~I2C_CR2_RD_WRN;
    I2C1->CR2 |= I2C_CR2_START;
    
    while (!(I2C1->ISR & I2C_ISR_TXIS));
    I2C1->TXDR = regAddr;
    
    while (!(I2C1->ISR & I2C_ISR_TC)); // Wait for Transfer Complete
    
    /* 2. Restart in Read mode to get data */
    I2C1->CR2 &= ~I2C_CR2_NBYTES;
    I2C1->CR2 |= (1U << 16) | (devAddr << 1) | I2C_CR2_RD_WRN;
    I2C1->CR2 |= I2C_CR2_START;
    
    while (!(I2C1->ISR & I2C_ISR_RXNE));
    data = (uint8_t)I2C1->RXDR;
    
    I2C_Stop();
    
    return data;
}
