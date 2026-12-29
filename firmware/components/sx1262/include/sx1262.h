#pragma once

#include "driver/gpio.h"
#include "driver/spi_master.h"

/**
 * Board-specific wiring for one SX1262.
 *
 * The app initialises the SPI bus (SCK, MISO, MOSI) before handing it over, so
 * the radio can share the bus with other devices on future boards.
 */
typedef struct {
    spi_host_device_t spi_host;  // Bus already set up with spi_bus_initialize()
    int spi_clock_hz;            // SX1262 maximum is 16 MHz
    gpio_num_t pin_nss;          // Chip select, active low
    gpio_num_t pin_reset;        // Active low
    gpio_num_t pin_busy;         // High while the radio can't accept a command
    gpio_num_t pin_dio1;         // Radio interrupt
    gpio_num_t pin_rf_sw;        // Antenna switch, GPIO_NUM_NC if the board has none
} sx1262_config_t;
