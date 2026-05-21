#ifndef __MEC_H
#define __MEC_H

#include "main.h"

#define PI 3.1415926f
#define ENCODER_RESOLUTION 65536
#define WHEEL_RADIUS 3.9f // cm
#define GEAR_RATIO 1.0f
#define WHEEL_CIRCUMFERENCE (2 * PI * WHEEL_RADIUS)
#define PULSE_TO_CM (WHEEL_CIRCUMFERENCE / (ENCODER_RESOLUTION * GEAR_RATIO))
#define RPM_TO_CMS WHEEL_CIRCUMFERENCE / 60.0f

#define POSITION_TOLERANCE 0.2f // cm
#define ANGLE_TOLERANCE 0.5f    // degree
#define KP_LINEAR 8000          // 线速度比例增益
#define KP_ANGULAR 200          // 角速度比例增益
extern uint8_t MEC_FLAG;
extern USART_TypeDef *g_printf_usart;
extern uint8_t rx_date[8];
extern int32_t Motor_pos[4];
extern float acceleration_factor;
typedef enum
{
    PRIORITY_NONE = 0,
    PRIORITY_X = 1,
    PRIORITY_Y = 2,
    PRIORITY_ANGLE = 3
} axis_priority_t;
// 二维浮点坐标结构体
typedef struct _point_F_
{
    float x; // x坐标
    float y; // y坐标
} point_F;

/* 导航位置参数结构体：
   - 位置(x,y坐标)
   - 角度(朝向) */
typedef struct _nav_loc_param_
{
    point_F loc; // 位置坐标
    float angle; // 朝向角度
} nav_loc_param;
void move_to_target(float x_target, float y_target, float angle_target_deg, axis_priority_t axis_priority);
#endif
