#ifndef __ARM_KINEMATICS_H
#define __ARM_KINEMATICS_H

#include <math.h>
#include <stdint.h>

/* ==================== 机械臂参数结构体 ==================== */
typedef struct {
    float L2; // 大臂长度 (Shoulder to Elbow) [mm]
    float L3; // 小臂长度 (Elbow to Wrist) [mm]
    float L4; // 末端长度 (Wrist to Tool Tip) [mm]
} Arm_Params_t;

/* ==================== 坐标位姿结构体 ==================== */
typedef struct {
    float x;     // X轴坐标 [mm]
    float y;     // Y轴坐标 [mm]
    float z;     // Z轴坐标 [mm]
    float pitch; // 俯仰角 [rad]（当前约束为水平）
} Arm_Pose_t;

/* ==================== 关节角度结构体 ==================== */
typedef struct {
    float theta1; // 关节1 (Base Yaw) [rad]
    float theta2; // 关节2 (Shoulder Pitch) [rad]
    float theta3; // 关节3 (Elbow Pitch) [rad]
    float theta4; // 关节4 (Wrist Pitch) [rad]
} Arm_Joint_Angles_t;

/* ==================== 函数声明 ==================== */
void Arm_Forward_Kinematics(const Arm_Params_t *params, const Arm_Joint_Angles_t *angles, Arm_Pose_t *pose);
int Arm_Inverse_Kinematics(const Arm_Params_t *params, const Arm_Pose_t *target, Arm_Joint_Angles_t *angles);

/* 演示函数 */
void Update_Target_Pose(float x, float y, float z);
int Arm_Move_To_Target(void);

/* 工具宏：角度弧度转换 */
#ifndef DEG2RAD
#define DEG2RAD(x) ((x) * 3.1415926535f / 180.0f)
#endif
#ifndef RAD2DEG
#define RAD2DEG(x) ((x) * 180.0f / 3.1415926535f)
#endif

#endif // __ARM_KINEMATICS_H
