# USB CDC 集成指南

## 概述

本指南说明如何在 STM32CubeMX 生成 USB CDC 代码后，集成协议处理模块。

## 步骤 1: 在 CubeMX 中启用 USB CDC

1. 打开 `damiao_new1.ioc`
2. 找到 **USB_OTG_FS** 
3. 模式选择: **Device_Only**
4. 勾选 **Active**

### Middleware 配置

在 **Middleware and Software Packages** 中:
1. 选择 **USB_DEVICE**
2. 类选择: **Communication Device Class (Virtual Port Com)**
3. 参数设置:
   - Virtual Port ID: VCP

### 生成代码

点击 **Generate Code**

---

## 步骤 2: 修改 usbd_cdc_if.c

找到 `usbd_cdc_if.c` 文件中的 `CDC_Receive_FS` 函数，添加协议数据处理：

```c
// usbd_cdc_if.c

// 在文件顶部添加协议头文件
#include "protocol_handler.h"

// 找到 CDC_Receive_FS 函数，修改如下:
static int8_t CDC_Receive_FS(uint8_t* Buf, uint32_t *Len)
{
    /* USER CODE BEGIN 6 */
    
    // 处理接收到的数据 - 调用协议处理函数
    Process_USB_Data(Buf, *Len);
    
    USBD_CDC_SetRxBuffer(&hUsbDeviceFS, &Buf[0]);
    USBD_CDC_ReceivePacket(&hUsbDeviceFS);
    
    return (USBD_OK);
    /* USER CODE END 6 */
}
```

---

## 步骤 3: 添加头文件引用

在 `usbd_cdc_if.c` 文件顶部添加:

```c
/* USER CODE BEGIN INCLUDE */
#include "protocol_handler.h"
/* USER CODE END INCLUDE */
```

---

## 步骤 4: 添加 Process_USB_Data 函数

在 `main.c` 中已经有这个函数了，但需要在 USB 文件中声明:

在 `usbd_cdc_if.h` 中添加声明:
```c
/* USER CODE BEGIN 7 */
void Process_USB_Data(uint8_t* data, uint32_t length);
/* USER CODE END 7 */
```

---

## 测试方法

### 1. 上位机发送测试命令

使用 Python 脚本测试:

```python
import serial
import struct

# 协议帧构建
def build_protocol_frame(func_id, payload):
    head1 = 0x55
    head2 = 0xAA
    length = len(payload)
    frame = bytes([head1, head2, func_id, length])
    frame += payload
    checksum = sum(frame) & 0xFF
    frame += bytes([checksum])
    return frame

# 测试: 机械臂关节控制 (0x12)
# joint1=0°, joint2=30°, joint3=45°
joint1 = 0.0
joint2 = 30.0 * 3.14159 / 180.0
joint3 = 45.0 * 3.14159 / 180.0

payload = struct.pack('<f', joint1)  # 小端序 float
payload += struct.pack('<f', joint2)
payload += struct.pack('<f', joint3)

frame = build_protocol_frame(0x12, payload)

# 发送
ser = serial.Serial('/dev/ttyUSB0', 115200)  # 替换为您的串口
ser.write(frame)
print(f"发送: {frame.hex()}")
```

### 2. 验证步骤

1. 编译并烧录固件到 STM32
2. 连接 USB 到上位机
3. 打开串口终端 (115200 波特率)
4. 发送上述测试命令
5. 观察机械臂是否响应

---

## 故障排除

### 问题: USB 无法识别

1. 检查 USB 线是否支持数据通信
2. 确认 CubeMX 中 USB 时钟配置正确 (48MHz)
3. 检查 USB 引脚 (D+/D-) 是否正确

### 问题: 机械臂无响应

1. 检查 CAN 总线连接
2. 确认电机是否使能
3. 使用示波器检查 CAN 信号
4. 调试: 在 `Protocol_ProcessByte` 中添加 LED 闪烁

### 问题: 校验和错误

1. 确认字节序正确 (小端序)
2. 检查 payload 长度是否正确
3. 验证上位机和 STM32 的 float 格式一致

---

## 通信协议速查

| 功能ID | 方向 | 载荷长度 | 说明 |
|--------|------|----------|------|
| 0x12 | 上位机→STM32 | 12字节 | 机械臂控制 (joint1,2,3) |
| 0x13 | 上位机→STM32 | 1字节 | 吸盘控制 (0/1) |
| 0x30 | STM32→上位机 | 68字节 | 关节反馈 |

### 0x12 机械臂控制帧格式

```
[0x55][0xAA][0x12][0x0C][j1(4B)][j2(4B)][j3(4B)][checksum]
```

- j1, j2, j3: float 类型，小端序，单位 rad
