#!/bin/bash
# Create Combined Boot3 + Application Firmware

set -e

echo "=== Creating Combined RP2350 Firmware ==="

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

# File paths
BOOTLOADER_BIN="../bootloader/build/rp2350_bootloader.bin"
APP_BIN="../test_app/build/rp2350_test_app.bin"
COMBINED_BIN="combined_firmware.bin"
COMBINED_UF2="combined_firmware.uf2"

# Check if files exist
if [ ! -f "$BOOTLOADER_BIN" ]; then
    echo "Error: Bootloader binary not found at $BOOTLOADER_BIN"
    echo "Please run: cd ../bootloader && ./build_bootloader.sh"
    exit 1
fi

if [ ! -f "$APP_BIN" ]; then
    echo "Error: Application binary not found at $APP_BIN"
    echo "Please run: cd ../test_app && ./build_app.sh"
    exit 1
fi

echo "Using bootloader: $(basename "$BOOTLOADER_BIN") ($(stat -f%z "$BOOTLOADER_BIN" 2>/dev/null || stat -c%s "$BOOTLOADER_BIN") bytes)"
echo "Using application: $(basename "$APP_BIN") ($(stat -f%z "$APP_BIN" 2>/dev/null || stat -c%s "$APP_BIN") bytes)"

# Create 64KB image filled with 0xFF
echo "Creating combined firmware image..."
dd if=/dev/zero bs=1 count=65536 | tr '\000' '\377' > "$COMBINED_BIN"

# Place bootloader at offset 0x0000 (start of flash)
dd if="$BOOTLOADER_BIN" of="$COMBINED_BIN" bs=1 conv=notrunc

# Place application at offset 0x8000 (32KB)
dd if="$APP_BIN" of="$COMBINED_BIN" bs=1 seek=32768 conv=notrunc

# Convert to UF2 using available picotool
PICOTOOL_PATHS=(
    "/Users/kgahmed/Desktop/GitHub/RP2350/ardupilot/libraries/AP_HAL_RP2350/bootloader/build/picotool-build/picotool"
    "$PICO_SDK_PATH/../picotool/build/picotool"
    "/usr/local/bin/picotool"
    "picotool"
)

PICOTOOL=""
for tool in "${PICOTOOL_PATHS[@]}"; do
    if [ -x "$tool" ] || command -v "$tool" >/dev/null 2>&1; then
        PICOTOOL="$tool"
        break
    fi
done

if [ -z "$PICOTOOL" ]; then
    echo "Warning: picotool not found, UF2 conversion skipped"
    echo "Available: $COMBINED_BIN"
else
    echo "Converting to UF2 using: $PICOTOOL"
    "$PICOTOOL" uf2 convert "$COMBINED_BIN" "$COMBINED_UF2" --family 0xe48bff58
    echo "✅ Combined firmware ready: $COMBINED_UF2"
fi

echo ""
echo "=== Combined Firmware Created ==="
echo "Memory Layout:"
echo "  0x10000000-0x10007FFF: Bootloader ($(stat -f%z "$BOOTLOADER_BIN" 2>/dev/null || stat -c%s "$BOOTLOADER_BIN") bytes)"
echo "  0x10008000-0x1000FFFF: Application ($(stat -f%z "$APP_BIN" 2>/dev/null || stat -c%s "$APP_BIN") bytes)"
echo ""
echo "Generated files:"
if [ -f "$COMBINED_UF2" ]; then
    echo "  - UF2: $COMBINED_UF2 ($(stat -f%z "$COMBINED_UF2" 2>/dev/null || stat -c%s "$COMBINED_UF2") bytes)"
fi
echo "  - BIN: $COMBINED_BIN ($(stat -f%z "$COMBINED_BIN" 2>/dev/null || stat -c%s "$COMBINED_BIN") bytes)"
echo ""
if [ -f "$COMBINED_UF2" ]; then
    echo "Flash $COMBINED_UF2 to test complete Boot3 → Application sequence"
else
    echo "Use $COMBINED_BIN with external UF2 conversion tool"
fi