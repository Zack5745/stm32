#ifndef __LCD_H__
#define __LCD_H__
#include "main.h"
#include "usart.h"
#include "control.h"
#include "Motor.h"
extern uint8_t uart5_rxbuff;
extern uint8_t flag1;
void LCD_Receive_Data(uint8_t data);
void LCD_SendData(void);
void fun_stop(void);
void fun_start(void);
void LCD_Init(void);
#endif
