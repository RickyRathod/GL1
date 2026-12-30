#pragma once

// Pin map for the node: Seeed XIAO ESP32-S3 + Wio-SX1262 kit.
// The radio pins are fixed by the kit's board-to-board connector.
//
// Sources:
// [1] Wio-SX1262 for XIAO schematic V1.0 (radio signal -> connector J3)
//     https://files.seeedstudio.com/products/SenseCAP/Wio_SX1262/Schematic_Diagram_Wio-SX1262_for_XIAO.pdf
// [2] XIAO ESP32-S3 schematic, sheet 4 (connector J3 -> ESP32-S3 GPIO)
//     https://files.seeedstudio.com/wiki/SeeedStudio-XIAO-ESP32S3/new-res/202003751_XIAO%20ESP32S3_v1.4_SCH_260226.pdf.pdf
//
// The two schematics number the same connector differently, so each pin below
// lists its J3 pin in [1], then in [2].

#include "soc/gpio_num.h"

// SX1262 SPI bus
#define PIN_LORA_NSS    GPIO_NUM_41     // Chip select, active low. J3: [1] 9, [2] 26
#define PIN_LORA_SCK    GPIO_NUM_7      // J3: [1] 6, [2] 3
#define PIN_LORA_MISO   GPIO_NUM_8      // J3: [1] 8, [2] 4
#define PIN_LORA_MOSI   GPIO_NUM_9      // J3: [1] 10, [2] 5

// SX1262 control lines
#define PIN_LORA_RESET  GPIO_NUM_42     // Output, active low. J3: [1] 7, [2] 27
#define PIN_LORA_BUSY   GPIO_NUM_40     // Input, high while the radio can't accept a command. J3: [1] 11, [2] 25
#define PIN_LORA_DIO1   GPIO_NUM_39     // Input, radio interrupt (TX done, RX done, timeout). J3: [1] 13, [2] 24
#define PIN_LORA_RF_SW  GPIO_NUM_38     // Output, antenna switch control. J3: [1] 15, [2] 23

// User interface, on the Wio-SX1262 board [1]
#define PIN_USER_BUTTON GPIO_NUM_21     // K1, pressed = low. Shared with the XIAO's own LED (D3 in [2]). J3: [1] 29, [2] 16
#define PIN_USER_LED    GPIO_NUM_48     // D1, high = on. J3: [1] 19, [2] 21
