/**
 * @file arm_controller.h
 * @brief 机械臂控制器 - 将协议指令转换为电机控制
 */

#ifndef __ARM_CONTROLLER_H
#define __ARM_CONTROLLER_H

#include "main.h"
#include "protocol_handler.h"
#include "dm4310_posvel.h"
#include "arm_kinematics.h"
#include <stdbool.h>

// ==================== 配置 ====================

// 电机速度 (rad/s)
#define ARM_MOTOR_SPEED  3.0f

// 吸盘控制引脚 (根据实际硬件配置)
#define SUCTION_PIN GPIO_PIN_X  // TODO: 替换为实际引脚
#define SUCTION_PORT GPIOX       // TODO: 替换为实际端口

// ==================== 函数声明 ====================

/**
 * @brief 初始化机械臂控制器
 */
void ArmController_Init(void);

/**
 * @brief 处理机械臂指令 (在主循环中调用)
 */
void ArmController_Process(void);

/**
 * @brief 直接设置机械臂目标角度 (用于逆运动学)
 * @param angles 关节角度
 */
void ArmController_SetTargetAngles(Arm_Joint_Angles_t* angles);

/**
 * @brief 获取当前机械臂状态
 */
void ArmController_GetStatus(float* j1, float* j2, float* j3, float* j4);

/**
 * @brief 设置吸盘
 * @param on true:开启, false:关闭
 */
void ArmController_SetSuction(bool on);

#endif /* __ARM_CONTROLLER_H */
