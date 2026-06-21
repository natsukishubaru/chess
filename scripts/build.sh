#!/usr/bin/env bash
# Convenience build script for Linux/macOS
set -e

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
PROJECT_DIR="$(dirname "$SCRIPT_DIR")"
BUILD_DIR="$PROJECT_DIR/build"
BUILD_TYPE="${1:-Release}"   # Pass "Debug" as first arg for debug build

echo "=== Chess Build ==="
echo "Project: $PROJECT_DIR"
echo "Build type: $BUILD_TYPE"

# Create build directory
mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"

# Configure
cmake "$PROJECT_DIR" \
    -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
    -DCMAKE_EXPORT_COMPILE_COMMANDS=ON

# Build (use all available cores)
cmake --build . --parallel "$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 4)"

echo ""
echo "=== Build successful! ==="
echo "Binary: $BUILD_DIR/bin/chess"
echo ""
echo "Run with:"
echo "  $BUILD_DIR/bin/chess"
