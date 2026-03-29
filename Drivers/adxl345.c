#include "adxl345.h"
#include "I2C.h"
#include <stdint.h>
#include <stdbool.h>

/**
 * @brief Reads the device ID from the ADXL345 sensor using I2C interrupts.
 * @return The device ID (should be 0xE5 for ADXL345), or error code if failed.
 */
static volatile uint8_t adxl345_device_id_result = 0xFF;
static volatile uint8_t adxl345_device_id_error = 0;

static void adxl345_device_id_callback(uint8_t data, uint8_t error) {
    adxl345_device_id_result = data;
    adxl345_device_id_error = error;
}

uint8_t adxl345_read_device_id(void) {
    adxl345_device_id_result = 0xFF;
    adxl345_device_id_error = 0;
    i2c0_set_callback(adxl345_device_id_callback);
    i2c0_start_transfer_int(ADXL345_I2C_ADDR, ADXL345_DEVID);

    // Wait for transfer to complete (busy-wait)
    extern volatile uint8_t i2c_transfer_complete;
    extern volatile uint8_t i2c_error;
    uint32_t timeout = 1000000;
    while (!i2c_transfer_complete && !i2c_error && --timeout);

    if (adxl345_device_id_error || timeout == 0) {
        return 0xEE; // Error code
    }
    return adxl345_device_id_result;
}

/*
Explanation of each line:
- #include "adxl345.h": Includes the header with register definitions for ADXL345.
- #include "I2C.h": Includes the I2C function prototypes and constants.
- #include <stdint.h>: For standard integer types like uint8_t.
- adxl345_read_device_id(): Function to read the device ID from the sensor.
- device_id = 0xFF: Initialize the variable to a default error value.
- i2c0_read_multiple_bytes(...): Calls the I2C read function to read 1 byte from the DEVID register of ADXL345.
- If the I2C read fails, return 0xEE as an error code.
- If successful, return the value read from the device (should be 0xE5 for ADXL345).
*/ 