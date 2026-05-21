#include "main.h"
#include "mec.h"
// 上位机通过uart4发送控制任务
//  全局变量定义
uint8_t Task_Num0 = 0;    // 当前任务编号
int16_t Task_Num1 = 0;    // 当前任务数据1
int16_t Task_Num2 = 0;    // 当前任务数据2
uint8_t Running_Flag = 0; // 任务运行标志位
uint8_t Car_Turn_Use_IMU = 1;

// 运行模式相关变量
uint8_t Running_Mode = 0; // 当前速度模式
uint16_t Car_Speed = 200; // 小车的速度
uint8_t Car_Acc = 150;    // 小车的加速度

uint16_t Car_Speed1 = 350; // 小车的速度
uint8_t Car_Acc1 = 150;    // 小车的加速度

uint16_t Car_Speed_Slow = 150;       // 小车的慢速速度
uint8_t Car_Acc_Slow = 100;          // 小车的慢速加速度
uint16_t Car_Turn_Speed_Limit = 200; // 小车转向速度限制
uint16_t Motor_HuaGui_Speed = 400;   // 滑轨的速度
uint8_t Motor_HuaGui_ACC = 220;      // 滑轨的加速度

// 任务相关的标志位和数据存储
uint8_t Task_Flag[100] = {0};      // 任务标志位数组
int16_t Task_Data1[100] = {0};     // 任务数据1数组
int16_t Task_Data2[100] = {0};     // 任务数据2数组
extern volatile  uint8_t Car_Counter_Enable; // 外部变量，车轮计数器启用标志
extern volatile  uint16_t Car_Counter_Times; // 外部变量，车轮计数器时间
void Control_Proc(void)
{

    // 处理任务标志位
    if (PI_Data0 != 0)
    {
        Task_Flag[PI_Data0] = 1;
        Task_Data1[PI_Data0] = PI_Data1;
        Task_Data2[PI_Data0] = PI_Data2;
        Task_Num0 = PI_Data0;
        Task_Num1 = PI_Data1;
        Task_Num2 = PI_Data2;

        // 清除数据
        PI_Data0 = 0;
        PI_Data1 = 0;
        PI_Data2 = 0;
        Running_Flag = 1;
    }

    // 处理任务1：小车移动（x，y）
    if (Task_Flag[1])
    {
        static uint8_t temp = 0;
        Car_Counter_Times = 1000;

        if (temp == 0)
        {

            Car_Go_Target(-Task_Data1[1] * 132.81, -Task_Data2[1] * 130.6, Car_Speed1, Car_Acc1);

            Car_Counter_Enable = 1;
            Stop_Flag_Car = 0;
            temp = 1;
        }
        else if (temp == 1)
        {

            if (Stop_Flag_Car == 1 || Car_Counter_Enable == 0)
            {
                Car_Counter_Enable = 0;
                temp = 0;
                Task_Flag[1] = 0;
                HAL_UART_Transmit(&huart4, (uint8_t *)"01", 2, 0xffff); // 发送任务完成信号
                Running_Flag = 0;
            }
        }
    }

    // 处理任务2：小车转向
    if (Task_Flag[2])
    {
        static uint8_t temp = 0;
        if (temp == 0)
        {
            if (Car_Turn(Task_Data1[2], Car_Turn_Speed_Limit, Car_Acc_Slow) == 1)
            {
                temp = 1;
            }
        }
        else if (temp == 1)
        {
            temp = 0;
            Task_Flag[2] = 0;
            HAL_UART_Transmit(&huart4, (uint8_t *)"02", 2, 0xffff); // 发送任务完成信号
            Running_Flag = 0;
        }
    }

    // 处理任务3：滑轨上下移动
    if (Task_Flag[3])
    {
        static uint8_t temp = 0;
        if (temp == 0)
        {
            switch (Task_Data1[3])
            {
            case 0: // 取物操作
                HuaGui_Qu(Motor_HuaGui_Speed, Motor_HuaGui_ACC);
                //JiaZhua_Turn(JiaZhua_Close);
                break;
            case 1: // 亚军位置
                HuaGui_Qu2(Motor_HuaGui_Speed, Motor_HuaGui_ACC);
                break;
            case 2: // 冠军位置
                HuaGui_Qu3(Motor_HuaGui_Speed, Motor_HuaGui_ACC);
                break;
            case 3: // 摄像头位置
                HuaGui_SheXiang(Motor_HuaGui_Speed, Motor_HuaGui_ACC);
                break;
            case 4: // 季军观察 + 打开夹爪
                HuaGui_LookJi(Motor_HuaGui_Speed, Motor_HuaGui_ACC);
                //JiaZhua_Turn(JiaZhua_Open);
                break;
            case 5: // 亚军观察
                HuaGui_LookYa(Motor_HuaGui_Speed, Motor_HuaGui_ACC);
                //JiaZhua_Turn(JiaZhua_Open);
                break;
            case 6: // 上升操作
                HuaGui_UP(Motor_HuaGui_Speed, Motor_HuaGui_ACC);
                //JiaZhua_Turn(JiaZhua_Open);
                break;
            default:
                break;
            }
            temp = 1;
        }
        else if (temp == 1)
        {
            if (Stop_Flag_HuaGui == 1)
            {
                temp = 0;
                Task_Flag[3] = 0;
                HAL_UART_Transmit(&huart4, (uint8_t *)"03", 2, 0xffff); // 发送任务完成信号
                Running_Flag = 0;
            }
        }
    }
    // 处理任务4：滑轨内外旋转
    if (Task_Flag[4])
    {
        static uint8_t temp = 0;
        if (temp == 0)
        {
            if (Task_Data1[4] == 0)
            {
                if (HuaGui_Turn(HuaGui_Init) == 1)
                {
                    temp = 1;
                }
            }
            else if (Task_Data1[4] == 1)
            {
                if (HuaGui_Turn(HuaGui_OUT) == 1)
                {
                    temp = 1;
                }
            }
        }
        else if (temp == 1)
        {
            temp = 0;
            Task_Flag[4] = 0;
            HAL_UART_Transmit(&huart4, (uint8_t *)"04", 2, 0xffff); // 发送任务完成信号
            Running_Flag = 0;
        }
    }
    // 处理任务5：取物料
    if (Task_Flag[5])
    {
        static uint8_t temp = 0;
        static uint8_t temp1 = 0;
        static uint8_t temp2 = 0;
        temp1 = Task_Data1[5];
        temp2 = Task_Data2[5];
        if (temp == 0)
        {
            uint8_t temp_state = Get_Loads(temp1, temp2, Motor_HuaGui_Speed, Motor_HuaGui_ACC);
            if (temp_state == 1)
            {
                temp = 1;
            }
            else if (temp_state == 2)
            {
                HAL_UART_Transmit(&huart4, (uint8_t *)"95", 2, 0xffff); //
            }
            else if (temp_state == 3)
            {
                HAL_UART_Transmit(&huart4, (uint8_t *)"85", 2, 0xffff); //
            }
        }
        else if (temp == 1)
        {

            temp = 0;
            temp1 = 0;
            temp2 = 0;
            Task_Flag[5] = 0;
            HAL_UART_Transmit(&huart4, (uint8_t *)"05", 2, 0xffff); // 发送任务完成信号
            Running_Flag = 0;
        }
    }

    // 处理任务6：放置物料
    if (Task_Flag[6])
    {
        static uint8_t temp = 0;
        static uint8_t temp1 = 0;
        static uint8_t temp2 = 0;
        temp1 = Task_Data1[6];
        temp2 = Task_Data2[6];
        if (temp == 0)
        {
            uint8_t temp_state = Put_Loads(temp1, temp2, Motor_HuaGui_Speed, Motor_HuaGui_ACC);
            if (temp_state == 1)
            {
                temp = 1;
            }
            else if (temp_state == 2)
            {
                HAL_UART_Transmit(&huart4, (uint8_t *)"96", 2, 0xffff); //
            }
        }
        else if (temp == 1)
        {
            temp = 0;
            temp1 = 0;
            temp2 = 0;
            Task_Flag[6] = 0;
            HAL_UART_Transmit(&huart4, (uint8_t *)"06", 2, 0xffff); // 发送任务完成信号
            Running_Flag = 0;
        }
    }

    // 处理任务7：车身角度回正
    if (Task_Flag[7])
    {

        Car_Counter_Times = 200;
        Car_Counter_Enable = 1;
        uint8_t temp = Car_Calibration(Car_Speed_Slow, Car_Acc_Slow);
        Stop_Flag_Car = 0;
        if (temp == 1 || Car_Counter_Enable == 0)
        {
            Car_Counter_Enable = 0;
            Task_Flag[7] = 0;
            HAL_UART_Transmit(&huart4, (uint8_t *)"07", 2, 0xffff); // 发送任务完成信号
            Running_Flag = 0;
            temp = 0;
        }
    }
    // 夹爪位置伸缩
    if (Task_Flag[8])
    {
        static uint8_t temp1 = 0;
        if (temp1 == 0)
        {
            if (Task_Data1[8] == 0)
            {
                temp1 = Camera_Turn(Camera_Init);
            }
            else if (Task_Data1[8] == 1)
            {
                temp1 = Camera_Turn(Camera_Out);
            }
        }
        else if (temp1 == 1)
        {
            temp1 = 0;
            HAL_UART_Transmit(&huart4, (uint8_t *)"08", 2, 0xffff); // 发送任务完成信号
            Task_Flag[8] = 0;
        }
    }
    // 处理任务9：小车移动毫米（x，y）
    if (Task_Flag[9])
    {
        static uint8_t temp = 0;
        if (Task_Data1[9] <= 5 && Task_Data2[9] <= 5)
        {
            Car_Counter_Times = 150;
        }
        else
        {
            Car_Counter_Times = 400;
        }
        if (temp == 0)
        {
            Car_Go_Target(-Task_Data1[9] * 1.306, -Task_Data2[9] * 1.306, Car_Speed_Slow, Car_Acc_Slow);
            temp = 1;
            Car_Counter_Enable = 1;
        }
        else if (temp == 1)
        {
            if (Stop_Flag_Car == 1 || Car_Counter_Enable == 0)
            {
                Car_Counter_Enable = 0;
                temp = 0;
                Task_Flag[9] = 0;
                HAL_UART_Transmit(&huart4, (uint8_t *)"09", 2, 0xffff); // 发送任务完成信号
                Running_Flag = 0;
            }
        }
    }
    if (Task_Flag[10]) // 修改速度
    {
        Car_Speed1 = Task_Data1[10] > 0 ? Task_Data1[10] : -Task_Data1[10];
        Car_Acc1 = Task_Data2[10] > 0 ? Task_Data2[10] : -Task_Data2[10];
        HAL_UART_Transmit(&huart4, (uint8_t *)"10", 2, 0xffff);
        Task_Flag[10] = 0;
    }

}
