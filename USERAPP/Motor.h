#ifndef __MOTOR_H__
#define __MOTOR_H__
#include "Control.h"
#include "PI.h"
#include "main.h"
#include "usart.h"
#include <math.h>

extern uint8_t uart1_rxbuff;
extern uint8_t Stop_Flag_Car;
extern uint16_t RxBuffer1[10];
extern uint8_t Stop_Flag_HuaGui;
extern uint8_t motortest;
extern uint8_t motorflag;
extern uint8_t Lcd_Flag;

void Motor_Read_Call(uint8_t data);
void Motor_Read_Pos(void);
void Motor_Init(void);
void Motor_Reset(uint8_t Motor_Num);
void Motor_Enable(uint8_t Motor_Num);
void Motor_Disable(uint8_t Motor_Num);
void Motor_Enable_All(void);
void Motor_Disable_All(void);
void Motor_Set_PID(uint8_t Motor_Num, uint32_t KP, uint32_t KI, uint32_t KD);
void Motor_Read_Current(uint8_t Motor_Num);
void Motor_Stop(void);
void Motor_SetSpeed(uint8_t Motor_Num, int16_t Speed, uint8_t Acc);
void Motor_SetPosition(uint8_t Motor_Num, uint32_t Pulse, int16_t Speed, uint8_t Acc);
void Motor_SetPosition_A(uint8_t Motor_Num, uint32_t Pulse, int16_t Speed, uint8_t Acc);


void Motor_Receive_Data(uint8_t com_data);
void Motor_Run(void);
void Car_Go(int16_t Angle, int16_t Speed, int32_t Distance, uint16_t Car_ACC);
void Car_Go_Target(int32_t Tar_X, int32_t Tar_Y, int16_t Speed, uint16_t Car_ACC);

void Car_Clear(void);
uint8_t Car_Turn(float Tar_Yaw, uint16_t Speed_Limit, uint16_t Car_ACC);
uint8_t Car_Calibration(uint16_t Speed_Limit, uint16_t Car_ACC);
void Circular_motion(int16_t angle,uint16_t R,uint16_t Speed, uint8_t Car_ACC);
uint8_t Car_Turn1(float Tar_Yaw, uint16_t Speed_Limit, uint16_t Car_ACC);
void HuaGui_UP(uint16_t Motor_HuaGui_Speed, uint16_t Motor_HuaGui_Acc);
void HuaGui_Fang(uint16_t Motor_HuaGui_Speed, uint16_t Motor_HuaGui_Acc);
void HuaGui_Qu(uint16_t Motor_HuaGui_Speed, uint16_t Motor_HuaGui_Acc);
void HuaGui_Qu2(uint16_t Motor_HuaGui_Speed, uint16_t Motor_HuaGui_Acc);
void HuaGui_Qu3(uint16_t Motor_HuaGui_Speed, uint16_t Motor_HuaGui_Acc);
void HuaGui_SheXiang(uint16_t Motor_HuaGui_Speed, uint16_t Motor_HuaGui_Acc);
void HuaGui_LookJi(uint16_t Motor_HuaGui_Speed, uint16_t Motor_HuaGui_Acc);
void HuaGui_LookYa(uint16_t Motor_HuaGui_Speed, uint16_t Motor_HuaGui_Acc);

extern uint16_t u10ms;                 // 10毫秒计时器
extern double Yaw_Compensate ;       // 偏航补偿量，用于控制偏航的微调

extern uint8_t startcompensate;

extern uint8_t Counter_Enable;      // 通用计时器的使能标志，1表示启用计数
extern uint16_t Counter ;            // 通用计时器计数值，记录当前计数
extern uint16_t Counter_Times ;      // 通用计时器目标计数值，计数达到该值时停止

extern volatile uint8_t Car_Counter_Enable ;  // 小车计时器的使能标志，1表示启用计数
extern volatile uint16_t Car_Counter_Times;  // 小车计时器目标计数值，计数达到该值时停止
extern volatile uint16_t Car_Counter;   

extern volatile uint8_t start_uart;          //是否开始



extern uint8_t jy61open;

extern uint8_t HuaGui_Motor_State;

typedef enum
{
      HuaGui_Motor_State_UP = 0, // 最高零点位置
      HuaGui_Motor_State_Fang,   // 向载物台物块位置
      HuaGui_Motor_State_Qu,     // 从地面取物块位置
      HuaGui_Motor_State_Qu2,    //亚军
      HuaGui_Motor_State_Qu3,    //冠军
      HuaGui_Motor_State_TEMP,
      HuaGui_Motor_State_LookYa,
      HuaGui_Motor_State_LookJi
} Motor_HuaGui_States;

#endif
