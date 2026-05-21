#include "PI.h"

// 缓冲区和标志变量定义
uint8_t uart4_rxbuff;           // 接收的单字节数据缓冲区
uint8_t PI_RawData0[2];        // 存储从接收数据帧中提取的第一个数据部分
uint8_t PI_RawData1[4];        // 存储从接收数据帧中提取的第二个数据部分
uint8_t PI_RawData2[4];        // 存储从接收数据帧中提取的第三个数据部分
uint8_t RxFlag = 0;            // 数据接收完成标志

uint8_t PI_Data0 = 0;          // 存储解析后的第一个数据值|外部
int16_t PI_Data1;             // 存储解析后的第二个数据值 |变量
int16_t PI_Data2;             // 存储解析后的第三个数据值 |

// 初始化PI模块
void PI_Init(void)
{
    __HAL_UART_ENABLE_IT(&huart4, UART_IT_RXNE); // 使能UART4接收中断
    HAL_UART_Receive_IT(&huart4, &uart4_rxbuff, 1); // 启动UART4接收中断
}

// 处理接收到的数据//uart4中断回调函数中读取的数据已经存到com_date中
void PI_Receive_Data(uint8_t com_data)
{
    uint8_t i;
    static uint8_t RxCounter = 0; // 数据接收计数器
    static uint8_t RxState = 0;   // 数据接收状态
    if (RxState == 0 && com_data == '@' && RxFlag == 0) // 如果帧头为 '@'，且尚未接收完整数据
    {
        // 清空数据缓冲区
        for (i = 0; i < 4; i++)
        {
            PI_RawData1[i] = 0x00;
        }
        for (i = 0; i < 4; i++)
        {
            PI_RawData2[i] = 0x00;
        }
        for (i = 0; i < 2; i++)
        {
            PI_RawData0[i] = 0x00;
        }
        RxState = 1;   // 进入接收数据状态1
        RxCounter = 0; // 重置接收计数器
    }
    else if (RxState == 1) // 数据接收状态1
    {
        if (com_data == '!') // 如果接收到 '!'，进入状态2
        {
            RxState = 2;
            RxCounter = 0;
        }
        else
        {
            PI_RawData0[RxCounter++] = com_data; // 存储数据到PI_RawData0
        }
    }
    else if (RxState == 2) // 数据接收状态2
    {
        if (com_data == '|') // 如果接收到 '|'，进入状态3
        {
            RxState = 3;
            RxCounter = 0;
        }
        else
        {
            PI_RawData1[RxCounter++] = com_data; // 存储数据到PI_RawData1
        }
    }
    else if (RxState == 3) // 数据接收状态3
    {
        if (com_data == '#') // 如果接收到 '#'，表示数据接收完成
        {
            RxCounter = 0;
            RxState = 0;
            RxFlag = 1; // 设置数据接收完成标志
        }
        else
        {
            PI_RawData2[RxCounter++] = com_data; // 存储数据到PI_RawData2
        }
    }
}

// 处理接收到的数据
void PI_Data_Receive_Proc(void)
{
    if (RxFlag == 1) // 如果数据接收完成
    {
        // 将PI_RawData0转换为数字并存储到PI_Data0
        PI_Data0 = Char_To_Num(PI_RawData0[0]) * 10 + Char_To_Num(PI_RawData0[1]);

        // 处理PI_RawData1中的数据，存储到PI_Data1
        if (PI_RawData1[0] == '+')
            PI_Data1 = Char_To_Num(PI_RawData1[1]) * 100 + Char_To_Num(PI_RawData1[2]) * 10 + Char_To_Num(PI_RawData1[3]);
        else if (PI_RawData1[0] == '-')
            PI_Data1 = -Char_To_Num(PI_RawData1[1]) * 100 - Char_To_Num(PI_RawData1[2]) * 10 - Char_To_Num(PI_RawData1[3]);

        // 处理PI_RawData2中的数据，存储到PI_Data2
        if (PI_RawData2[0] == '+')
            PI_Data2 = Char_To_Num(PI_RawData2[1]) * 100 + Char_To_Num(PI_RawData2[2]) * 10 + Char_To_Num(PI_RawData2[3]);
        else if (PI_RawData2[0] == '-')
            PI_Data2 = -Char_To_Num(PI_RawData2[1]) * 100 - Char_To_Num(PI_RawData2[2]) * 10 - Char_To_Num(PI_RawData2[3]);

        RxFlag = 0; // 重置数据接收标志

    }
}

// 将字符转换为数字
uint8_t Char_To_Num(uint8_t Char_Temp)
{
    uint8_t temp;

    switch (Char_Temp)
    {
        case '0': temp = 0; break;
        case '1': temp = 1; break;
        case '2': temp = 2; break;
        case '3': temp = 3; break;
        case '4': temp = 4; break;
        case '5': temp = 5; break;
        case '6': temp = 6; break;
        case '7': temp = 7; break;
        case '8': temp = 8; break;
        case '9': temp = 9; break;
        default: temp = 0; // 错误处理，默认返回0
    }
    return temp;
}
