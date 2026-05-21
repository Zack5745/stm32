#include "LCD.h"
#include "stdlib.h"
#include "Motor.h"
USART_TypeDef *g_printf_usart = UART5; // 默认使用 USART5
uint8_t uart5_rxbuff;
uint8_t flag1 = 0;
FILE __stdout;
int fputc(int ch, FILE *f)
{
	while ((g_printf_usart->SR & USART_SR_TXE) == 0)
		;
	g_printf_usart->DR = (uint8_t)ch;
	return ch;
}
void LCD_Init(void)
{
	__HAL_UART_ENABLE_IT(&huart5, UART_IT_RXNE);	// 使能UART4接收中断
	HAL_UART_Receive_IT(&huart5, &uart5_rxbuff, 1); // 启动UART4接收中断
}
typedef enum
{
	WAIT_FOR_FIRST,
	WAIT_FOR_SECOND
} ReceiveState;

static ReceiveState rx_state = WAIT_FOR_FIRST;
static uint8_t first_byte = 0;

void LCD_Receive_Data(uint8_t data)
{
	switch (rx_state)
	{
	case WAIT_FOR_FIRST:
		if (data == 0x01 || data == 0x02)
		{
			first_byte = data;
			rx_state = WAIT_FOR_SECOND;
		}
		break;

	case WAIT_FOR_SECOND:
		if (data == 0x6B)
		{
			if (first_byte == 0x01)
			{
				flag1 = 1;
			}
			else if (first_byte == 0x02)
			{

				flag1 = 2;
			}
		}
		// 无论是否匹配，都重置状态
		rx_state = WAIT_FOR_FIRST;
		break;
	}
}
void LCD_SendData(void)
{
	g_printf_usart = UART5;
	static uint8_t temp1 = 0;
	switch (temp1)
	{
	case 0:
		printf("n0.val=%d\xff\xff\xff", Stop_Flag_Car);
		break;
	case 1:
		printf("n1.val=%d\xff\xff\xff", Stop_Flag_HuaGui);
		break;
	case 2:
		printf("n2.val=%d\xff\xff\xff", Task_Num0);
		break;
	case 3:
		printf("n3.val=%d\xff\xff\xff", Task_Num2);
		break;
	case 4:
		printf("n4.val=%d\xff\xff\xff", Task_Num1);
		break;
	case 5:
		printf("x0.val=%d\xff\xff\xff", (int)(Yaw * 1000));
		break;
	default:
		temp1 = 0;
		break;
	}
	temp1 = (temp1 + 1) % 6;
	HAL_Delay(2);
}
void fun_start(void)
{
	if (flag1 == 1)
	{
		flag1 = 0;
		HAL_UART_Transmit(&huart4, (uint8_t *)"99", 2, 0xffff);
		Task_Num0 = 100;
		HAL_Delay(2);
		HuaGui_Turn(HuaGui_OUT);
		HuaGui_Servo_State = HuaGui_OUT;
		HuaGui_LookJi(200, 200);
	}
	else if(flag1==2)
	{
		flag1 = 0;
		Motor_Stop();
		while(1){
		};
	}
}
