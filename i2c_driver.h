/**
 * @file i2c_driver.h
 * @brief Header for Register-Level I2C Driver for STM32F767ZI
 * @role Embedded Systems Teaching Assistant
 */

#ifndef I2C_DRIVER_H
#define I2C_DRIVER_H

#include "stm32f7xx.h"
#include <stdint.h>

/* I2C1 Pins: PB6 (SCL), PB7 (SDA) */

/**
 * @brief Initializes I2C1 on PB6 and PB7.
 * Configures GPIOs in Alternate Function mode (AF4), Open-Drain.
 */
void I2C1_Init(void);

/**
 * @brief Performs a Start condition and sends Device Address.
 * @param saddr 7-bit Slave Address
 * @param direction 0 for Write, 1 for Read
 */
void I2C_Start(uint8_t saddr, uint8_t direction);

/**
 * @brief Writes data to the I2C bus.
 * @param data Byte to send
 */
void I2C_Write(uint8_t data);

/**
 * @brief Reads data from the I2C bus.
 * @param ack 1 to send ACK, 0 for NACK
 * @return Received byte
 */
uint8_t I2C_Read(uint8_t ack);

/**
 * @brief Generates a Stop condition.
 */
void I2C_Stop(void);

/**
 * @brief Reads a single register from a device.
 * @param devAddr Slave device address
 * @param regAddr Internal register address
 * @return Register data
 */
uint8_t I2C_ReadRegister(uint8_t devAddr, uint8_t regAddr);

#endif /* I2C_DRIVER_H */
