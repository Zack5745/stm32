#include "IMU.h"
float Yaw;
float Last_Yaw;
uint8_t uartdata;
uint8_t  YawL, YawH,VL,VH, SUM;
uint8_t RxState = WAIT_HEADER1;
uint8_t receivedData[9];
uint8_t dmaBuffer[9];
uint8_t dataIndex = 0;
void IMU_Init(void)
{
      uint8_t temp[5] = {0xFF, 0xAA, 0x76, 0x00, 0x00};//角度归零
      HAL_UART_Transmit(&huart2, temp, 5, 0xffff);
			HAL_Delay(10);
			// 开启串口接收中断
      HAL_UART_Receive_IT(&huart2, &uartdata, sizeof(uartdata));
}
void IMU_Receive_Data(uint8_t com_data)
{
switch (RxState)
{
    case WAIT_HEADER1:
        if (uartdata == 0x55)
        {
            RxState = WAIT_HEADER2;
        }
        break;

    case WAIT_HEADER2:
        if (uartdata == 0x53)
        {
            RxState = RECEIVE_DATA;
            dataIndex = 0;
        }
        else
        {
            RxState = WAIT_HEADER1; // 如果不是预期的头部，重新等待第一个头部
        }
        break;

    case RECEIVE_DATA:
        receivedData[dataIndex++] = uartdata;
        if (dataIndex == 9)  // 如果接收的数据长度达到9个字节
        {
            // 解析数据
            YawL = receivedData[4];
            YawH = receivedData[5];
						VL =receivedData[6];
					  VH =receivedData[7];
            SUM = receivedData[8];

            // 校验和计算
            uint8_t calculatedSum = 0x55 + 0x53 + YawH + YawL+VL+VH;
            if (calculatedSum == SUM)
            {
                // 校验通过，处理数据
                Yaw = (float)((YawH << 8) | YawL) / 32768 * 180;

                // 角度归一化处理
                if (Yaw - Last_Yaw > 180)
                {
                    Yaw -= 360;
                }
                else if (Yaw - Last_Yaw < -180)
                {
                    Yaw += 360;
                }

                // 更新上次的偏航角
                Last_Yaw = Yaw;

                // 偏航角补偿
                //Yaw += Yaw_Compensate;
            }
            else
            {
                // 校验失败，忽略数据
            }

            RxState = WAIT_HEADER1; // 重置状态机，等待下一个数据帧     
        }
        break;
}
}

