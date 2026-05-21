#include "mec.h"
#include <math.h>
#include <stdint.h>
#include "usart.h"
int32_t Motor_pos[4] = {0};    // 当前编码器位置
int32_t last_encoder[4] = {0}; // 上一次编码器位置
int32_t delta_enc[4] = {0};
uint8_t rx_date[8] = {0};
uint8_t MEC_FLAG = 0;
float init_yaw;
float acceleration_factor;
// 位置结构体
nav_loc_param current_loc = {0}; // 存储当前、上一帧、上上帧的位置
nav_loc_param target_loc = {0};  // 目标位置
#define RL 0                     // 左后轮
#define RR 1                     // 右后轮
#define FL 2                     // 左前轮
#define FR 3                     // 右前轮
#define RPM_MAX 250.0f           // 最大轮速
#define RPM_MIN 8.0f             // 最小有效轮速
#define CarWeight 15.5f
// 正运动学解算：通过编码器计算全局位置
void MEC_LOC_CACULATE(void)
{
    float d1, d2, d3, d4;

    // 读取当前编码器位置并计算差值
    Motor_Read_Pos(); // 更新 Motor_pos[]
    for (int i = 0; i < 4; i++)
    {
        delta_enc[i] = Motor_pos[i] - last_encoder[i];
        last_encoder[i] = Motor_pos[i];
    }
    // 将脉冲差值转换为单位长度（单位 cm）
    d1 = delta_enc[0] * PULSE_TO_CM;
    d2 = delta_enc[1] * PULSE_TO_CM;
    d3 = delta_enc[2] * PULSE_TO_CM;
    d4 = delta_enc[3] * PULSE_TO_CM;
    // 局部坐标系下的运动增量（本体坐标系）
    float dx_local = (d1 + d2 + d3 + d4) / 4.0f;
    float dy_local = (d1 - d2 - d3 + d4) / 4.0f;

    // 转换到全局坐标系（使用当前 yaw_angle）
    float yaw_rad = (Yaw - init_yaw) * PI / 180.0f;
    float dx_global = dx_local * cosf(yaw_rad) - dy_local * sinf(yaw_rad);//现在
    float dy_global = dx_local * sinf(yaw_rad) + dy_local * cosf(yaw_rad);
    //累加位置
    current_loc.loc.x += dx_global;
    current_loc.loc.y += dy_global;
    current_loc.angle = Yaw; // 始终更新角度
}

// 重置位置与编码器基准
void MEC_RESET_LOC(void)
{
    Motor_Read_Pos();
    for (int i = 0; i < 4; i++)
    {
        last_encoder[i] = Motor_pos[i];
        HAL_Delay(0);
    }

    current_loc.loc.x = 0;
    current_loc.loc.y = 0;
    current_loc.angle = Yaw;
}

// 麦克纳姆逆解：根据线速度和角速度计算轮速（RPM）
void mecanum_inverse_kinematics(float vx, float vy, float omega_deg_s, int *wheel_rpm)
{

    float omega_rpm = omega_deg_s * 10 / RPM_TO_CMS;
    float vx_rpm = vx / RPM_TO_CMS;
    float vy_rpm = vy / RPM_TO_CMS;
    float w[4];
    w[0] = vx_rpm + vy_rpm + omega_rpm; //
    w[1] = vx_rpm - vy_rpm - omega_rpm; //
    w[2] = vx_rpm - vy_rpm + omega_rpm; //
    w[3] = vx_rpm + vy_rpm - omega_rpm; //
    // 找出非零最小绝对速度（小于RPM_MIN的）
    // === 找出最大轮速 ===
    float max_rpm = fabsf(w[0]);
    for (int i = 1; i < 4; i++)
    {
        float abs_rpm = fabsf(w[i]);
        if (abs_rpm > max_rpm)
        {
            max_rpm = abs_rpm;
        }
    }

    // === 比例缩放限制最大轮速 ===
    if (max_rpm > RPM_MAX)
    {
        float scale = RPM_MAX / max_rpm;
        for (int i = 0; i < 4; i++)
        {
            w[i] *= scale;
        }
    }

    // === 死区补偿建议 ===
    // 如果某个轮子速度落在 [0, RPM_MIN]，手动设置为 RPM_MIN 同方向，避免失去驱动力
    for (int i = 0; i < 4; i++)
    {
        float abs_rpm = fabsf(w[i]);
        if (abs_rpm > 0 && abs_rpm < RPM_MIN)
        {
            w[i] = (w[i] > 0) ? RPM_MIN : -RPM_MIN;
        }
    }

    // printf("W1:%.2f,W2:%.2f,W3:%.2f,W4:%.2f\n",w[0],w[1],w[2],w[3]);
    wheel_rpm[0] = (int)(w[0] * acceleration_factor);
    wheel_rpm[1] = (int)(w[1] * acceleration_factor);
    wheel_rpm[2] = (int)(w[2] * acceleration_factor);
    wheel_rpm[3] = (int)(w[3] * acceleration_factor);
    // printf("%.d,%.d,%.d,%.d\n", wheel_rpm[0], wheel_rpm[1], wheel_rpm[2],wheel_rpm[3]);
}

// 电机速度输出
void SET_SPEED(int V1, int V2, int V3, int V4)
{
    Motor_SetSpeed(1, V1, 0);
    Motor_SetSpeed(2, V2, 0);
    Motor_SetSpeed(3, V3, 0);
    Motor_SetSpeed(4, V4, 0);
}
void set_motor_speeds(int *wheel_rpm)
{
    SET_SPEED(wheel_rpm[0], wheel_rpm[1], wheel_rpm[2], wheel_rpm[3]);
}

// 控制移动到目标位置和角度
void move_to_target(float x_target, float y_target, float angle_target_deg, axis_priority_t axis_priority)
{
    const uint16_t TIMEOUT_MS = 20000;            // 超时时间（毫秒）
    const float ANGLE_WRAP_THRESHOLD = 180.0f;    // 角度归一化阈值
    const float PRIORITY_REDUCTION_FACTOR = 0.4f; // 优先级降低系数
    const float ANGLE_PRIORITY_BOOST = 5.0f;      // 角度优先级增益
    Stop_Flag_Car = 0;                            // 清除停止标志
    MEC_FLAG = 1;                                 // 启用控制模式
    // 初始化目标位置和角度
    // target_loc.loc.x = x_target;
    // target_loc.loc.y = y_target;
    target_loc.angle = angle_target_deg + roundf(Yaw / 10.0f) * 10.0f; // 角度四舍五入弥补运动误差
    target_loc.loc.x = -y_target-CarWeight*sinf(target_loc.angle* PI / 180.0f);  // X = -Y原
    target_loc.loc.y = -x_target-CarWeight+CarWeight*cosf(target_loc.angle* PI / 180.0f);  // Y = -X原
    init_yaw = Yaw;                                                    // 保存当前偏航角
    int wheel_rpm[4] = {0};                                            // 初始化电机转速数组
    acceleration_factor = 0;
    MEC_RESET_LOC();                     // 重置里程计
    uint32_t start_time = HAL_GetTick(); // 记录开始时间
    // g_printf_usart = UART4;
    //  主控制循环
    while (HAL_GetTick() - start_time <= TIMEOUT_MS)
    {
        uint32_t n1_time = HAL_GetTick(); // 记录循环开始时间

        MEC_LOC_CACULATE(); // 更新当前位置

        // 计算位置和角度误差
        float dx = target_loc.loc.x - current_loc.loc.x;
        float dy = target_loc.loc.y - current_loc.loc.y;
        float dtheta = target_loc.angle - current_loc.angle;
        // printf("dx:%.2f,dy:%.2f,dw:%.2f\n", dx, dy, dtheta);
        HAL_Delay(0);
        // 角度归一化到 [-180°, 180°]
        while (dtheta > ANGLE_WRAP_THRESHOLD)
            dtheta -= 360.0f;
        while (dtheta < -ANGLE_WRAP_THRESHOLD)
            dtheta += 360.0f;

        // 检查是否到达目标（位置和角度容差）
        if (sqrtf(dx * dx + dy * dy) < POSITION_TOLERANCE &&
            fabsf(dtheta) < ANGLE_TOLERANCE)
        {
            break; // 到达目标，退出循环
        }

        // 计算距离和目标方向（全局坐标系）
        float distance = sqrtf(dx * dx + dy * dy);
        float target_dir = atan2f(dy, dx) * 180.0f / PI;
        float rel_dir = target_dir - Yaw; // 车体坐标系下的方向

        // 转换误差到车体坐标系
        float rel_dir_rad = rel_dir * PI / 180.0f;
        float ex = distance * cosf(rel_dir_rad); // 前向误差
        float ey = distance * sinf(rel_dir_rad); // 横向误差
        float etheta = dtheta;                   // 角度误差
        // PD控制计算原始速度
        float vx_pd = -KP_LINEAR * ex;
        float vy_pd = -KP_LINEAR * ey;
        float omega_pd = -KP_ANGULAR * etheta;
        // 根据优先级调整速度
        switch (axis_priority)
        {
        case PRIORITY_X: // X轴优先
            if (fabsf(dx) > 3.0f)
            {
                vy_pd *= PRIORITY_REDUCTION_FACTOR; // 降低Y轴影响
            }
            break;

        case PRIORITY_Y: // Y轴优先
            if (fabsf(dy) > 3.0f)
            {
                vx_pd *= PRIORITY_REDUCTION_FACTOR; // 降低X轴影响
            }
            break;

        case PRIORITY_ANGLE: // 角度优先
            if (fabsf(dtheta) > 20.0f)
            {
                omega_pd *= ANGLE_PRIORITY_BOOST; // 提高角速度
            }
            break;

        case PRIORITY_NONE: // 无优先级
        default:
            break; // 保持原速
        }
        // 逆向运动学 → 电机转速
        mecanum_inverse_kinematics(vx_pd, vy_pd, omega_pd, wheel_rpm);
        set_motor_speeds(wheel_rpm); // 设置电机转速
        while (HAL_GetTick() - n1_time < 20)
        {
            __NOP();
        }
    }
    // 退出清理
    Motor_Stop();      // 停止所有电机
    MEC_FLAG = 0;      // 关闭麦轮模式
    Stop_Flag_Car = 1; // 设置停止标志
}
