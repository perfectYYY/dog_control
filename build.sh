#!/bin/bash
# build.sh - 构建脚本 for damiao_new1

set -e

PROJECT_DIR="$(cd "$(dirname "$0")" && pwd)"
BUILD_DIR="$PROJECT_DIR/build"

echo "======================================"
echo "Building damiao_new1 for STM32H723"
echo "======================================"

# 创建构建目录
mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"

# 配置 CMake
cmake .. \
    -DCMAKE_BUILD_TYPE=Debug \
    -G "Unix Makefiles"

# 编译
make -j$(nproc)

# 生成 hex 和 bin
make

echo ""
echo "======================================"
echo "Build complete!"
echo "======================================"
echo "ELF: $BUILD_DIR/damiao_new1.elf"
echo "HEX: $BUILD_DIR/damiao_new1.hex"
echo "BIN: $BUILD_DIR/damiao_new1.bin"
echo ""

# 可选: 立即烧录
if [ "$1" = "flash" ]; then
    echo "Flashing..."
    openocd -f "$PROJECT_DIR/openocd/stm32h723.cfg" \
        -c "program $BUILD_DIR/damiao_new1.elf verify reset exit"
    echo "Done!"
fi
