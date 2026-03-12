[0x12] 机械臂关节控制 (上位机 -> STM32)
用途： 下发机械臂 4 个关节的目标角度（逆运动学解算结果）。
数据长度： 16 字节
偏移

类型

名称

说明

0

float

joint1

基座旋转关节 (rad)

4

float

joint2

大臂俯仰关节 (rad)

8

float

joint3

小臂俯仰关节 (rad)

12

float

joint4

腕关节旋转 (rad)

---

[0x30] 关节与运动反馈 (STM32 -> 上位机)
数据长度： 80字节 (原来68字节 + 1个电机 = +12字节)
偏移

类型

名称

说明

0

float[12]

leg_joints

12个腿部电机角度 (rad)

48

float[3]

arm_joints

3个机械臂电机角度 (保留，暂未使用) (rad)

60

float

est_vx

STM32 维护的当前X速度

64

float

est_vy

STM32维护的当前Y速度

68

float

est_wz

STM32维护的当前角速度

72

float[2]

reserved

保留 (rad)

注意: 机械臂有4个电机，但反馈只返回3个臂部电机角度，第4个电机(腕关节)的角度暂未包含在反馈中。
