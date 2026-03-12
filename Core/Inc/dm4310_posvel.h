#ifndef __DM4310_POSVEL_H
#define __DM4310_POSVEL_H

#include "stm32h7xx_hal.h"

// ==================== 核心配置宏 ====================
// 4个电机的反馈报文CAN ID
#define DM_MOTOR1_FEEDBACK_ID  0x01
#define DM_MOTOR2_FEEDBACK_ID  0x02
#define DM_MOTOR3_FEEDBACK_ID  0x03
#define DM_MOTOR4_FEEDBACK_ID  0x04

// 4个电机的发送基础ID
#define DM_MOTOR1_ID  0x01
#define DM_MOTOR2_ID  0x02
#define DM_MOTOR3_ID  0x03
#define DM_MOTOR4_ID  0x04

#define PV_mode 0x100 // 位置速度模式偏移量

// 故障码枚举
typedef enum {
    DM_ERR_NONE    = 0,
    DM_ERR_OVERVOLT = 8,
    DM_ERR_UNDERVOLT = 9,
    DM_ERR_OVERCURRENT = 0xA,
    DM_ERR_MOS_OVERTEMP = 0xB,
    DM_ERR_COIL_OVERTEMP = 0xC,
    DM_ERR_COMM_LOST = 0xD,
    DM_ERR_OVERLOAD = 0xE
} DM_Error_Code;

// 反馈数据结构体
typedef struct {
    uint8_t     motor_id;
    DM_Error_Code error;
    int16_t     position;
    int16_t     speed;
    int16_t     torque;
    uint8_t     temp_mos;
    uint8_t     temp_rotor;
    uint8_t     is_updated;
} DM_Feedback_Data;

// 全局变量声明
extern DM_Feedback_Data dm_feedback_motor1;
extern DM_Feedback_Data dm_feedback_motor2;
extern DM_Feedback_Data dm_feedback_motor3;
extern DM_Feedback_Data dm_feedback_motor4;

// ==================== 函数声明 ====================
void DM_PosVel_Init(FDCAN_HandleTypeDef *hfdcan);
void DM_Parse_Feedback(FDCAN_RxHeaderTypeDef *rx_header, uint8_t *rx_data);

// 统一的控制函数（适用于4310, 4340等所有同协议电机）
HAL_StatusTypeDef DM_Motor_Enable(FDCAN_HandleTypeDef *hfdcan, uint8_t motor_num);
HAL_StatusTypeDef DM_Save_Zero(FDCAN_HandleTypeDef *hfdcan, uint8_t motor_num);
HAL_StatusTypeDef DM_PosVel_Control(FDCAN_HandleTypeDef *hfdcan, uint8_t motor_num, float p_des_deg, float v_des);

// 输入角度单位配置：0=输入角度(自动转弧度发送)，1=输入弧度(直接发送)
#define DM_INPUT_IS_RADIAN      0

#endif
