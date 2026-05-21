#include "Servo.h"
// 初始化舵机PWM输出
void HuaGui_Servo_Init(void)
{
    // PWM通道
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2); // 滑轨朝向舵机
    // 初始化舵机角度
    Servo_SetAngle(SERVO_HuaGui, HuaGui_Angle_Init); // 滑轨舵机内测
}
void Other_Servo_Init(void)
{
    // 启动三个PWM通道
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1); // 摄像头位移舵机
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_3); // 夹爪舵机

    // 初始化舵机角度
    Servo_SetAngle(SERVO_Camera, Camera_Angle_Init);
    Servo_SetAngle(SERVO_JiaZhua, JiaZhua_Angle_Open); // 夹爪舵机打开
}
// 设置舵机角度
void Servo_SetAngle(uint8_t servo, float angle)
{
    uint16_t pulse = 0;
    switch (servo)
    {
    case SERVO_HuaGui: // 滑轨舵机（内外旋转）
        // 角度限幅（270度范围）
        if (angle >= HuaGui_Angle_3)
            angle = HuaGui_Angle_3;
        else if (angle <= HuaGui_Angle_4)
            angle = HuaGui_Angle_4;

        pulse = (SERVO_MIN_PULSE + (SERVO_MAX_PULSE - SERVO_MIN_PULSE) * angle / 270);
        __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, pulse);
        break;

    case SERVO_JiaZhua: // 夹爪舵机
        // 角度限幅
        if (angle <= JiaZhua_Angle_Close2)
            angle = JiaZhua_Angle_Close2;
        else if (angle >= JiaZhua_Angle_Open)
            angle = JiaZhua_Angle_Open;

        pulse = (SERVO_MIN_PULSE + (SERVO_MAX_PULSE - SERVO_MIN_PULSE) * angle / 180);
        __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_3, pulse);
        break;

    case SERVO_Camera:
        // 角度限幅
        if (angle <= Camera_Angle_Init)
            angle = Camera_Angle_Init;
        else if (angle >= Camera_Angle_Out)
            angle = Camera_Angle_Out;

        pulse = (SERVO_MIN_PULSE + (SERVO_MAX_PULSE - SERVO_MIN_PULSE) * angle / 270);
        __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, pulse);
        break;

    default:
        break;
    }
}

/************** 舵机控制全局变量 **************/
float JiaZhua_Angle = JiaZhua_Angle_Open; // 夹爪当前角度
int8_t JiaZhua_Servo_Flag = 0;            // 夹爪运动标志
#define JiaZhua_Servo_Speed 1.6f          // 夹爪运动速度(°/周期)
uint8_t JiaZhua_State = JiaZhua_Open;     // 夹爪状态
float target_Juazua_angle = JiaZhua_Angle_Open;

float HuaGui_Angle = HuaGui_Angle_Init;   // 滑轨当前角度
int8_t HuaGui_Servo_Flag = 0;          // 滑轨运动标志
#define HuaGui_Servo_Speed 1.6f        // 滑轨运动速度(°/周期)
uint8_t HuaGui_Servo_State = HuaGui_Init; // 滑轨状态
float target_Huagui_angle = HuaGui_Angle_Init;

float Camera_Angle = Camera_Angle_Init;   // 当前角度
int8_t Camera_Servo_Flag = 0;             // 运动标志
#define Camera_Servo_Speed 1.6f           // 运动速度(°/周期)
uint8_t Camera_Servo_State = Camera_Init; // 状态
float target_Camera_angle = Camera_Angle_Init;

// 舵机回调函数（周期性调用）
void Servo_CallBack(void)
{
    // 根据标志位更新角度
    if (JiaZhua_Angle < target_Juazua_angle - JiaZhua_Servo_Speed)
        JiaZhua_Angle += JiaZhua_Servo_Speed;
    else if (JiaZhua_Angle > target_Juazua_angle + JiaZhua_Servo_Speed)
        JiaZhua_Angle -= JiaZhua_Servo_Speed;
    else
    {
        JiaZhua_Angle = target_Juazua_angle;
    }

    if (HuaGui_Angle < target_Huagui_angle - HuaGui_Servo_Speed)
        HuaGui_Angle += HuaGui_Servo_Speed;
    else if (HuaGui_Angle > target_Huagui_angle + HuaGui_Servo_Speed)
        HuaGui_Angle -= HuaGui_Servo_Speed;
    else
    {
        HuaGui_Angle = target_Huagui_angle;
    }

    if (Camera_Angle < target_Camera_angle - Camera_Servo_Speed)
        Camera_Angle += Camera_Servo_Speed;
    else if (Camera_Angle > target_Camera_angle + Camera_Servo_Speed)
        Camera_Angle -= Camera_Servo_Speed;
    else
    {
        Camera_Angle = target_Camera_angle;
    }

    // 设置舵机新角度
    Servo_SetAngle(SERVO_HuaGui, HuaGui_Angle);
    Servo_SetAngle(SERVO_JiaZhua, JiaZhua_Angle);
    Servo_SetAngle(SERVO_Camera, Camera_Angle);
}

// 夹爪控制函数
uint8_t JiaZhua_Turn(JiaZhua_States state)
{
    uint8_t ret = 0;
    // 根据状态选择目标角度
    switch (state)
    {
    case JiaZhua_Open:
        target_Juazua_angle = JiaZhua_Angle_Open;
        break;
    case JiaZhua_Open_Temp:
        target_Juazua_angle = JiaZhua_Angle_Open_Temp;
        break;
    case JiaZhua_Close1:
        target_Juazua_angle = JiaZhua_Angle_Close1;
        break;
    case JiaZhua_Close2:
        target_Juazua_angle = JiaZhua_Angle_Close2;
        break;
    default:
        return 0; // 无效状态
    }
    if (JiaZhua_Angle == target_Juazua_angle)
    {
        ret = 1;               // 返回完成信号
        JiaZhua_State = state; // 状态改变为目标状态
    }

    return ret;
}
// 滑轨控制函数
uint8_t HuaGui_Turn(HuaGui_Servo_States state)
{
    uint8_t ret = 0;
    // 根据状态选择目标角度
    switch (state)
    {
    case HuaGui_OUT:
        target_Huagui_angle = HuaGui_Angle_OUT;
        break;
    case HuaGui_1:
        target_Huagui_angle = HuaGui_Angle_1;
        break;
    case HuaGui_2:
        target_Huagui_angle = HuaGui_Angle_2;
        break;
    case HuaGui_3:
        target_Huagui_angle = HuaGui_Angle_3;
        break;
    case HuaGui_4:
        target_Huagui_angle = HuaGui_Angle_4;
        break;
    case HuaGui_5:
        target_Huagui_angle = HuaGui_Angle_5;
        break;
    case HuaGui_Init:
        target_Huagui_angle = HuaGui_Angle_Init;
        break;
    default:
        return 0; // 无效状态
    }
    if (HuaGui_Angle == target_Huagui_angle)
    {
        ret = 1;                    // 返回完成信号
        HuaGui_Servo_State = state; // 状态改变为目标状态
    }
    return ret;
}
// 摄像头控制函数
uint8_t Camera_Turn(Camera_Servo_States state)
{
    uint8_t ret = 0;
    // 根据状态选择目标角度
    switch (state)
    {
    case Camera_Init:
        target_Camera_angle = Camera_Angle_Init;
        break;
    case Camera_Out:
        target_Camera_angle = Camera_Angle_Out;
        break;

    default:
        return 0; // 无效状态
    }
    if (Camera_Angle == target_Camera_angle)
    {
        ret = 1;                    // 返回完成信号
        Camera_Servo_State = state; // 状态改变为目标状态
    }

    return ret;
}
