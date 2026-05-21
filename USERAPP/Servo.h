#ifndef __SERVO_H__
#define __SERVO_H__

#include "main.h"
#include "tim.h"
// 定义舵机的最小脉冲宽度和最大脉冲宽度
#define SERVO_MIN_PULSE 500
#define SERVO_MAX_PULSE 2500 // 最小对应0°最大对应180°

// 定义夹爪的开合角度
#define JiaZhua_Angle_Open 120     // 120
#define JiaZhua_Angle_Open_Temp 94 // 64
#define JiaZhua_Angle_Close1 72  // close小角度51.5f  48
#define JiaZhua_Angle_Close2 67  //?

// 定义滑轨的内外角度
#define HuaGui_Angle_OUT 115.5f
#define HuaGui_Angle_1 190
#define HuaGui_Angle_2 225 //+225
#define HuaGui_Angle_3 258
#define HuaGui_Angle_4 9
#define HuaGui_Angle_5 41
#define HuaGui_Angle_Init 247

#define Camera_Angle_Init 0
#define Camera_Angle_Out 220

extern uint8_t HuaGui_Servo_State;
extern uint8_t JiaZhua_State;
extern uint8_t Camera_Servo_State;

typedef enum
{
      SERVO_HuaGui = 0,
      SERVO_JiaZhua,
      SERVO_Camera
} Servo_t;
typedef enum
{
      Camera_Init = 0,
      Camera_Out
} Camera_Servo_States;
typedef enum
{
      HuaGui_OUT = 0,
      HuaGui_1,
      HuaGui_2,
      HuaGui_3,
      HuaGui_4,
      HuaGui_5,
      HuaGui_Init
} HuaGui_Servo_States;
typedef enum
{
      JiaZhua_Close1 = 0,
      JiaZhua_Open,
      JiaZhua_Open_Temp,
      JiaZhua_Close2
} JiaZhua_States;
void HuaGui_Servo_Init(void);
void Other_Servo_Init(void);
void Servo_SetAngle(uint8_t servo, float angle);
uint8_t JiaZhua_Turn(JiaZhua_States state);
uint8_t HuaGui_Turn(HuaGui_Servo_States state);
void Servo_CallBack(void);
uint8_t Camera_Turn(Camera_Servo_States state);
#endif
