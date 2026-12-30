#pragma once

#include "driver/gpio.h"
#include "driver/spi_master.h"

// Section numbers below refer to the Semtech SX1261/2 datasheet,
// DS.SX1261-2.W.APP Rev. 1.2:
// https://cdn.sparkfun.com/assets/6/b/5/1/4/SX1262_datasheet.pdf

/**
 * Board-specific wiring for one SX1262.
 *
 * The app initialises the SPI bus (SCK, MISO, MOSI) before handing it over, so
 * the radio can share the bus with other devices on future boards.
 */
typedef struct {
    spi_host_device_t spi_host;  // Bus already set up with spi_bus_initialize()
    int spi_clock_hz;            // SX1262 maximum is 16 MHz (section 8.2)
    gpio_num_t pin_nss;          // Chip select, active low (section 8.2)
    gpio_num_t pin_reset;        // Active low (section 8.1)
    gpio_num_t pin_busy;         // High while the radio can't accept a command (section 8.3.1)
    gpio_num_t pin_dio1;         // Radio interrupt (section 8.5)
    gpio_num_t pin_rf_sw;        // Antenna switch, GPIO_NUM_NC if the board has none
} sx1262_config_t;
