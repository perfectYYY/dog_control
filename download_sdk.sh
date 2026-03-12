#!/bin/bash
# download_stm32h7_sdk.sh
# 下载完整的 STM32H7 HAL 库

set -e

SDK_URL="https://www.st.com/content/ccc/resource/technical/software/firmware/group1/86/1d/98/5e/f1/2a/43/03/stm32h7_spi_driver.zip/files/STM32H7_SPI_Driver.zip"

echo "======================================"
echo "下载 STM32H7 SDK..."
echo "======================================"

# 下载 STM32CubeH7 包
# 注意：需要从 ST 官网手动下载
# https://www.st.com/en/development-tools/stm32cubemx.html

echo ""
echo "请手动执行以下步骤:"
echo "1. 访问 https://www.st.com/en/development-tools/stm32cubemx.html"
echo "2. 下载 STM32CubeH7 (版本 1.12.1 或更新)"
echo "3. 解压并将 Drivers 目录替换到项目根目录"
echo ""
echo "或者，从 Keil 项目目录复制完整的 Drivers:"
echo "找到 Keil 安装目录中的 STM32H7xx_HAL_Driver"
echo ""

# 另一种方法：使用 ST 官方 GitHub
echo "尝试从 GitHub 获取..."
git clone --depth 1 https://github.com/STMicroelectronics/STM32H7xx_hal_driver.git /tmp/STM32H7_hal || true

echo ""
echo "如果以上方法都不行，请手动替换 Drivers 目录"
