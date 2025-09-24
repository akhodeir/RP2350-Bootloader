#!/bin/bash
# Build RP2350 Boot3 Bootloader

set -e

echo "=== Building RP2350 Boot3 Bootloader ==="

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

# Check environment
if [ -z "$PICO_SDK_PATH" ]; then
    echo "Error: PICO_SDK_PATH not set"
    echo "Please set PICO_SDK_PATH to point to your pico-sdk directory"
    exit 1
fi

# Clean and build
echo "Cleaning previous build..."
rm -rf build

echo "Configuring CMake..."
cmake -B build -DCMAKE_BUILD_TYPE=Release

echo "Building bootloader..."
make -C build -j$(nproc 2>/dev/null || echo 4)

echo ""
echo "=== Build Complete ==="
ls -lh build/rp2350_bootloader.*

if [ -f "build/rp2350_bootloader.uf2" ]; then
    echo ""
    echo "✅ Bootloader ready: rp2350_bootloader.uf2"
    echo "Size: $(stat -f%z build/rp2350_bootloader.uf2 2>/dev/null || stat -c%s build/rp2350_bootloader.uf2) bytes"
else
    echo "❌ UF2 file not generated"
fi