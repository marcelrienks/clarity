#!/usr/bin/env bash
# Layering check (docs/architecture.md, Layers). Two rules:
#  1. lib/core must stay free of Arduino, LVGL, FreeRTOS and ESP-IDF headers.
#  2. The UI layers (src/ui, src/panels, include/ui, include/panels) must not include hal/ headers or Arduino.h, and
#     hal must not include ui/ or panels/ headers. DisplayDriver is the only LVGL user in hal.
set -euo pipefail

cd "$(dirname "$0")/.."

failed=0
SOURCES=(--include='*.h' --include='*.hpp' --include='*.cpp' --include='*.c')

# Rule 1
CORE_DIR="lib/core"
FORBIDDEN='#[[:space:]]*include[[:space:]]*[<"](Arduino\.h|lvgl[./]|lv_conf\.h|freertos/|FreeRTOS|esp_|esp32|driver/|soc/|nvs|Preferences\.h|LovyanGFX|WiFi|SPI\.h|Wire\.h)'

if [ ! -d "$CORE_DIR" ]; then
    echo "check_layering: $CORE_DIR does not exist" >&2
    exit 1
fi

if matches=$(grep -rnE "$FORBIDDEN" "$CORE_DIR" "${SOURCES[@]}"); then
    echo "check_layering: forbidden platform includes in $CORE_DIR:" >&2
    echo "$matches" >&2
    failed=1
fi

# Rule 2: ui and panels do not reach the hardware
UI_DIRS=(src/ui src/panels include/ui include/panels)
UI_FORBIDDEN='#[[:space:]]*include[[:space:]]*[<"](Arduino\.h|hal/)'

for dir in "${UI_DIRS[@]}"; do
    if [ ! -d "$dir" ]; then
        echo "check_layering: $dir does not exist" >&2
        exit 1
    fi
done

if matches=$(grep -rnE "$UI_FORBIDDEN" "${UI_DIRS[@]}" "${SOURCES[@]}"); then
    echo "check_layering: hal or Arduino includes in the UI layers (src/ui, src/panels):" >&2
    echo "$matches" >&2
    failed=1
fi

# Rule 2b: hal does not reach up into the UI
HAL_FORBIDDEN='#[[:space:]]*include[[:space:]]*[<"](ui/|panels/)'
if [ ! -d src/hal ]; then
    echo "check_layering: src/hal does not exist" >&2
    exit 1
fi
if matches=$(grep -rnE "$HAL_FORBIDDEN" src/hal "${SOURCES[@]}"); then
    echo "check_layering: ui or panels includes in src/hal:" >&2
    echo "$matches" >&2
    failed=1
fi

if [ "$failed" -ne 0 ]; then
    exit 1
fi

echo "check_layering: OK"
