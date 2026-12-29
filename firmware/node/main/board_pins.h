#pragma once

// Pin map for the node: Seeed XIAO ESP32-S3 + Wio-SX1262 kit.
// The radio pins are fixed by the kit's board-to-board connector.

#include "soc/gpio_num.h"

// SX1262 SPI bus
#define PIN_LORA_NSS    GPIO_NUM_41     // Chip select, active low
#define PIN_LORA_SCK    GPIO_NUM_7
#define PIN_LORA_MISO   GPIO_NUM_8
#define PIN_LORA_MOSI   GPIO_NUM_9

// SX1262 control lines
#define PIN_LORA_RESET  GPIO_NUM_42     // Output, active low
#define PIN_LORA_BUSY   GPIO_NUM_40     // Input, high while the radio can't accept a command
#define PIN_LORA_DIO1   GPIO_NUM_39     // Input, radio interrupt (TX done, RX done, timeout)
#define PIN_LORA_RF_SW  GPIO_NUM_38     // Output, antenna switch control

// User interface
#define PIN_USER_BUTTON GPIO_NUM_21
#define PIN_USER_LED    GPIO_NUM_48
