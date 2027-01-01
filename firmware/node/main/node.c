#include "driver/spi_master.h"
#include "esp_err.h"
#include "esp_log.h"

#include "board_pins.h"
#include "sx1262.h"

static const char *TAG = "node";

#define LORA_SPI_HOST     SPI2_HOST
#define LORA_SPI_CLOCK_HZ 2000000 /* Slow for first bring-up, the radio allows 16 MHz */

/**
 * Sets up the SPI bus that the radio sits on.
 *
 * @return ESP_OK or an SPI driver error
 */
static esp_err_t node_init_spi_bus(void)
{
    const spi_bus_config_t bus_config = {
        .sclk_io_num   = PIN_LORA_SCK,
        .miso_io_num   = PIN_LORA_MISO,
        .mosi_io_num   = PIN_LORA_MOSI,
        .quadwp_io_num = GPIO_NUM_NC,
        .quadhd_io_num = GPIO_NUM_NC,
    };

    /* Without DMA a transfer is limited to 64 bytes: enough for registers, but
     * full-size LoRa packets will need it */
    return spi_bus_initialize(LORA_SPI_HOST, &bus_config, SPI_DMA_DISABLED);
}

/**
 * Reads the LoRa sync word, whose reset value is known, to prove SPI works.
 *
 * @param radio  Radio to check
 * @return ESP_OK, ESP_ERR_INVALID_RESPONSE for a wrong value, or a read error
 */
static esp_err_t node_check_radio(sx1262_t *radio)
{
    uint8_t sync_word[2] = {0};
    const esp_err_t err =
        sx1262_read_register(radio, SX1262_REG_LORA_SYNC_WORD, sync_word, sizeof(sync_word));
    if (err != ESP_OK) {
        return err;
    }

    ESP_LOGI(TAG, "sync word: 0x%02x 0x%02x", sync_word[0], sync_word[1]);
    if (sync_word[0] != SX1262_LORA_SYNC_WORD_RESET_MSB
        || sync_word[1] != SX1262_LORA_SYNC_WORD_RESET_LSB) {
        return ESP_ERR_INVALID_RESPONSE;
    }
    return ESP_OK;
}

void app_main(void)
{
    ESP_ERROR_CHECK(node_init_spi_bus());

    const sx1262_config_t radio_config = {
        .spi_host     = LORA_SPI_HOST,
        .spi_clock_hz = LORA_SPI_CLOCK_HZ,
        .pin_nss      = PIN_LORA_NSS,
        .pin_reset    = PIN_LORA_RESET,
        .pin_busy     = PIN_LORA_BUSY,
        .pin_dio1     = PIN_LORA_DIO1,
        .pin_rf_sw    = PIN_LORA_RF_SW,
    };
    sx1262_t radio = {0};

    esp_err_t err = sx1262_init(&radio, &radio_config);
    if (err == ESP_OK) {
        err = node_check_radio(&radio);
    }

    if (err == ESP_OK) {
        ESP_LOGI(TAG, "radio OK");
    }
    else {
        ESP_LOGE(TAG, "radio check failed: %s", esp_err_to_name(err));
    }
}
