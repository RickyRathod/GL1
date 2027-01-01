# GL1 coding guidelines

GL1 is an off-grid handheld communicator. It has offline maps with tap-to-route navigation, and an encrypted multi-hop LoRa mesh for texts, push-to-talk voice and live friend tracking. Built for backcountry hiking in Ontario, Canada.

These rules apply to the whole repo. The formatting rules are enforced by `.clang-format` in the repo root, so most of section "C style" happens automatically when a file is formatted.

## Build

- ESP-IDF **v5.5.4**, firmware in **C (gnu17)**. No C++ and no Arduino. PC tools are Python 3 in `tools/`.
- `firmware/handheld`: ESP32-P4 main device (Waveshare ESP32-P4-WIFI6-Touch-LCD-4.3), target `esp32p4`.
- `firmware/node`: XIAO ESP32-S3 + Wio-SX1262 relay/parrot node, target `esp32s3`.
- `firmware/components`: shared components, pulled in through `EXTRA_COMPONENT_DIRS`.
- Build: `idf.py set-target <target>` once, then `idf.py build`. The dev machine is Windows (PowerShell, COM ports).
- `master` must build for BOTH targets before anything is merged.

## Formatting

- Every `.c` and `.h` file is formatted with clang-format using the root `.clang-format`, before every commit.
- VS Code: **Format Document** (`Shift+Alt+F`). The C/C++ extension picks up `.clang-format` automatically.
- Terminal: `clang-format -i <file>`, or to check without changing anything: `clang-format --dry-run --Werror <file>`.
- Whoever writes or edits C code, a person or a tool, formats the changed files before committing.
- Don't hand-format against the tool. If clang-format makes a line ugly, the line is usually too long or too clever: split it up.
- The formatter can't check everything. Naming, comments, magic numbers, enum values and blank lines inside functions are still on you.

## C style

### Whitespace

- Indent with 4 spaces, never tabs. No trailing spaces.
- One space around binary operators and after commas and keywords: `if (a + b) {`, not `if(a+b){`.
- The pointer star goes next to the name: `int *ptr;`, not `int* ptr;` or `int * ptr;`.

### Blank lines

- Every file ends with exactly one newline.
- At most two blank lines in a row in a file, and at most one inside a function.

### Line length

- Hard limit 100 columns. Aim for 80.
- If a line is too long, split it into named intermediate values before wrapping it:

```c
bool radio_idle  = !sx1262_is_busy(radio);
bool queue_ready = tx_queue_len > 0 && tx_queue_len <= TX_QUEUE_MAX;
if (radio_idle && queue_ready) {
```

- A trailing comment that would push a line past 100 goes on its own line above instead.

### Braces

- Opening brace on its own line for functions, on the same line for everything else.
- `else` starts on a new line after the closing brace.
- Braces are mandatory, even around one-line bodies.

```c
static esp_err_t sx1262_check_len(size_t len)
{
    if (len == 0) {
        return ESP_ERR_INVALID_ARG;
    }
    else if (len > SX1262_MAX_PAYLOAD) {
        return ESP_ERR_INVALID_SIZE;
    }
    else {
        return ESP_OK;
    }
}
```

### Naming

- `snake_case`, prefixed with the component name (`sx1262_`, `mesh_`, `packet_`, `crypto_`).
- Types end in `_t`. Constants and macros are `UPPER_SNAKE`.
- Anything not in a public header is `static`.
- Functions with no parameters say so: `void mesh_start(void);`, never `void mesh_start();`.

### Enums

- Every enum is named. A `typedef enum` ends in `_t`. A plain `enum` tag ends in `_e`.
- Give explicit values to any enum that is sent over the air, stored in flash or used by the PC tools, and mark it as fixed. Renumbering those breaks devices running older firmware.

```c
typedef enum {
    PACKET_TYPE_TEXT  = 0, /* Over the air: never reorder or reuse */
    PACKET_TYPE_VOICE = 1,
    PACKET_TYPE_ACK   = 2,
} packet_type_t;
```

- Enums used only inside one file can go without values. New entries go at the bottom anyway.

### Booleans

- Use `bool` with `true` and `false` from `<stdbool.h>`. No `TRUE`/`FALSE` macros, no `int` flags.

### Headers and includes

- Headers use `#pragma once`.
- Include only what the file uses. Put something in a header only if more than one file needs it.
- Include order: the file's own header, a blank line, then ESP-IDF and system headers, then other GL1 components. clang-format sorts within each group.
- When it isn't obvious why a header is included, say so: `#include "esp_timer.h" /* esp_timer_get_time() */`.

### Comments

- Comments explain why, not what.
- All comments use `/* ... */`, single-line ones too. No `//`.
- Function comments use `/** ... */` and go above the function, in the header for public functions.
- Keep function comments short: one line for what it does, then one `@param` per parameter and a `@return`. Leave out `@param` or `@return` if there is nothing to describe.
- Anything longer, like timing details, goes in an inline comment next to the code it explains.
- Datasheet facts get a section reference, e.g. `(section 8.3.1)`, with the datasheet's full name and revision at the top of the file.

```c
/**
 * Waits until the radio can take a new command.
 *
 * @param pin_busy    BUSY pin, high while the radio is working
 * @param timeout_ms  Longest time to wait, in milliseconds
 * @return ESP_OK when ready, ESP_ERR_TIMEOUT if still busy
 */
```

### Vertical alignment

- Line up related assignments, `#define` values and trailing comments in columns. clang-format does this for consecutive lines.

### Magic numbers

- No unexplained numbers. Give the value a name, or at least a comment that says where it comes from.

```c
#define SX1262_REG_LORA_SYNC_WORD 0x0740 /* Table 12-1, default 0x1424 */
```

- Obvious values don't need a name: `vTaskDelay(pdMS_TO_TICKS(1000))` is fine.
- Every pin goes in one `board_pins.h` per project.
- Use fixed-width integer types (`uint8_t`, `int16_t`, ...) for anything sent over the air or stored.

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

## Python tools

- PEP 8, 4 spaces, 100 columns, type hints on public functions.

## Git

- Branches: `feat/...`, `fix/...`, `docs/...`. Conventional Commits with the component as scope, e.g. `feat(sx1262): add TX done interrupt`.
- Small focused commits. Formatting-only changes go in their own `style:` commit.
- Never commit secrets (Wi-Fi passwords, keys, tokens).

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
