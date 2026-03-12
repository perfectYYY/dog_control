# 使用 CLion 开发 STM32 完整指南

## 环境准备

### 1. 安装工具链 (Mac)

```bash
# 使用 Homebrew 安装
brew install --cask gcc-arm-embedded

# 或下载 Arm GNU Toolchain
# https://developer.arm.com/downloads/-/arm-gnu-toolchain-downloads
```

### 2. 安装 OpenOCD (烧录工具)

```bash
brew install open-ocd
```

### 3. 安装 CMake

```bash
brew install cmake
```

---

## 项目设置步骤

### 步骤1: 用 CubeMX 生成代码

1. **打开 CubeMX**
   ```bash
   open /Applications/STMicroelectronics/STM32CubeMX.app
   ```

2. **打开项目**
   - 点击 `Open Project`
   - 选择 `~/Desktop/damiao_new1/damiao_new1.ioc`

3. **确认配置**
   - 检查 `System Core` → `RCC` (已配置)
   - 检查 `Connectivity` → `FDCAN1` (已配置)
   - 不需要添加 USB CDC (主人说先不做)

4. **生成代码**
   - 点击 `Project Manager`
   - Toolchain/IDE: 选择 `STM32CubeIDE` 或 `Makefile`
   - 点击 `Generate Code`

### 步骤2: 添加协议代码

将以下文件复制到 Core/Src/:
- `protocol_handler.c`
- `arm_controller.c`

将以下文件复制到 Core/Inc/:
- `protocol_handler.h`
- `arm_controller.h`

### 步骤3: 用 CLion 打开

1. **打开 CLion**
   ```bash
   open -a CLion
   ```

2. **打开项目**
   - File → Open
   - 选择 `~/Desktop/damiao_new1/`

3. **配置 CMake**
   - CLion 应该会自动检测 CMakeLists.txt
   - 如果没有，手动选择 Toolchain: `Embedded (Arm GCC)`

4. **构建**
   - Build → Build Project (⌘F9)

### 步骤4: 烧录

1. **连接调试器**
   - 使用 ST-Link 或 J-Link 连接到开发板

2. **配置烧录**
   - Run → Edit Configurations
   - 添加 OpenOCD 配置:
     ```
     -f /opt/homebrew/share/openocd/scripts/interface/stlink.cfg
     -f /opt/homebrew/share/openocd/scripts/target/stm32h7x.cfg
     ```

3. **烧录**
   - Run → Run (⌃R)

---

## 验证编译

### 使用命令行构建

```bash
cd ~/Desktop/damiao_new1

# 创建构建目录
mkdir -p build
cd build

# 配置
cmake .. -DCMAKE_TOOLCHAIN_FILE=../toolchain.cmake

# 构建
make
```

### 验证输出

```bash
ls -la *.elf *.bin *.hex
```

应该看到:
- `damiao_new1.elf`
- `damiao_new1.bin`
- `damiao_new1.hex`

---

## 常见问题

### Q: CubeMX 在哪里?

A: 如果没安装，从 https://www.st.com/en/development-tools/stm32cubemx.html 下载

### Q: arm-none-eabi-gcc 找不到?

A: 确保已安装:
```bash
which arm-none-eabi-gcc
# 如果没有，添加到 PATH:
export PATH="/Applications/ArmGNUToolchain/14.2.Rel1/arm-none-eabi/bin:$PATH"
```

### Q: 编译报错 "undefined reference"

A: 检查是否添加了所有源文件到 CMakeLists.txt

---

## 协议测试

编译成功后，可以用 Python 测试:

```bash
# 1. 安装 pyserial
pip install pyserial

# 2. 找到 USB 串口
ls /dev/tty.usb*

# 3. 运行测试
python3 ~/Desktop/damiao_new1/test_protocol.py
```

---

有问题随时问本猫哦~ 💕
