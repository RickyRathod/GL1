#include "sx1262.h"

#include <string.h>

#include "esp_check.h"
#include "esp_err.h"
#include "esp_log.h"
#include "esp_rom_sys.h" /* esp_rom_delay_us() */
#include "esp_timer.h"

#include "sx1262_regs.h"

/*
 * Section numbers refer to the Semtech SX1261/2 datasheet,
 * DS.SX1261-2.W.APP Rev. 1.2:
 * https://cdn.sparkfun.com/assets/6/b/5/1/4/SX1262_datasheet.pdf
 */

static const char *TAG = "sx1262";

#define SX1262_SPI_MODE         0        /* CPOL = 0, CPHA = 0 (section 8.2) */
#define SX1262_SPI_MAX_CLOCK_HZ 16000000 /* Section 8.2 */
#define SX1262_RESET_LOW_US     200      /* Datasheet: typically 100 us (section 8.1) */
#define SX1262_BUSY_RISE_US     1        /* BUSY rises within 600 ns of a write (section 8.3.1) */
#define SX1262_BUSY_TIMEOUT_MS  100 /* Our own limit, far above the 3.5 ms cold start (table 8-2) */

#define SX1262_WRITE_HEADER_LEN 3 /* Opcode and 2 address bytes (table 13-24) */
#define SX1262_READ_HEADER_LEN  4 /* Opcode, 2 address bytes and a NOP (table 13-25) */

/**
 * Waits until the radio can take a new command (section 8.3.1).
 *
 * @param pin_busy    BUSY pin, high while the radio is working
 * @param timeout_ms  Longest time to wait, in milliseconds
 * @return ESP_OK when ready, ESP_ERR_TIMEOUT if still busy
 */
static esp_err_t sx1262_wait_busy(gpio_num_t pin_busy, uint32_t timeout_ms)
{
    /* esp_timer converted to microseconds, and start timer */
    const int64_t timeout_us = (int64_t)timeout_ms * 1000;
    const int64_t start_us   = esp_timer_get_time();

    while (true) {
        /* If signal is low then pin is ready */
        if (gpio_get_level(pin_busy) == 0) {
            return ESP_OK;
        }

        const int64_t elapsed_us = esp_timer_get_time() - start_us;
        if (elapsed_us >= timeout_us) {
            return ESP_ERR_TIMEOUT;
        }
    }
}

/**
 * Waits for the radio, then swaps bytes with it over SPI.
 *
 * @param radio  Radio to talk to
 * @param tx     Bytes to send
 * @param rx     Where the reply is stored, or NULL to ignore it
 * @param len    Number of bytes to swap
 * @return ESP_OK, ESP_ERR_TIMEOUT if the radio stays busy, or an SPI error
 */
static esp_err_t sx1262_transfer(sx1262_t *radio, const uint8_t *tx, uint8_t *rx, size_t len)
{
    ESP_RETURN_ON_ERROR(sx1262_wait_busy(radio->config.pin_busy, SX1262_BUSY_TIMEOUT_MS), TAG,
                        "radio still busy");

    spi_transaction_t trans = {
        .length    = len * 8, /* ESP-IDF counts in bits */
        .tx_buffer = tx,
        .rx_buffer = rx,
    };

    /* Holds NSS low for the whole transfer, as section 10.2 requires */
    return spi_device_polling_transmit(radio->spi, &trans);
}

/**
 * Restarts the radio with its default settings (section 8.1).
 *
 * @param radio  Radio to reset
 * @return ESP_OK, ESP_ERR_TIMEOUT if the radio stays busy, or a GPIO error
 */
static esp_err_t sx1262_reset(const sx1262_t *radio)
{
    ESP_RETURN_ON_ERROR(gpio_set_level(radio->config.pin_reset, 0), TAG, "reset low failed");
    esp_rom_delay_us(SX1262_RESET_LOW_US);
    ESP_RETURN_ON_ERROR(gpio_set_level(radio->config.pin_reset, 1), TAG, "reset high failed");

    /* The radio calibrates itself now and holds BUSY high until it is done */
    return sx1262_wait_busy(radio->config.pin_busy, SX1262_BUSY_TIMEOUT_MS);
}

/**
 * Sets RESET as an output and BUSY as an input.
 *
 * @param config  Wiring to use
 * @return ESP_OK or a GPIO error
 */
static esp_err_t sx1262_init_pins(const sx1262_config_t *config)
{
    /* Set the level first, so RESET doesn't dip low when it becomes an output */
    ESP_RETURN_ON_ERROR(gpio_set_level(config->pin_reset, 1), TAG, "reset high failed");

    const gpio_config_t reset_config = {
        .pin_bit_mask = 1ULL << config->pin_reset,
        .mode         = GPIO_MODE_OUTPUT,
    };
    ESP_RETURN_ON_ERROR(gpio_config(&reset_config), TAG, "reset pin setup failed");

    const gpio_config_t busy_config = {
        .pin_bit_mask = 1ULL << config->pin_busy,
        .mode         = GPIO_MODE_INPUT,
    };
    return gpio_config(&busy_config);
}

esp_err_t sx1262_init(sx1262_t *radio, const sx1262_config_t *config)
{
    ESP_RETURN_ON_FALSE(radio != NULL && config != NULL, ESP_ERR_INVALID_ARG, TAG, "NULL argument");
    ESP_RETURN_ON_FALSE(config->spi_clock_hz > 0 && config->spi_clock_hz <= SX1262_SPI_MAX_CLOCK_HZ,
                        ESP_ERR_INVALID_ARG, TAG, "SPI clock out of range");
    ESP_RETURN_ON_FALSE(GPIO_IS_VALID_OUTPUT_GPIO(config->pin_nss)
                            && GPIO_IS_VALID_OUTPUT_GPIO(config->pin_reset)
                            && GPIO_IS_VALID_GPIO(config->pin_busy),
                        ESP_ERR_INVALID_ARG, TAG, "invalid pin");

    radio->config = *config;
    ESP_RETURN_ON_ERROR(sx1262_init_pins(config), TAG, "pin setup failed");

    const spi_device_interface_config_t device_config = {
        .mode           = SX1262_SPI_MODE,
        .clock_speed_hz = config->spi_clock_hz,
        .spics_io_num   = config->pin_nss,
        .queue_size     = 1,
    };
    ESP_RETURN_ON_ERROR(spi_bus_add_device(config->spi_host, &device_config, &radio->spi), TAG,
                        "adding the radio to the SPI bus failed");

    const esp_err_t err = sx1262_reset(radio);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "reset failed: %s", esp_err_to_name(err));
        /* Free the bus slot so the caller can try again */
        spi_bus_remove_device(radio->spi);
        radio->spi = NULL;
    }
    return err;
}

esp_err_t sx1262_read_register(sx1262_t *radio, uint16_t addr, uint8_t *data, size_t len)
{
    ESP_RETURN_ON_FALSE(radio != NULL && data != NULL && len > 0 && len <= SX1262_REG_MAX_DATA,
                        ESP_ERR_INVALID_ARG, TAG, "invalid register read");

    /* Everything after the address stays 0: filler that clocks the reply in */
    uint8_t tx[SX1262_READ_HEADER_LEN + SX1262_REG_MAX_DATA] = {0};
    uint8_t rx[SX1262_READ_HEADER_LEN + SX1262_REG_MAX_DATA] = {0};

    tx[0] = SX1262_CMD_READ_REGISTER;
    tx[1] = addr >> 8; /* High byte first */
    tx[2] = addr & 0xFF;

    ESP_RETURN_ON_ERROR(sx1262_transfer(radio, tx, rx, SX1262_READ_HEADER_LEN + len), TAG,
                        "reading register 0x%04x failed", addr);

    /* The bytes before this are status, not register data */
    memcpy(data, &rx[SX1262_READ_HEADER_LEN], len);
    return ESP_OK;
}

esp_err_t sx1262_write_register(sx1262_t *radio, uint16_t addr, const uint8_t *data, size_t len)
{
    ESP_RETURN_ON_FALSE(radio != NULL && data != NULL && len > 0 && len <= SX1262_REG_MAX_DATA,
                        ESP_ERR_INVALID_ARG, TAG, "invalid register write");

    uint8_t tx[SX1262_WRITE_HEADER_LEN + SX1262_REG_MAX_DATA] = {0};

    tx[0] = SX1262_CMD_WRITE_REGISTER;
    tx[1] = addr >> 8; /* High byte first */
    tx[2] = addr & 0xFF;
    memcpy(&tx[SX1262_WRITE_HEADER_LEN], data, len);

    ESP_RETURN_ON_ERROR(sx1262_transfer(radio, tx, NULL, SX1262_WRITE_HEADER_LEN + len), TAG,
                        "writing register 0x%04x failed", addr);

    /* Without this, the next command could check BUSY before it has gone high */
    esp_rom_delay_us(SX1262_BUSY_RISE_US);
    return ESP_OK;
}
