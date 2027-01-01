#pragma once

#include <stddef.h>
#include <stdint.h>

#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_err.h"

/*
 * Section numbers below refer to the Semtech SX1261/2 datasheet,
 * DS.SX1261-2.W.APP Rev. 1.2:
 * https://cdn.sparkfun.com/assets/6/b/5/1/4/SX1262_datasheet.pdf
 */

/* LoRa sync word registers and their values after a reset (table 12-1) */
#define SX1262_REG_LORA_SYNC_WORD       0x0740 /* High byte here, low byte at 0x0741 */
#define SX1262_LORA_SYNC_WORD_RESET_MSB 0x14
#define SX1262_LORA_SYNC_WORD_RESET_LSB 0x24

/* Most data bytes one register read or write can carry */
#define SX1262_REG_MAX_DATA 16

/** Board-specific wiring. The app sets up the SPI bus first, so other devices can share it. */
typedef struct {
    spi_host_device_t spi_host; /* Bus already set up with spi_bus_initialize() */
    int spi_clock_hz;           /* SX1262 maximum is 16 MHz (section 8.2) */
    gpio_num_t pin_nss;         /* Chip select, active low (section 8.2) */
    gpio_num_t pin_reset;       /* Active low (section 8.1) */
    gpio_num_t pin_busy;        /* High while the radio can't accept a command (section 8.3.1) */
    gpio_num_t pin_dio1;        /* Radio interrupt (section 8.5) */
    gpio_num_t pin_rf_sw;       /* Antenna switch, GPIO_NUM_NC if the board has none */
} sx1262_config_t;

/** One radio, filled in by sx1262_init(). Not thread safe: use it from one task only. */
typedef struct {
    spi_device_handle_t spi;
    sx1262_config_t config;
} sx1262_t;

/**
 * Sets up the radio's pins, adds it to the SPI bus and resets it.
 *
 * @param radio   Radio to fill in
 * @param config  Wiring and SPI settings, copied into radio
 * @return ESP_OK, ESP_ERR_INVALID_ARG, ESP_ERR_TIMEOUT if the radio stays busy, or a driver error
 */
esp_err_t sx1262_init(sx1262_t *radio, const sx1262_config_t *config);

/**
 * Reads consecutive registers (section 13.2.2).
 *
 * @param radio  Radio to read from
 * @param addr   First register address
 * @param data   Where the bytes read are stored
 * @param len    Number of bytes, 1 to SX1262_REG_MAX_DATA
 * @return ESP_OK, ESP_ERR_INVALID_ARG, ESP_ERR_TIMEOUT if the radio stays busy, or an SPI error
 */
esp_err_t sx1262_read_register(sx1262_t *radio, uint16_t addr, uint8_t *data, size_t len);

/**
 * Writes consecutive registers (section 13.2.1).
 *
 * @param radio  Radio to write to
 * @param addr   First register address
 * @param data   Bytes to write
 * @param len    Number of bytes, 1 to SX1262_REG_MAX_DATA
 * @return ESP_OK, ESP_ERR_INVALID_ARG, ESP_ERR_TIMEOUT if the radio stays busy, or an SPI error
 */
esp_err_t sx1262_write_register(sx1262_t *radio, uint16_t addr, const uint8_t *data, size_t len);
