#include "Motor.h"
#include "stdio.h"
#include "mec.h"
uint8_t uart1_rxbuff;
uint8_t Send_Data[20];
uint8_t Rx_Data[20];
uint8_t Stop_Flag_Car = 1; // 小车停止标志位
uint16_t RxBuffer1[10] = {0};
uint8_t Lcd_Flag = 0;
// 定义全局变量
uint16_t u10ms;             // 10毫秒计时器
double Yaw_Compensate = 0;  // 偏航补偿量，用于控制偏航的微调
uint16_t wend = 0;          // 确认步进电机稳定
uint8_t Counter_Enable = 0; // 通用计时器的使能标志，1表示启用计数
uint16_t Counter = 0;       // 通用计时器计数值，记录当前计数
uint16_t Counter_Times = 0; // 通用计时器目标计数值，计数达到该值时停止

volatile uint8_t Car_Counter_Enable = 0; // 小车计时器的使能标志，1表示启用计数
volatile uint16_t Car_Counter_Times = 0; // 小车计时器目标计数值，计数达到该值时停止
volatile uint16_t Car_Counter = 0;       // 小车计时器计数值，记录当前计数
uint8_t motortest = 0;
uint8_t motorflag = 0;
uint8_t startcompensate = 0;

int32_t Motor_Position[4] = {0};
int16_t Motor_Speed[4] = {0};

volatile uint8_t start_uart = 0;

/*
---------------------------------电机发送指令函数---------------------------------
*/
// 绝对值函数
uint32_t My_ABS(int32_t temp)
{
      if (temp >= 0)
            return temp;
      else
            return -temp;
}
void Motor_Receive_Data(uint8_t com_data)
{
      uint16_t i;
      static uint8_t stopflog[3] = {0, 0, 0}; // stopflog[0]: 地址1，stopflog[1]: 地址2，stopflog[2]: 地址5
      static uint8_t RxCounter1 = 0;
      static uint8_t RxState = 0;

      // 状态 0：接收起始地址
      if (RxState == 0 && (com_data == 0x01 || com_data == 0x02 || com_data == 0x05))
      {
            RxState = 1;
            RxBuffer1[RxCounter1++] = com_data;
      }
      // 状态 1：接收数据内容
      else if (RxState == 1)
      {
            RxBuffer1[RxCounter1++] = com_data;
            if (RxCounter1 >= 4 || com_data == 0x6B) // 最多接收4字节，或遇到结束符
            {
                  RxState = 2;
            }
      }

      // 状态 2：分析数据
      if (RxState == 2)
      {
            RxState = 0;
            if (RxBuffer1[RxCounter1 - 1] == 0x6B)
            {
                  uint8_t addr = RxBuffer1[0];
                  uint8_t cmd1 = RxBuffer1[1];
                  uint8_t cmd2 = RxBuffer1[2];
                  uint8_t valid = 0;

                  switch (addr)
                  {
                  case 0x01:
                        if (cmd1 == 0x3A && cmd2 == 0x83)
                        {
                              stopflog[0] = 1;
                              valid = 1;
                        }
                        break;
                  case 0x02:
                        if (cmd1 == 0x3A && cmd2 == 0x83)
                        {
                              stopflog[1] = 1;
                              valid = 1;
                        }
                        break;
                  case 0x05:
                        if (cmd1 == 0x3A && cmd2 == 0x83)
                        {
                              stopflog[2] = 1;
                              valid = 1;
                        }
                        break;
                  default:
                        break;
                  }

                  if (valid)
                  {
                        for (i = 0; i < 4; i++)
                              RxBuffer1[i] = 0x00;
                  }
                  else
                  {
                        for (i = 0; i < 10; i++)
                              RxBuffer1[i] = 0x00;
                  }
            }
            else
            {
                  RxCounter1 = 0;
                  Stop_Flag_Car = 2; // 异常数据标志
                  for (i = 0; i < 10; i++)
                        RxBuffer1[i] = 0x00;
            }

            RxCounter1 = 0; // 重置计数器
      }

      // 状态合并判断：收到任意一个车轮电机停止信号即认为停止
      if (stopflog[0] == 1 || stopflog[1] == 1)
      {
            Stop_Flag_Car = 1;
            stopflog[0] = 0;
            stopflog[1] = 0;
      }


      // 华贵部分判断
      if (stopflog[2] == 1)
      {
            Stop_Flag_HuaGui = 1;
            stopflog[2] = 0;
      }
}
void parse_motor_frame(void)
{
      uint8_t id = rx_date[0];
      uint8_t sign = rx_date[2];
      int32_t pos = ((uint32_t)rx_date[3] << 24) |
                    ((uint32_t)rx_date[4] << 16) |
                    ((uint32_t)rx_date[5] << 8) |
                    ((uint32_t)rx_date[6] << 0);
      if (sign == 0x01)
            pos = -pos;
      /* 1、3 号电机再反转一次 */
      if (id == 1 || id == 3)
            pos = -pos;
      Motor_pos[id - 1] = pos;
}
// 状态机枚举
typedef enum
{
      ST_IDLE = 0,  // 空闲状态
      ST_ADDR,      // 等待地址字节
      ST_SYNC,      // 等待同步字
      ST_RECV_DATA, // 接收数据
      ST_COMPLETE   // 帧接收完成
} Rx_State;

static Rx_State state_motor = ST_IDLE;
static uint8_t idx = 0;
// 命令格式：地址 + 0x36 + 校验字节
//
void Motor_Read_Call(uint8_t data)
{
      switch (state_motor)
      {
      case ST_ADDR: // 第 0 字节：地址
            if (data >= 1 && data <= 4)
            {
                  rx_date[0] = data;
                  state_motor = ST_SYNC; // 等第 1 字节
            }
            else
            {
                  state_motor = ST_IDLE; // 不是有效地址
            }
            break;

      case ST_SYNC: // 第 1 字节：必须是 0x36
            if (data == 0x36)
            {
                  rx_date[1] = data;
                  idx = 2;                    // 已收 2 字节
                  state_motor = ST_RECV_DATA; // 继续收剩余 6 字节
            }
            else
            {
                  state_motor = ST_IDLE; // 不是 0x36，整帧丢弃
            }
            break;

      case ST_RECV_DATA: // 收剩余 5 字节
            rx_date[idx++] = data;
            if (idx == 7)
                  state_motor = ST_COMPLETE;
            break;

      case ST_COMPLETE: // 解析帧最后字节0x6b
            if (data == 0x6b)
            {
                  parse_motor_frame();
            }
            state_motor = ST_IDLE; // 复位
            idx = 0;
            break;
      default:
            state_motor = ST_IDLE;
      }
}
void Motor_Read_Pos(void)
{

      for (int i = 1; i < 5; i++)
      {
            Send_Data[0] = i;
            Send_Data[1] = 0x36;
            Send_Data[2] = 0x6B;
            while (state_motor != ST_IDLE)
            {
                  __NOP();
            } // 确认上一数据接受完成
            state_motor = ST_ADDR; // 开始读取
            HAL_UART_Transmit(&huart1, Send_Data, 3, 100);
      }
}

void Motor_Enable(uint8_t Motor_Num)
{
      Send_Data[0] = Motor_Num;
      Send_Data[1] = 0xF3;
      Send_Data[2] = 0xAB;
      Send_Data[3] = 0x01;
      Send_Data[4] = 0x00;
      Send_Data[5] = 0x6B;
      HAL_UART_Transmit(&huart1, Send_Data, 6, 1000);
      HAL_Delay(2);
}
void Motor_Disable(uint8_t Motor_Num)
{
      Send_Data[0] = Motor_Num;
      Send_Data[1] = 0xF3;
      Send_Data[2] = 0xAB;
      Send_Data[3] = 0x00;
      Send_Data[4] = 0x00;
      Send_Data[5] = 0x6B;
      HAL_UART_Transmit(&huart1, Send_Data, 6, 1000);
      HAL_Delay(2);
}
void Motor_Stop(void)
{
      Send_Data[0] = 0x00;
      Send_Data[1] = 0xFE;
      Send_Data[2] = 0x98;
      Send_Data[3] = 0x00;
      Send_Data[4] = 0x6B;
      HAL_UART_Transmit(&huart1, Send_Data, 5, 1000);
      HAL_Delay(3);
}

void Motor_Reset(uint8_t Motor_Num)
{
      Send_Data[0] = Motor_Num;
      Send_Data[1] = 0xFE;
      Send_Data[2] = 0x98;
      Send_Data[3] = 0x00;
      Send_Data[4] = 0x6B;
      HAL_UART_Transmit(&huart1, Send_Data, 5, 1000);
      HAL_Delay(2);
      Send_Data[0] = Motor_Num;
      Send_Data[1] = 0x0A;
      Send_Data[2] = 0x6D;
      Send_Data[3] = 0x6B;
      HAL_UART_Transmit(&huart1, Send_Data, 4, 1000);
      HAL_Delay(2);
}
void Motor_Clear(uint8_t Motor_Num)
{
      Send_Data[0] = Motor_Num;
      Send_Data[1] = 0x0A;
      Send_Data[2] = 0x6D;
      Send_Data[3] = 0x6B;
      HAL_UART_Transmit(&huart1, Send_Data, 4, 1000);
      HAL_Delay(2);
}
void Motor_Init(void)
{
      __HAL_UART_ENABLE_IT(&huart1, UART_IT_RXNE);
      HAL_UART_Receive_IT(&huart1, &uart1_rxbuff, 1);
      HAL_Delay(100);
      Motor_Enable_All();
}
void Motor_Enable_All(void)
{
      Motor_Enable(1);
      Motor_Enable(2);
      Motor_Enable(3);
      Motor_Enable(4);
      Motor_Enable(5);
}

void Motor_Read_Current(uint8_t Motor_Num)
{
      Send_Data[0] = Motor_Num;
      Send_Data[1] = 0x3A;
      Send_Data[2] = 0x6B;
      HAL_UART_Transmit(&huart1, Send_Data, 3, 1000);
      HAL_Delay(2);
}
// 电机同步运动标志
void Motor_Run(void)
{
      Send_Data[0] = 0x00;
      Send_Data[1] = 0xFF;
      Send_Data[2] = 0x66;
      Send_Data[3] = 0x6B;
      HAL_UART_Transmit(&huart1, Send_Data, 4, 1000);
      HAL_Delay(2);
}
// Speed 单位RPM
// Acc   0---255不启动多机同步
void Motor_SetSpeed(uint8_t Motor_Num, int16_t Speed, uint8_t Acc)
{
      uint8_t Direction;
      uint16_t Speed_Temp = My_ABS(Speed);
      
      uint8_t tx_buf[8]; 
      
      tx_buf[0] = Motor_Num;
      tx_buf[1] = 0xF6;
      
      if (Motor_Num == 1 || Motor_Num == 3)
      {
            if (Speed >= 0) Direction = 0; else Direction = 1;
      }
      else
      {
            if (Speed >= 0) Direction = 1; else Direction = 0;
      }
      
      tx_buf[2] = Direction;
      tx_buf[3] = Speed_Temp >> 8;           // 高8位
      tx_buf[4] = Speed_Temp & 0xFF;         // 核心修复：低8位用 &0xFF 更安全可靠
      tx_buf[5] = Acc;
      tx_buf[6] = 0x00;
      tx_buf[7] = 0x6B;
      
      // 发送局部数组
      HAL_UART_Transmit(&huart1, tx_buf, 8, 1000);
      HAL_Delay(2);
}
// Speed 单位RPM
// Acc   0---255 (0代表关闭梯形加减速)
// Pulse 3200脉冲一圈
// 相对脉冲
void Motor_SetPosition(uint8_t Motor_Num, uint32_t Pulse, int16_t Speed, uint8_t Acc)
{
      uint8_t Direction;
      uint16_t Speed_Temp = My_ABS(Speed);
      Send_Data[0] = Motor_Num;
      Send_Data[1] = 0xFD;
      if (Motor_Num == 1 || Motor_Num == 3)
      {
            if (Speed >= 0)
                  Direction = 0;
            else
                  Direction = 1;
      }
      else
      {
            if (Speed >= 0)
                  Direction = 1;
            else
                  Direction = 0;
      }

      Send_Data[2] = Direction;
      Send_Data[3] = Speed_Temp >> 8;
      Send_Data[4] = (Speed_Temp << 8) >> 8;
      Send_Data[5] = Acc;
      Send_Data[6] = Pulse >> 24;
      Send_Data[7] = (Pulse << 8) >> 24;
      Send_Data[8] = (Pulse << 16) >> 24;
      Send_Data[9] = (Pulse << 24) >> 24;
      Send_Data[10] = 0x00;
      Send_Data[11] = 0x01;
      Send_Data[12] = 0x6B;
      HAL_UART_Transmit(&huart1, Send_Data, 13, 1000);
      if (Motor_Num == 1)
      {
            Stop_Flag_Car = 0;
            HAL_Delay(10);
            Stop_Flag_Car = 0;
      }
      HAL_Delay(5);
}
// Speed 单位RPM
// Acc   0---255 (0代表关闭梯形加减速)
// Pulse 3200脉冲一圈
// 绝对脉冲
void Motor_SetPosition_A(uint8_t Motor_Num, uint32_t Pulse, int16_t Speed, uint8_t Acc)
{
      uint16_t Speed_Temp = My_ABS(Speed);
      uint8_t Direction;
      Send_Data[0] = Motor_Num;
      Stop_Flag_HuaGui = 0;
      Send_Data[1] = 0xFD;
      if (Motor_Num == 1 || Motor_Num == 3)
      {
            if (Speed >= 0)
                  Direction = 0;
            else
                  Direction = 1;
      }
      else
      {
            if (Speed >= 0)
                  Direction = 1;
            else
                  Direction = 0;
      }

      Send_Data[2] = Direction;
      Send_Data[3] = Speed_Temp >> 8;
      Send_Data[4] = (Speed_Temp << 8) >> 8;
      Send_Data[5] = Acc;
      Send_Data[6] = Pulse >> 24;
      Send_Data[7] = (Pulse << 8) >> 24;
      Send_Data[8] = (Pulse << 16) >> 24;
      Send_Data[9] = (Pulse << 24) >> 24;
      Send_Data[10] = 0x01;
      Send_Data[11] = 0x00; // 不启用多机同步
      Send_Data[12] = 0x6B;
      HAL_UART_Transmit(&huart1, Send_Data, 13, 1000);
      HAL_Delay(2);
      if (Motor_Num == 5)
      {
            uint8_t i = 0;
            Stop_Flag_HuaGui = 0;
            for (i = 0; i < 4; i++)
            {
                  RxBuffer1[i] = 0x00; // 将存放数据数组清零
            }
      }
}
/*
---------------------------------小车运动函数---------------------------------
*/
// 根据不同电机以及不同麦轮尺寸更改
// 相对位置闭环 12800脉冲---4圈
void Car_Go(int16_t Angle, int16_t Speed, int32_t Distance, uint16_t Car_ACC) // 给定的角度、速度和距离，控制小车移动的函数。
                                                                              // 该函数根据角度的不同将速度和距离分配到各个电机。
{
      if (Angle >= 0 && Angle <= 90)
      {
            Motor_SetPosition(1, Distance, Speed, Car_ACC);
            Motor_SetPosition(2, My_ABS((45 * Distance / 45) - (Distance * Angle / 45)), (45 * Speed / 45) - (Speed * Angle / 45), Car_ACC);
            Motor_SetPosition(3, My_ABS((45 * Distance / 45) - (Distance * Angle / 45)), (45 * Speed / 45) - (Speed * Angle / 45), Car_ACC);
            Motor_SetPosition(4, Distance, Speed, Car_ACC);
      }
      else if (Angle > 90 && Angle <= 180)
      {
            Motor_SetPosition(1, My_ABS((135 * Distance / 45) - (Distance * Angle / 45)), (135 * Speed / 45) - (Speed * Angle / 45), Car_ACC);
            Motor_SetPosition(2, Distance, -Speed, Car_ACC);
            Motor_SetPosition(3, Distance, -Speed, Car_ACC);
            Motor_SetPosition(4, My_ABS((135 * Distance / 45) - (Distance * Angle / 45)), (135 * Speed / 45) - (Speed * Angle / 45), Car_ACC);
      }
      else if (Angle > -90 && Angle < 0)
      {
            Motor_SetPosition(1, My_ABS((45 * Distance + Distance * Angle) / 45), (45 * Speed / 45) + (Speed * Angle / 45), Car_ACC);
            Motor_SetPosition(2, Distance, Speed, Car_ACC);
            Motor_SetPosition(3, Distance, Speed, Car_ACC);
            Motor_SetPosition(4, My_ABS((45 * Distance + Distance * Angle) / 45), (45 * Speed / 45) + (Speed * Angle / 45), Car_ACC);
      }
      else if (Angle >= -180 && Angle <= -90)
      {
            Motor_SetPosition(1, Distance, -Speed, Car_ACC);
            Motor_SetPosition(2, My_ABS((135 * Distance + Distance * Angle) / 45), (135 * Speed + Speed * Angle) / 45, Car_ACC);
            Motor_SetPosition(3, My_ABS((135 * Distance + Distance * Angle) / 45), (135 * Speed + Speed * Angle) / 45, Car_ACC);
            Motor_SetPosition(4, Distance, -Speed, Car_ACC);
      }
      Motor_Run();
}
// 电机方向1 2
//         3 4
//  相对位置闭环 12800脉冲---4圈---1米
void Car_Go_Target(int32_t Tar_X, int32_t Tar_Y, int16_t Speed, uint16_t Car_ACC) // 根据相对目标坐标 (X, Y)，控制小车移动的函数。
                                                                                  // 其主要根据目标位置计算两组速度 V1 和 V2，用于控制不同方向上的电机
{
      int32_t V1, V2;
      V2 = Speed * My_ABS(Tar_Y - Tar_X) / (1.4 * sqrt(Tar_X * Tar_X + Tar_Y * Tar_Y));
      V1 = Speed * My_ABS(Tar_Y + Tar_X) / (1.4 * sqrt(Tar_X * Tar_X + Tar_Y * Tar_Y));
      if (Tar_X + Tar_Y >= 0)
      {
            Motor_SetPosition(1, Tar_X + Tar_Y, V1, Car_ACC);
            Motor_SetPosition(4, Tar_X + Tar_Y, V1, Car_ACC);
      }
      else
      {

            Motor_SetPosition(1, -(Tar_X + Tar_Y), -V1, Car_ACC);
            Motor_SetPosition(4, -(Tar_X + Tar_Y), -V1, Car_ACC);
      }
      if (Tar_Y - Tar_X >= 0)
      {
            Motor_SetPosition(2, Tar_Y - Tar_X, V2, Car_ACC);
            Motor_SetPosition(3, Tar_Y - Tar_X, V2, Car_ACC);
      }
      else
      {
            Motor_SetPosition(2, Tar_X - Tar_Y, -V2, Car_ACC);
            Motor_SetPosition(3, Tar_X - Tar_Y, -V2, Car_ACC);
      }
      Motor_Run();
}
// 绝对位置闭环
void Car_Go_Target_A(int32_t Tar_X, int32_t Tar_Y, int16_t Speed, uint16_t Car_ACC) // 绝对位置闭环控制函数。通过记录当前小车的坐标，
                                                                                    // 计算目标位置和当前位置的差值，然后控制小车向目标位置移动。
{
      static int32_t Car_Now_X = 0, Car_Now_Y = 0;
      int32_t Go_X, Go_Y;
      Go_X = Tar_X - Car_Now_X;
      Go_Y = Tar_Y - Car_Now_Y;
      Car_Now_X = Tar_X;
      Car_Now_Y = Tar_Y;
      int32_t V1, V2;
      V2 = Speed * My_ABS(Go_Y - Go_X) / (1.4 * sqrt(Go_X * Go_X + Go_Y * Go_Y));
      V1 = Speed * My_ABS(Go_Y + Go_X) / (1.4 * sqrt(Go_X * Go_X + Go_Y * Go_Y));

      if (Go_X + Go_Y >= 0)
      {
            Motor_SetPosition_A(1, Go_X + Go_Y, V1, Car_ACC);
            Motor_SetPosition_A(4, Go_X + Go_Y, V1, Car_ACC);
      }
      else
      {
            Motor_SetPosition_A(1, -(Go_X + Go_Y), -V1, Car_ACC);
            Motor_SetPosition_A(4, -(Go_X + Go_Y), -V1, Car_ACC);
      }
      if (Go_Y - Go_X >= 0)
      {
            Motor_SetPosition_A(2, Go_Y - Go_X, V2, Car_ACC);
            Motor_SetPosition_A(3, Go_Y - Go_X, V2, Car_ACC);
      }
      else
      {
            Motor_SetPosition_A(2, Go_X - Go_Y, -V2, Car_ACC);
            Motor_SetPosition_A(3, Go_X - Go_Y, -V2, Car_ACC);
      }
      Motor_Run();
}
// 清除车轮电机当前编码器累计量
void Car_Clear(void)
{
      Motor_Clear(1);
      Motor_Clear(2);
      Motor_Clear(3);
      Motor_Clear(4);
}

// 小车转弯
/**

  */
uint8_t Car_Turn(float Tar_Yaw, uint16_t Speed_Limit, uint16_t Car_ACC)
{

      static float Alpha = 42.35; // 30.66; // Alpha 46.8
      uint8_t ret = 0;
      static uint8_t Temp_State = 0;
      Tar_Yaw += roundf(Yaw / 10.0f) * 10.0f - Yaw; // 补偿角度误差roundf(Yaw / 10.0f) * 10.0f
      if (Temp_State == 0)
      {
            Stop_Flag_Car = 0;
            Temp_State = 1;
            if (Tar_Yaw >= 0)
            {
                  Motor_SetPosition(1, Tar_Yaw * Alpha, -Speed_Limit, Car_ACC);
                  Motor_SetPosition(2, Tar_Yaw * Alpha, Speed_Limit, Car_ACC);
                  Motor_SetPosition(3, Tar_Yaw * Alpha, -Speed_Limit, Car_ACC);
                  Motor_SetPosition(4, Tar_Yaw * Alpha, Speed_Limit, Car_ACC);
                  Motor_Run();
            }
            else
            {
                  Motor_SetPosition(1, -Tar_Yaw * Alpha, Speed_Limit, Car_ACC);
                  Motor_SetPosition(2, -Tar_Yaw * Alpha, -Speed_Limit, Car_ACC);
                  Motor_SetPosition(3, -Tar_Yaw * Alpha, Speed_Limit, Car_ACC);
                  Motor_SetPosition(4, -Tar_Yaw * Alpha, -Speed_Limit, Car_ACC);
                  Motor_Run();
            }
      }
      else if (Temp_State == 1)
      {
            if (Stop_Flag_Car == 1)
            {
                  Car_Calibration(Speed_Limit, Car_ACC);
                  Temp_State = 2;
            }
      }
      else if (Temp_State == 2)
      {
            if (Stop_Flag_Car == 1)
            {
                  Temp_State = 0;
                  ret = 1;
            }
      }
      return ret;
}

uint8_t Car_Turn1(float Tar_Yaw, uint16_t Speed_Limit, uint16_t Car_ACC)
{
      static float Alpha = 42.35; // 30.66; // Alpha 46.8
      uint8_t ret = 0;
      static uint8_t Temp_State = 0;
      if (Temp_State == 0)
      {
            Stop_Flag_Car = 0;
            Temp_State = 1;
            if (Tar_Yaw >= 0)
            {
                  Motor_SetPosition(1, Tar_Yaw * Alpha, -Speed_Limit, Car_ACC);
                  Motor_SetPosition(2, Tar_Yaw * Alpha, Speed_Limit, Car_ACC);
                  Motor_SetPosition(3, Tar_Yaw * Alpha, -Speed_Limit, Car_ACC);
                  Motor_SetPosition(4, Tar_Yaw * Alpha, Speed_Limit, Car_ACC);
                  Motor_Run();
            }
            else
            {
                  Motor_SetPosition(1, -Tar_Yaw * Alpha, Speed_Limit, Car_ACC);
                  Motor_SetPosition(2, -Tar_Yaw * Alpha, -Speed_Limit, Car_ACC);
                  Motor_SetPosition(3, -Tar_Yaw * Alpha, Speed_Limit, Car_ACC);
                  Motor_SetPosition(4, -Tar_Yaw * Alpha, -Speed_Limit, Car_ACC);
                  Motor_Run();
            }
      }
      else if (Temp_State == 1)
      {
            if (Stop_Flag_Car == 1)
            {
                  ret = 1;
                  Temp_State = 0;
            }
      }
      return ret;
}


uint8_t Car_Calibration(uint16_t Speed_Limit, uint16_t Car_ACC)
{
    static float Alpha = 42.35; // 转向系数
    static uint8_t Calib_State = 0;     // 校准状态机
    static uint8_t Turn_State = 0;      // 转向状态机
    static float Temp_Yaw = 0;          // 保存初始Yaw值
    static float Target_Angle = 0;      // 目标转向角度
    uint8_t ret = 0;

    switch (Calib_State)
    {
        case 0: // 初始化阶段
            Temp_Yaw = Yaw;
            Target_Angle = roundf(Temp_Yaw / 90.0f) * 90.0f - Temp_Yaw;
            Turn_State = 0;
            Calib_State = 1;
            break;

        case 1: // 执行转向阶段
            switch (Turn_State)
            {
                case 0: // 开始转向
                    Stop_Flag_Car = 0;
                    if (Target_Angle >= 0)
                    {
                        Motor_SetPosition(1, Target_Angle * Alpha, -Speed_Limit, Car_ACC);
                        Motor_SetPosition(2, Target_Angle * Alpha, Speed_Limit, Car_ACC);
                        Motor_SetPosition(3, Target_Angle * Alpha, -Speed_Limit, Car_ACC);
                        Motor_SetPosition(4, Target_Angle * Alpha, Speed_Limit, Car_ACC);
                    }
                    else
                    {
                        Motor_SetPosition(1, -Target_Angle * Alpha, Speed_Limit, Car_ACC);
                        Motor_SetPosition(2, -Target_Angle * Alpha, -Speed_Limit, Car_ACC);
                        Motor_SetPosition(3, -Target_Angle * Alpha, Speed_Limit, Car_ACC);
                        Motor_SetPosition(4, -Target_Angle * Alpha, -Speed_Limit, Car_ACC);
                    }
                    Motor_Run();
                    Turn_State = 1;
                    break;

                case 1: // 等待转向完成
                    if (Stop_Flag_Car == 1)
                    {
                        Turn_State = 0;
                        Calib_State = 2; // 转向完成，进入结束阶段
                    }
                    break;
            }
            break;

        case 2: // 结束阶段
            ret = 1;
            Calib_State = 0;
            Temp_Yaw = 0;
            Target_Angle = 0;
            break;
    }

    return ret;
}


//****************************************************************************************************************//
//**************************************滑轨步进电机运动函数********************************************************//
// 3200一圈  ->12mm
#define Motor_HuaGui_Pulse_DEFAULT 0 // 默认位置脉冲数
#define Motor_HuaGui_Pulse_lookya 1528
#define Motor_HuaGui_Pulse_lookji 3056
#define Motor_HuaGui_Pulse_Fang 4100 // 放物块位置
#define Motor_HuaGui_Pulse_Qu 12850  // 地面物块位置13200//1527->1.8
#define Motor_HuaGui_Pulse_TEMP 3000 // 摄像头未更新
#define Motor_HuaGui_Pulse_Qu2 11323 // 亚军
#define Motor_HuaGui_Pulse_Qu3 10000 // 冠军
uint8_t HuaGui_Motor_State = HuaGui_Motor_State_UP;
uint8_t Stop_Flag_HuaGui = 1; // 滑轨电机停止标志位
// 滑轨移动到最上端零位置
void HuaGui_UP(uint16_t Motor_HuaGui_Speed, uint16_t Motor_HuaGui_Acc)
{
      Stop_Flag_HuaGui = 0;
      HuaGui_Motor_State = HuaGui_Motor_State_UP;
      Motor_SetPosition_A(5, Motor_HuaGui_Pulse_DEFAULT, Motor_HuaGui_Speed, Motor_HuaGui_Acc);
}
// 滑轨移动到载物台放置位置
void HuaGui_Fang(uint16_t Motor_HuaGui_Speed, uint16_t Motor_HuaGui_Acc)
{
      Stop_Flag_HuaGui = 0;
      HuaGui_Motor_State = HuaGui_Motor_State_Fang;
      Motor_SetPosition_A(5, Motor_HuaGui_Pulse_Fang, Motor_HuaGui_Speed, Motor_HuaGui_Acc);
}
// 滑轨移动到地面取物位置
void HuaGui_Qu(uint16_t Motor_HuaGui_Speed, uint16_t Motor_HuaGui_Acc)
{
      if (HuaGui_Servo_State == HuaGui_OUT)
      {
            Stop_Flag_HuaGui = 0;
            HuaGui_Motor_State = HuaGui_Motor_State_Qu;
            Motor_SetPosition_A(5, Motor_HuaGui_Pulse_Qu, Motor_HuaGui_Speed, Motor_HuaGui_Acc);
      }
}
// 滑轨移动到亚军放物位置
void HuaGui_Qu2(uint16_t Motor_HuaGui_Speed, uint16_t Motor_HuaGui_Acc)
{
      if (HuaGui_Servo_State == HuaGui_OUT)
      {
            Stop_Flag_HuaGui = 0;
            HuaGui_Motor_State = HuaGui_Motor_State_Qu2;
            Motor_SetPosition_A(5, Motor_HuaGui_Pulse_Qu2, Motor_HuaGui_Speed, Motor_HuaGui_Acc);
      }
}
// 滑轨移动到冠军放物位置
void HuaGui_Qu3(uint16_t Motor_HuaGui_Speed, uint16_t Motor_HuaGui_Acc)
{
      if (HuaGui_Servo_State == HuaGui_OUT)
      {
            Stop_Flag_HuaGui = 0;
            HuaGui_Motor_State = HuaGui_Motor_State_Qu3;
            Motor_SetPosition_A(5, Motor_HuaGui_Pulse_Qu3, Motor_HuaGui_Speed, Motor_HuaGui_Acc);
      }
}
// 摄像头
void HuaGui_SheXiang(uint16_t Motor_HuaGui_Speed, uint16_t Motor_HuaGui_Acc)
{
      Stop_Flag_HuaGui = 0;
      HuaGui_Motor_State = HuaGui_Motor_State_TEMP;
      Motor_SetPosition_A(5, Motor_HuaGui_Pulse_TEMP, Motor_HuaGui_Speed, Motor_HuaGui_Acc);
}
// 看亚军位置
void HuaGui_LookYa(uint16_t Motor_HuaGui_Speed, uint16_t Motor_HuaGui_Acc)
{
      Stop_Flag_HuaGui = 0;
      HuaGui_Motor_State = HuaGui_Motor_State_LookYa;
      Motor_SetPosition_A(5, Motor_HuaGui_Pulse_lookya, Motor_HuaGui_Speed, Motor_HuaGui_Acc);
}
// 看亚军位置
void HuaGui_LookJi(uint16_t Motor_HuaGui_Speed, uint16_t Motor_HuaGui_Acc)
{
      Stop_Flag_HuaGui = 0;
      HuaGui_Motor_State = HuaGui_Motor_State_LookJi;
      Motor_SetPosition_A(5, Motor_HuaGui_Pulse_lookji, Motor_HuaGui_Speed, Motor_HuaGui_Acc);
}
