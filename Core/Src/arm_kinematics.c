#include "arm_kinematics.h"
#include <math.h>

#ifndef PI
#define PI 3.1415926535f
#endif

// 零点偏移参数（角度值，直接用于减法）
#define M1_OFFSET_DEG (0.0f)    // 1号电机：无偏移
#define M2_OFFSET_DEG (8.2f)    // 2号电机：几何角度减8.2°
#define M3_OFFSET_DEG (8.2f)    // 3号电机：几何角度减8.2°
#define M4_OFFSET_DEG (90.0f)   // 4号电机：几何角度减90°

// 弧度转角度宏（简化计算）
#define RAD2DEG(rad) ((rad) * 180.0f / PI)
// 角度转弧度宏
#define DEG2RAD(deg) ((deg) * PI / 180.0f)

/**
 * @brief 正运动学 (FK) - 输出=三号电机（腕关节）坐标
 * 逻辑：按新公式计算腕关节位置，theta1/2/3为实际几何角度
 * 新公式：
 * x = cos(theta1) * [-L2*cos(theta2) + L3*cos(theta2-theta3)]
 * y = sin(theta1) * [-L2*cos(theta2) + L3*cos(theta2-theta3)]
 * z = L2*sin(theta2) - L3*sin(theta2-theta3)
 */
void Arm_Forward_Kinematics(const Arm_Params_t *params, const Arm_Joint_Angles_t *angles, Arm_Pose_t *pose)
{
    // 1. 提取几何角度（theta1/2/3为实际几何角度，无需补偿）
    float theta1 = angles->theta1;
    float theta2 = angles->theta2;
    float theta3 = angles->theta3;

    // 2. 计算底座旋转的三角函数
    float c1 = cosf(theta1);
    float s1 = sinf(theta1);

    // 3. 计算小臂的相对角度项（theta2-theta3）
    float theta2_theta3 = theta2 - theta3;
    float cos_theta2 = cosf(theta2);
    float sin_theta2 = sinf(theta2);
    float cos_2_3 = cosf(theta2_theta3);
    float sin_2_3 = sinf(theta2_theta3);

    // 4. 计算XY平面投影半径（核心修改点）
    float r = -1.0f * params->L2 * cos_theta2 + params->L3 * cos_2_3;

    // 5. 按新公式计算腕关节坐标（核心修改点）
    pose->x = r * c1;
    pose->y = r * s1;
    pose->z = params->L2 * sin_theta2 - params->L3 * sin_2_3;

    // 6. pitch仍固定为水平（无末端俯仰）
    pose->pitch = 0.0f;
}

/**
 * @brief 逆运动学 (IK) - 输入=目标坐标，输出=带零点偏移的电机指令角度（弧度）
 * 逻辑：先算纯几何角度，再叠加零点偏移（2号-8.2°、3号-8.2°、4号-90°）
 * 返回：0=成功，-1=目标不可达
 */
int Arm_Inverse_Kinematics(const Arm_Params_t *params, const Arm_Pose_t *target, Arm_Joint_Angles_t *angles)
{
    float x = target->x;
    float y = target->y;
    float z = target->z;

    float L2 = params->L2;
    float L3 = params->L3;

    // ======================
    // 第一步：计算纯几何角度（无偏移）
    // ======================
    // 1. theta1（几何角度，弧度）
    float theta1_geo_rad = atan2f(y, x);
    // 2. 计算 D（底座到腕关节直线距离）
    float r2 = x*x + y*y;
    float D2 = r2 + z*z;
    float D  = sqrtf(D2);

    // 工作空间判断：目标不可达直接返回
    if (D > L2 + L3 || D < fabsf(L2 - L3)) {
        return -1;
    }

    // 3. theta2（几何角度，弧度）
    float r = sqrtf(r2);
    float cos_theta2 = r / D;
    cos_theta2 = (cos_theta2 > 1.0f) ? 1.0f : (cos_theta2 < -1.0f ? -1.0f : cos_theta2);
    float theta2_geo_rad = acosf(cos_theta2);

    // 4. theta3（几何角度，弧度）
    float cos_theta3 = (L2*L2 + L3*L3 - D2) / (2.0f * L2 * L3);
    cos_theta3 = (cos_theta3 > 1.0f) ? 1.0f : (cos_theta3 < -1.0f ? -1.0f : cos_theta3);
    float theta3_geo_rad = acosf(cos_theta3);

    // 5. theta4（几何角度，弧度）
    float theta4_geo_rad = PI + theta3_geo_rad - theta2_geo_rad;

    // ======================
    // 第二步：叠加零点偏移（几何角度→电机指令角度）
    // 规则：几何角度（°） - 偏移（°） → 电机角度（°）→ 转弧度
    // ======================
    // 1号电机：无偏移
    float theta1_motor_deg = RAD2DEG(theta1_geo_rad) - M1_OFFSET_DEG;
    float theta1_motor_rad = DEG2RAD(theta1_motor_deg);

    // 2号电机：减8.2°
    float theta2_motor_deg = RAD2DEG(theta2_geo_rad) - M2_OFFSET_DEG;
    float theta2_motor_rad = DEG2RAD(theta2_motor_deg);

    // 3号电机：减8.2°
    float theta3_motor_deg = RAD2DEG(theta3_geo_rad) - M3_OFFSET_DEG;
    float theta3_motor_rad = DEG2RAD(theta3_motor_deg);

    // 4号电机：减90°
    float theta4_motor_deg = RAD2DEG(theta4_geo_rad) - M4_OFFSET_DEG;
    float theta4_motor_rad = DEG2RAD(theta4_motor_deg);

    // ======================
    // 第三步：输出带偏移的电机指令角度（最终供main.c调用）
    // ======================
    angles->theta1 = theta1_motor_rad;
    angles->theta2 = theta2_motor_rad;
    angles->theta3 = -theta3_motor_rad;
    angles->theta4 = -theta4_motor_rad;

    // （可选）打印调试信息：角度值+旋转方向
    // 旋转方向：正=逆时针，负=顺时针
    /*
    printf("1号电机：%.2f° → %s\n", theta1_motor_deg, theta1_motor_deg>0?"逆时针":"顺时针");
    printf("2号电机：%.2f° → %s\n", theta2_motor_deg, theta2_motor_deg>0?"逆时针":"顺时针");
    printf("3号电机：%.2f° → %s\n", theta3_motor_deg, theta3_motor_deg>0?"逆时针":"顺时针");
    printf("4号电机：%.2f° → %s\n", theta4_motor_deg, theta4_motor_deg>0?"逆时针":"顺时针");
    */

    return 0;
}

// ==================== 演示函数 ====================
// 这些函数用于自动演示模式

#ifndef PI
#define PI 3.1415926535f
#endif

// 外部声明 (需要在main.c中定义或修改)
extern Arm_Params_t arm_params;
extern Arm_Pose_t target_pose;
extern Arm_Joint_Angles_t joint_angles;

// 目标位置变量
static Arm_Pose_t demo_target = {0};
static Arm_Joint_Angles_t demo_joints = {0};

/**
 * @brief 更新目标位姿 (演示用)
 */
void Update_Target_Pose(float x, float y, float z)
{
    demo_target.x = x;
    demo_target.y = y;
    demo_target.z = z;
    demo_target.pitch = 0.0f;
}

/**
 * @brief 机械臂移动到目标位置 (演示用)
 * @note 这个函数需要在main.c中实现实际的电机控制
 */
int Arm_Move_To_Target(void)
{
    int ik_ret = Arm_Inverse_Kinematics(&arm_params, &demo_target, &demo_joints);
    if (ik_ret != 0) {
        return ik_ret;
    }
    
    // TODO: 在这里添加实际的电机控制代码
    // DM_PosVel_Control(&hfdcan1, 1, RAD2DEG(demo_joints.theta1), 3.0f);
    // DM_PosVel_Control(&hfdcan1, 2, RAD2DEG(demo_joints.theta2), 3.0f);
    // DM_PosVel_Control(&hfdcan1, 3, RAD2DEG(demo_joints.theta3), 3.0f);
    // DM_PosVel_Control(&hfdcan1, 4, RAD2DEG(demo_joints.theta4), 3.0f);
    
    return 0;
}
