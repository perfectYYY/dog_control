#!/usr/bin/env python3
"""
@brief 机械臂通信协议测试工具
@usage python3 arm_protocol_test.py

依赖: pip install pyserial
"""

import serial
import struct
import time
import sys

# ==================== 配置 ====================
SERIAL_PORT = '/dev/ttyUSB0'  # Windows: 'COM3', Linux/Mac: '/dev/ttyUSB0' 或 '/dev/cu.usbserial-*'
BAUD_RATE = 115200

# 协议定义
HEAD1 = 0x55
HEAD2 = 0xAA
FUNC_ARM_CONTROL = 0x12
FUNC_SUCTION = 0x13
FUNC_CHASSIS = 0x10
FUNC_GAIT = 0x11

# ==================== 协议函数 ====================

def build_frame(func_id, payload):
    """构建协议帧"""
    frame = bytes([HEAD1, HEAD2, func_id, len(payload)])
    frame += payload
    checksum = sum(frame) & 0xFF
    frame += bytes([checksum])
    return frame

def float_to_le(value):
    """float 转小端字节"""
    return struct.pack('<f', value)

def uint8_to_bytes(value):
    """uint8 转字节"""
    return bytes([value])

# ==================== 命令函数 ====================

def cmd_arm_control(joint1_rad, joint2_rad, joint3_rad, joint4_rad):
    """机械臂关节控制 (0x12) - 4个关节"""
    payload = float_to_le(joint1_rad)
    payload += float_to_le(joint2_rad)
    payload += float_to_le(joint3_rad)
    payload += float_to_le(joint4_rad)
    return build_frame(FUNC_ARM_CONTROL, payload)

def cmd_suction(on):
    """吸盘控制 (0x13)"""
    payload = uint8_to_bytes(1 if on else 0)
    return build_frame(FUNC_SUCTION, payload)

def cmd_chassis(vx, vy, wz):
    """底盘运动 (0x10)"""
    payload = float_to_le(vx)
    payload += float_to_le(vy)
    payload += float_to_le(wz)
    return build_frame(FUNC_CHASSIS, payload)

def cmd_gait(gait_id):
    """步态切换 (0x11)"""
    payload = uint8_to_bytes(gait_id)
    return build_frame(FUNC_GAIT, payload)

# ==================== 主程序 ====================

def main():
    print("=" * 50)
    print("机械臂通信协议测试工具")
    print("=" * 50)
    
    # 尝试打开串口
    try:
        ser = serial.Serial(SERIAL_PORT, BAUD_RATE, timeout=1)
        print(f"✓ 已连接串口: {SERIAL_PORT}")
    except serial.SerialException as e:
        print(f"✗ 串口打开失败: {e}")
        print("\n可用串口列表:")
        import serial.tools.list_ports
        for port in serial.tools.list_ports.comports():
            print(f"  - {port.device}: {port.description}")
        return
    
    # 等待设备就绪
    time.sleep(0.5)
    ser.reset_input_buffer()
    
    # 显示菜单
    print("\n" + "=" * 50)
    print("测试命令菜单:")
    print("=" * 50)
    print("1. 机械臂复位 (归零)")
    print("2. 机械臂移动到位置A (抬起)")
    print("3. 机械臂移动到位置B (下降)")
    print("4. 吸盘开启")
    print("5. 吸盘关闭")
    print("6. 自定义角度")
    print("7. 连续循环测试")
    print("q. 退出")
    print("=" * 50)
    
    while True:
        try:
            choice = input("\n请选择命令 (1-7, q): ").strip()
            
            if choice == 'q':
                break
            elif choice == '1':
                # 复位: 所有关节归零
                print("→ 发送: 机械臂复位 (4关节)")
                frame = cmd_arm_control(0, 0, 0, 0)
                ser.write(frame)
                print(f"  发送字节: {frame.hex()}")
                
            elif choice == '2':
                # 位置A: 抬起状态
                print("→ 发送: 移动到位置A (抬起)")
                # joint1=0°, joint2=30°, joint3=30°, joint4=0°
                j1 = 0.0
                j2 = 30.0 * 3.14159 / 180.0
                j3 = 30.0 * 3.14159 / 180.0
                j4 = 0.0
                frame = cmd_arm_control(j1, j2, j3, j4)
                ser.write(frame)
                print(f"  角度: J1={0:.1f}°, J2={30:.1f}°, J3={30:.1f}°, J4={0:.1f}°")
                print(f"  发送字节: {frame.hex()}")
                
            elif choice == '3':
                # 位置B: 下降状态
                print("→ 发送: 移动到位置B (下降)")
                # joint1=0°, joint2=60°, joint3=60°, joint4=0°
                j1 = 0.0
                j2 = 60.0 * 3.14159 / 180.0
                j3 = 60.0 * 3.14159 / 180.0
                j4 = 0.0
                frame = cmd_arm_control(j1, j2, j3, j4)
                ser.write(frame)
                print(f"  角度: J1={0:.1f}°, J2={60:.1f}°, J3={60:.1f}°, J4={0:.1f}°")
                print(f"  发送字节: {frame.hex()}")
                
            elif choice == '4':
                # 吸盘开启
                print("→ 发送: 吸盘开启")
                frame = cmd_suction(True)
                ser.write(frame)
                print(f"  发送字节: {frame.hex()}")
                
            elif choice == '5':
                # 吸盘关闭
                print("→ 发送: 吸盘关闭")
                frame = cmd_suction(False)
                ser.write(frame)
                print(f"  发送字节: {frame.hex()}")
                
            elif choice == '6':
                # 自定义角度
                try:
                    j1 = float(input("  J1 角度 (度): "))
                    j2 = float(input("  J2 角度 (度): "))
                    j3 = float(input("  J3 角度 (度): "))
                    j4 = float(input("  J4 角度 (度): "))
                    
                    j1_rad = j1 * 3.14159 / 180.0
                    j2_rad = j2 * 3.14159 / 180.0
                    j3_rad = j3 * 3.14159 / 180.0
                    j4_rad = j4 * 3.14159 / 180.0
                    
                    print(f"→ 发送: 自定义角度 J1={j1}°, J2={j2}°, J3={j3}°, J4={j4}°")
                    frame = cmd_arm_control(j1_rad, j2_rad, j3_rad, j4_rad)
                    ser.write(frame)
                    print(f"  发送字节: {frame.hex()}")
                except ValueError:
                    print("  ✗ 输入无效")
                    
            elif choice == '7':
                # 连续循环测试
                print("→ 开始连续循环测试 (Ctrl+C 停止)")
                print("  循环: 位置A → 位置B → 位置A ...")
                try:
                    while True:
                        # 位置A
                        frame = cmd_arm_control(0, 0.52, 0.52, 0)  # 30°
                        ser.write(frame)
                        time.sleep(1)
                        
                        # 位置B
                        frame = cmd_arm_control(0, 1.05, 1.05, 0)  # 60°
                        ser.write(frame)
                        time.sleep(1)
                        
                except KeyboardInterrupt:
                    print("\n  测试停止")
                    
            else:
                print("  无效选择")
                
        except KeyboardInterrupt:
            print("\n\n退出")
            break
        except serial.SerialException as e:
            print(f"  ✗ 通信错误: {e}")
            break
    
    ser.close()
    print("\n✓ 程序结束")

if __name__ == '__main__':
    main()
