# 通信协议实现 - 文件说明

## 📁 新增文件清单

### 1. Core/Inc/protocol_handler.h
通信协议处理头文件，定义了所有协议结构和函数声明。

### 2. Core/Src/protocol_handler.c
通信协议核心实现:
- 状态机接收解析
- 帧头检测、校验和验证
- 指令解析 (0x12 机械臂, 0x13 吸盘, 0x10 底盘等)
- 关节反馈发送

### 3. Core/Inc/arm_controller.h
机械臂控制器头文件

### 4. Core/Src/arm_controller.c
机械臂控制器实现:
- 协议指令 → 电机控制转换
- 吸盘控制
- 与 DM4310 电机驱动集成

### 5. Core/Src/main.c (更新)
集成了协议处理的主程序:
- 协议初始化
- 机械臂控制器初始化
- 主循环调用协议处理

### 6. USB_SETUP.md
CubeMX 中启用 USB CDC 的步骤说明

### 7. USB_INTEGRATION.md
USB CDC 代码集成指南 (非常重要!)

### 8. test_protocol.py
Python 上位机测试工具

---

## 🔧 使用步骤

### Step 1: 启用 USB CDC
1. 打开 `damiao_new1.ioc` 
2. 启用 USB_OTG_FS (Device Only)
3. 添加 USB_DEVICE → CDC
4. 生成代码

### Step 2: 集成协议代码
1. 将 `protocol_handler.h/c` 复制到 Core/Inc/ 和 Core/Src/
2. 将 `arm_controller.h/c` 复制到对应目录
3. 修改 `main.c` (已提供更新版本)
4. 修改 `usbd_cdc_if.c` 添加数据接收处理

详细步骤见: `USB_INTEGRATION.md`

### Step 3: 测试
1. 安装 Python 依赖: `pip install pyserial`
2. 运行测试工具: `python3 test_protocol.py`
3. 选择命令测试机械臂响应

---

## 📡 通信协议

### 帧格式
```
[0x55][0xAA][FuncID][Len][Payload...][CheckSum]
```

### 功能字

| ID | 功能 | 方向 | 载荷 |
|----|------|------|------|
| 0x12 | 机械臂控制 | 上位机→STM32 | J1,J2,J3 (各4字节 float, rad) |
| 0x13 | 吸盘控制 | 上位机→STM32 | 0/1 (1字节) |
| 0x10 | 底盘控制 | 上位机→STM32 | vx,vy,wz (各4字节 float) |
| 0x30 | 关节反馈 | STM32→上位机 | 12腿部+3机械臂+速度 (68字节) |

### 测试命令示例

```python
# 机械臂移动到 (0°, 30°, 30°)
frame = build_protocol_frame(0x12, struct.pack('<fff', 0, 0.524, 0.524))
ser.write(frame)

# 开启吸盘
frame = build_protocol_frame(0x13, bytes([1]))
ser.write(frame)
```

---

## ⚠️ 注意事项

1. **CubeMX 生成代码会覆盖 main.c** - 需要手动合并修改
2. **USB 时钟必须正确** - 确保 USB 时钟为 48MHz
3. **float 字节序** - 使用小端序 (little-endian)
4. **吸盘引脚** - 需要根据实际硬件配置 GPIO
