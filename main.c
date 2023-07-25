/**
 * @file main.c
 * @brief Application code to read Device ID from I2C Sensor (MPU6050)
 */

#include "stm32f7xx.h"
#include "i2c_driver.h"

#define MPU6050_ADDR     0x68
#define WHO_AM_I_REG     0x75
#define EXPECTED_ID      0x68

int main(void) {
    uint8_t deviceID = 0;

    /* Initialize Driver */
    I2C1_Init();

    /* 
     * Read WHO_AM_I register 
     * Success confirms I2C wiring and driver logic 
     */
    while (1) {
        deviceID = I2C_ReadRegister(MPU6050_ADDR, WHO_AM_I_REG);

        if (deviceID == EXPECTED_ID) {
            // Success: Device recognized
            // Insert breakpoint or toggle LED here
        } else {
            // Failure: Troubleshooting needed
        }
        
        // Simple delay loop
        for(volatile int i = 0; i < 100000; i++);
    }
}
