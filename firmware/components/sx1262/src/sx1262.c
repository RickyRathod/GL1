#include "sx1262.h"

#include "esp_err.h"
#include "esp_timer.h"

// Section numbers refer to the Semtech SX1261/2 datasheet,
// DS.SX1261-2.W.APP Rev. 1.2:
// https://cdn.sparkfun.com/assets/6/b/5/1/4/SX1262_datasheet.pdf

/**
 * Waits until the radio can take a new command.
 *
 * BUSY is high while the radio's internal state machine is working, and goes
 * low once it is ready (section 8.3.1).
 *
 * Returns ESP_OK once BUSY is low, or ESP_ERR_TIMEOUT if it is still high after
 * timeout_ms.
 */
static esp_err_t sx1262_wait_busy(gpio_num_t pin_busy, uint32_t timeout_ms)
{
    // TODO: poll pin_busy until it is low or timeout_ms has passed
    return ESP_ERR_NOT_SUPPORTED;
}
