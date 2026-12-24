# GL1 coding guidelines

GL1 is an off-grid handheld communicator. It has offline maps with tap-to-route navigation, and an encrypted multi-hop LoRa mesh for texts, push-to-talk voice and live friend tracking. Built for backcountry hiking in Ontario, Canada.

## Build

- ESP-IDF **v5.5.4**, firmware in **C (gnu17)**. No C++ and no Arduino. PC tools are Python 3 in `tools/`.
- `firmware/handheld`: ESP32-P4 main device (Waveshare ESP32-P4-WIFI6-Touch-LCD-4.3), target `esp32p4`.
- `firmware/node`: XIAO ESP32-S3 + Wio-SX1262 relay/parrot node, target `esp32s3`.
- `firmware/components`: shared components, pulled in through `EXTRA_COMPONENT_DIRS`.
- Build: `idf.py set-target <target>` once, then `idf.py build`. The dev machine is Windows (PowerShell, COM ports).
- `master` must build for BOTH targets before anything is merged.

## Code style

- ESP-IDF style: 4 spaces. Function braces on their own line, control-flow braces on the same line.
- `snake_case` names, prefixed with the component name (`sx1262_`, `mesh_`, `packet_`, `crypto_`). Types end in `_t`, constants in `UPPER_SNAKE`.
- Anything not in a public header is `static`. Headers use `#pragma once`.
- Every pin goes in one `board_pins.h` per project. No magic numbers.
- Fixed-width integer types for anything sent over the air or stored.

## Errors, logging, concurrency

- Return `esp_err_t`, check every call, and propagate with `ESP_RETURN_ON_ERROR`. `ESP_ERROR_CHECK` is allowed only during startup in `app_main`.
- Log with `ESP_LOGx` and one `static const char *TAG` per file. Never `printf`.
- One FreeRTOS task per subsystem. Tasks talk through queues and event groups, not shared globals.
- ISRs are `IRAM_ATTR` and minimal: notify or queue, then return. No blocking or logging in an ISR.
- Radio and audio paths use static buffers, no `malloc`. Large data (map tiles) goes in PSRAM.

## Components

- Layout: `include/`, `src/`, `CMakeLists.txt`, `README.md`.
- Dependency direction: app -> mesh -> packet/crypto -> radio driver -> ESP-IDF. Never the other way round.
- Write hardware-free logic (packet encoding, routing) so it can be unit tested with Unity.

## Git

- Branches: `feat/...`, `fix/...`, `docs/...`. Conventional Commits with the component as scope, e.g. `feat(sx1262): add TX done interrupt`.
- Small focused commits. Never commit secrets (Wi-Fi passwords, keys, tokens).

## Licences (important: may be sold later)

- Allowed: MIT, BSD, Apache-2.0, ISC, zlib, public domain.
- NOT allowed: GPL, LGPL, AGPL. That includes Meshtastic, Flipper firmware and Bruce. Never copy their code.
- List every third-party library in `THIRD_PARTY.md` with its licence and version.

## Radio and legal

- 902-928 MHz, within ISED licence-exempt limits.
- No jamming, deauth or deliberate interference features.
- Learning-toolkit features only target the owner's own gear and networks.

## Docs

- The root README gets updated only when a feature actually works.
- Each component README covers what it does, its API and a usage example.
- Comments explain why, not what.
