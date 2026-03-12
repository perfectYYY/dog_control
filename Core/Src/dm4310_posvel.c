#include "dm4310_posvel.h"
#include <string.h>

static FDCAN_HandleTypeDef *dm_can;
extern FDCAN_HandleTypeDef hfdcan1;

// 全局反馈变量
DM_Feedback_Data dm_feedback_motor1 = {0};
DM_Feedback_Data dm_feedback_motor2 = {0};
DM_Feedback_Data dm_feedback_motor3 = {0};
DM_Feedback_Data dm_feedback_motor4 = {0};

uint32_t debug_can_rx_count = 0;

// 内部函数声明
static void float_to_bytes_le(float v, uint8_t *buf);
void DM_CAN_Filter_Init(void);

/**
 * @brief 内部通用发送函数
 */
static HAL_StatusTypeDef DM_Send_Packet(FDCAN_HandleTypeDef *hfdcan, uint32_t can_id, uint8_t *tx_data)
{
    FDCAN_TxHeaderTypeDef tx_header = {0};
    tx_header.Identifier = can_id;
    tx_header.IdType = FDCAN_STANDARD_ID;
    tx_header.TxFrameType = FDCAN_DATA_FRAME;
    tx_header.DataLength = FDCAN_DLC_BYTES_8;
    tx_header.BitRateSwitch = FDCAN_BRS_OFF;
    tx_header.FDFormat = FDCAN_CLASSIC_CAN;

    return HAL_FDCAN_AddMessageToTxFifoQ(hfdcan, &tx_header, tx_data);
}

/**
 * @brief 电机使能
 */
HAL_StatusTypeDef DM_Motor_Enable(FDCAN_HandleTypeDef *hfdcan, uint8_t motor_num)
{
    uint32_t base_id = 0;
    uint8_t enable_data[8] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFC};

    switch(motor_num) {
        case 1: base_id = DM_MOTOR1_ID; break;
        case 2: base_id = DM_MOTOR2_ID; break;
        case 3: base_id = DM_MOTOR3_ID; break;
        case 4: base_id = DM_MOTOR4_ID; break;
        default: return HAL_ERROR;
    }
    // 使能ID通常和控制ID一致 (Base + Mode)
    // 也有部分固件版本仅需发给 BaseID，此处按位置速度模式规范发送
    return DM_Send_Packet(hfdcan, base_id , enable_data);
}

/**
 * @brief 保存当前位置为零点
 */
HAL_StatusTypeDef DM_Save_Zero(FDCAN_HandleTypeDef *hfdcan, uint8_t motor_num)
{
    uint32_t base_id = 0;
    uint8_t zero_data[8] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFE};

    switch(motor_num) {
        case 1: base_id = DM_MOTOR1_ID; break;
        case 2: base_id = DM_MOTOR2_ID; break;
        case 3: base_id = DM_MOTOR3_ID; break;
        case 4: base_id = DM_MOTOR4_ID; break;
        default: return HAL_ERROR;
    }
    // 设置零点通常发给 BaseID
    return DM_Send_Packet(hfdcan, base_id, zero_data);
}

/**
 * @brief 统一控制函数
 * @param p_des_deg 目标角度 (度，若宏定义为弧度则为弧度)
 * @param v_des     目标速度 (rad/s)
 */
HAL_StatusTypeDef DM_PosVel_Control(FDCAN_HandleTypeDef *hfdcan, uint8_t motor_num, float p_des_deg, float v_des)
{
    uint32_t base_id = 0;
    uint8_t tx_data[8] = {0};
    float final_rad = 0.0f;

    switch(motor_num) {
        case 1: base_id = DM_MOTOR1_ID; break;
        case 2: base_id = DM_MOTOR2_ID; break;
        case 3: base_id = DM_MOTOR3_ID; break;
        case 4: base_id = DM_MOTOR4_ID; break;
        default: return HAL_ERROR;
    }

    // 1. 单位转换 (角度 -> 弧度)
    if(DM_INPUT_IS_RADIAN == 0) {
        final_rad = p_des_deg * 3.1415926f / 180.0f;
    } else {
        final_rad = p_des_deg;
    }

    // 注意：此处不再乘减速比，直接发送输出轴弧度

    // 2. 填充数据
    float_to_bytes_le(final_rad, &tx_data[0]);
    float_to_bytes_le(v_des,     &tx_data[4]);

    // 3. 发送 (ID = Base + Mode)
    return DM_Send_Packet(hfdcan, base_id + PV_mode, tx_data);
}

/**
 * @brief 解析反馈
 */
void DM_Parse_Feedback(FDCAN_RxHeaderTypeDef *rx_header, uint8_t *rx_data)
{
    DM_Feedback_Data *ptr = NULL;

    switch(rx_header->Identifier) {
        case DM_MOTOR1_FEEDBACK_ID: ptr = &dm_feedback_motor1; break;
        case DM_MOTOR2_FEEDBACK_ID: ptr = &dm_feedback_motor2; break;
        case DM_MOTOR3_FEEDBACK_ID: ptr = &dm_feedback_motor3; break;
        case DM_MOTOR4_FEEDBACK_ID: ptr = &dm_feedback_motor4; break;
        default: return;
    }

    if(ptr) {
        ptr->motor_id   = (rx_data[0] >> 4) & 0x0F;
        ptr->error      = (DM_Error_Code)(rx_data[0] & 0x0F);
        ptr->position   = (int16_t)((rx_data[1] << 8) | rx_data[2]);
        ptr->speed      = (int16_t)((rx_data[3] << 4) | (rx_data[4] >> 4));
        ptr->torque     = (int16_t)(((rx_data[4] & 0x0F) << 8) | rx_data[5]);
        ptr->temp_mos   = rx_data[6];
        ptr->temp_rotor = rx_data[7];
        ptr->is_updated = 1;
    }
}

// 初始化相关
void DM_PosVel_Init(FDCAN_HandleTypeDef *hfdcan)
{
    dm_can = hfdcan;
    DM_CAN_Filter_Init();
    HAL_FDCAN_Start(dm_can);
    HAL_Delay(100);
}

void DM_CAN_Filter_Init(void)
{
    FDCAN_FilterTypeDef sFilterConfig;
    sFilterConfig.IdType = FDCAN_STANDARD_ID;
    sFilterConfig.FilterIndex = 0;
    sFilterConfig.FilterType = FDCAN_FILTER_MASK;
    sFilterConfig.FilterConfig = FDCAN_FILTER_TO_RXFIFO0;
    sFilterConfig.FilterID1 = 0x0000;
    sFilterConfig.FilterID2 = 0x0000;
    HAL_FDCAN_ConfigFilter(dm_can, &sFilterConfig);
    HAL_FDCAN_ConfigGlobalFilter(dm_can, FDCAN_REJECT, FDCAN_REJECT, FDCAN_FILTER_REMOTE, FDCAN_FILTER_REMOTE);
    HAL_FDCAN_ActivateNotification(dm_can, FDCAN_IT_RX_FIFO0_NEW_MESSAGE, 0);
}

void HAL_FDCAN_RxFifo0Callback(FDCAN_HandleTypeDef *hfdcan, uint32_t RxFifo0ITs)
{
    if((RxFifo0ITs & FDCAN_IT_RX_FIFO0_NEW_MESSAGE) != RESET) {
        debug_can_rx_count++;
        FDCAN_RxHeaderTypeDef rx_header;
        uint8_t rx_data[8];
        if(HAL_FDCAN_GetRxMessage(hfdcan, FDCAN_RX_FIFO0, &rx_header, rx_data) == HAL_OK) {
            DM_Parse_Feedback(&rx_header, rx_data);
        }
    }
}

static void float_to_bytes_le(float v, uint8_t *buf)
{
    union { float f; uint8_t b[4]; } u;
    u.f = v;
    memcpy(buf, u.b, 4);
}
