#ifndef __IMU_H__
#define __IMU_H__
#include "Move.h"
#include "main.h"
#include "usart.h"
void IMU_Init(void);
extern float Yaw;
void IMU_Proc(void);
void IMU_Receive_Data(uint8_t com_data);
	// 串口接收状态标识
#define WAIT_HEADER1 0
#define WAIT_HEADER2 1
#define RECEIVE_DATA 2
extern uint8_t RollL, RollH, PitchL, PitchH, YawL, YawH, VL, VH, SUM;
extern float Pitch, Roll, Yaw;
extern float Last_Yaw;
extern uint8_t RxState;
extern uint8_t receivedData[9];
extern uint8_t dmaBuffer[9];
extern uint8_t dataIndex;
extern char add[3];
extern uint8_t uartdata;

#endif
