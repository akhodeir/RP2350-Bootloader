#!/bin/bash
# Build RP2350 Test Application

set -e

echo "=== Building RP2350 Test Application ==="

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

echo "Building test application..."
make -C build -j$(nproc 2>/dev/null || echo 4)

echo ""
echo "=== Build Complete ==="
ls -lh build/rp2350_test_app.*

if [ -f "build/rp2350_test_app.uf2" ]; then
    echo ""
    echo "✅ Test application ready: rp2350_test_app.uf2"
    echo "Size: $(stat -f%z build/rp2350_test_app.uf2 2>/dev/null || stat -c%s build/rp2350_test_app.uf2) bytes"
else
    echo "❌ UF2 file not generated"
fi