/**
 * @file arm_controller.c
 * @brief 机械臂控制器实现
 */

#include "arm_controller.h"
#include "arm_kinematics.h"

// 前向声明
static void ArmController_SendMotorCommand(void);

// 机械臂参数
#define ARM_L2  350.0f  // 大臂长度 mm
#define ARM_L3  300.0f  // 小臂长度 mm
#define ARM_L4  0.0f    // 末端长度 mm

// 内部状态
static Arm_Params_t arm_params = {ARM_L2, ARM_L3, ARM_L4};
static bool suction_state = false;

// 当前关节角度 (弧度)
static float current_joint1 = 0.0f;
static float current_joint2 = 0.0f;
static float current_joint3 = 0.0f;
static float current_joint4 = 0.0f;

// 目标关节角度 (弧度)
static float target_joint1 = 0.0f;
static float target_joint2 = 0.0f;
static float target_joint3 = 0.0f;
static float target_joint4 = 0.0f;

// FDCAN 句柄 (外部声明)
extern FDCAN_HandleTypeDef hfdcan1;

void ArmController_Init(void)
{
    // 初始化关节角度
    current_joint1 = 0.0f;
    current_joint2 = 0.0f;
    current_joint3 = 0.0f;
    target_joint1 = 0.0f;
    target_joint2 = 0.0f;
    target_joint3 = 0.0f;
    suction_state = false;
    
    // 初始化吸盘引脚 (需要根据实际硬件配置)
    // HAL_GPIO_WritePin(SUCTION_PORT, SUCTION_PIN, GPIO_PIN_RESET);
}

void ArmController_Process(void)
{
    // 检查是否有新的机械臂指令
    if (Protocol_IsNewArmData()) {
        // 获取协议中的目标角度
        Arm_Target_t arm_target = Protocol_GetArmTarget();
        
        // 设置目标角度 (弧度)
        target_joint1 = arm_target.joint1;
        target_joint2 = arm_target.joint2;
        target_joint3 = arm_target.joint3;
        target_joint4 = arm_target.joint4;
        
        // 清除标志
        Protocol_ClearArmDataFlag();
        
        // 立即发送电机指令
        ArmController_SendMotorCommand();
    }
    
    // 检查是否有新的吸盘指令
    if (Protocol_IsNewSuctionData()) {
        uint8_t suction = Protocol_GetSuctionControl();
        ArmController_SetSuction(suction == 1);
        Protocol_ClearSuctionDataFlag();
    }
}

/**
 * @brief 发送电机指令
 */
void ArmController_SendMotorCommand(void)
{
    // 转换为角度并发送
    // 注意: 根据原来的代码，关节3和4需要取反
    
    // 发送电机指令 (弧度 -> 角度 的转换在 DM_PosVel_Control 中处理)
    DM_PosVel_Control(&hfdcan1, 3, target_joint3 * 180.0f / 3.1415926f, ARM_MOTOR_SPEED);
    HAL_Delay(10);
    
    DM_PosVel_Control(&hfdcan1, 1, target_joint1 * 180.0f / 3.1415926f, ARM_MOTOR_SPEED);
    HAL_Delay(10);
    
    DM_PosVel_Control(&hfdcan1, 2, target_joint2 * 180.0f / 3.1415926f, ARM_MOTOR_SPEED);
    HAL_Delay(10);
    
    // 4号电机 (腕关节) - 根据原来代码取反
    DM_PosVel_Control(&hfdcan1, 4, -target_joint4 * 180.0f / 3.1415926f, ARM_MOTOR_SPEED);
    HAL_Delay(10);
    
    // 更新当前角度
    current_joint1 = target_joint1;
    current_joint2 = target_joint2;
    current_joint3 = target_joint3;
    current_joint4 = target_joint4;
}

void ArmController_SetTargetAngles(Arm_Joint_Angles_t* angles)
{
    if (angles == NULL) return;
    
    target_joint1 = angles->theta1;
    target_joint2 = angles->theta2;
    target_joint3 = angles->theta3;
    // target_joint4 = angles->theta4;
    
    ArmController_SendMotorCommand();
}

void ArmController_GetStatus(float* j1, float* j2, float* j3, float* j4)
{
    if (j1) *j1 = current_joint1;
    if (j2) *j2 = current_joint2;
    if (j3) *j3 = current_joint3;
    if (j4) *j4 = current_joint4;
}

void ArmController_SetSuction(bool on)
{
    suction_state = on;
    
    // 根据硬件配置设置引脚
    // if (on) {
    //     HAL_GPIO_WritePin(SUCTION_PORT, SUCTION_PIN, GPIO_PIN_SET);
    // } else {
    //     HAL_GPIO_WritePin(SUCTION_PORT, SUCTION_PIN, GPIO_PIN_RESET);
    // }
}
