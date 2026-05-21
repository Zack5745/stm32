#include "Move.h"
#include "LCD.h"
#include "Servo.h"

/* 滑轨位置控制 - 使用查表法优化多条件判断 */
const HuaGui_Servo_States dir_to_hguistate[] = {
    [0] = HuaGui_OUT, // Dir 0 -> 外侧位置
    [1] = HuaGui_1,   // Dir 1 -> 1号台
    [2] = HuaGui_2,   // Dir 2 -> 2号台
    [3] = HuaGui_3,   // Dir 3 -> 3号台
    [4] = HuaGui_4,   // Dir 4 -> 4号台
    [5] = HuaGui_5    // Dir 5 -> 5号台
};
// 初始化函数，初始化舵机和电机
void Move_Init(void)
{
    HuaGui_UP(400, 200);
    Stop_Flag_HuaGui = 0;
    while(Stop_Flag_HuaGui!=1){//确认达到最高位置
        Motor_Read_Current(5);
        HAL_Delay(100);
    }
    HuaGui_Servo_Init(); //
}
// 定义任务状态枚举，用于物料搬运的状态机
typedef enum
{
    Stop_State = 0,     // 停止状态
    Get_JiaoZhun_State, // 校准状态
    Ready_State,        // 准备状态
    Get_State1,         // 获取状态1
    Get_State2,         // 获取状态2
    Get_State3,         // 获取状态3
    Get_State4,         // 获取状态4
    Get_State5,         // 获取状态5
    Get_State6,         // 获取状态6
    Get_State7,         // 获取状态7
    Get_State8,         // 获取状态8
    End_State           // 结束状态
} Get_Loads_States;
/**
 * @brief 获取货物的状态机处理函数
 * @param Dir 货物的方向，1-5表示放在小车位置
 * @param From 货物的来源，0圆柱 1 ?
 * @return uint8_t 返回状态，1代表操作完成，2代表货物已就位，3代表货物释放完成
 */
uint8_t Get_Loads(uint8_t Dir, uint8_t From, uint16_t Motor_HuaGui_Speed, uint16_t Motor_HuaGui_Acc)
{
    uint8_t Get_Loads_Return = 0;
    static Get_Loads_States Get_Loads_State = Stop_State;
    Counter_Times = 300;

    switch (Get_Loads_State)
    {
    case Stop_State:
        // 启动滑轨上升运动
        if (HuaGui_Servo_State != HuaGui_OUT)
        { // 确保舵机动作规范
            HuaGui_UP(Motor_HuaGui_Speed, Motor_HuaGui_Acc);
            Counter_Enable = 1;
        }
        Get_Loads_State = Get_JiaoZhun_State;
        break;

    case Get_JiaoZhun_State:
        if (Stop_Flag_HuaGui == 1 || Counter_Enable == 0)
        {
            Get_Loads_State = Ready_State;
            Counter_Enable = 0;
        }
        break;

    case Ready_State:
    {

        uint8_t temp2 = JiaZhua_Turn(JiaZhua_Open);
        uint8_t temp3 = HuaGui_Turn(HuaGui_OUT);
        uint8_t temp4 = Camera_Turn(Camera_Init); // 取物块在内测
        if (temp2 == 1 && temp3 == 1 && Stop_Flag_HuaGui == 1 && temp4 == 1)
        {
                HuaGui_Qu(Motor_HuaGui_Speed, Motor_HuaGui_Acc);
                Counter_Enable = 1;
                Get_Loads_State = Get_State1;

        }
        break;
    }
    case Get_State1:
        if (Stop_Flag_HuaGui == 1 || Counter_Enable == 0)
        {
            Get_Loads_State = Get_State2;
            Counter_Enable = 0;
        }
        break;

    case Get_State2:
    {
        uint8_t temp1 = 0;
        if (From == 0)
        {
            temp1 = JiaZhua_Turn(JiaZhua_Close1);
        }
        else if (From == 1)
        {
            temp1 = JiaZhua_Turn(JiaZhua_Close2);
        }
        if (temp1 == 1)
        {
            Get_Loads_State = Get_State3;
            HuaGui_UP(Motor_HuaGui_Speed, Motor_HuaGui_Acc);
            Counter_Enable = 1;
        }
        break;
    }

    case Get_State3:
        if (Stop_Flag_HuaGui == 1 || Counter_Enable == 0)
        {
            Get_Loads_State = Get_State4;
            Get_Loads_Return = 2;
            Counter_Enable = 0;
        }
        break;

    case Get_State4:
    {
        uint8_t temp1 = HuaGui_Turn(dir_to_hguistate[Dir]);
        uint8_t temp2 = Camera_Turn(Camera_Init);
        if (temp1 == 1 && temp2 == 1)
        {
            Get_Loads_State = Get_State5;
            HuaGui_Fang(Motor_HuaGui_Speed, Motor_HuaGui_Acc);
        }
        break;
    }

    case Get_State5:
        if (Stop_Flag_HuaGui == 1)
        {
            Get_Loads_State = Get_State6;
        }
        break;

    case Get_State6:
    {
        uint8_t temp1 = JiaZhua_Turn(JiaZhua_Open_Temp);
        if (temp1 == 1)
        {
            Get_Loads_Return = 3;
            Get_Loads_State = Get_State7;
            HuaGui_UP(Motor_HuaGui_Speed, Motor_HuaGui_Acc);
            Counter_Enable = 1;
        }
        break;
    }

    case Get_State7:
        if (Stop_Flag_HuaGui == 1 || Counter_Enable == 0)
        {
            Get_Loads_State = Get_State8;
            Counter_Enable = 0;
        }
        break;

    case Get_State8:
    {
        uint8_t temp2 = HuaGui_Turn(HuaGui_OUT);
        uint8_t temp3 = JiaZhua_Turn(JiaZhua_Open);
        if (temp2 == 1 && temp3 == 1)
        {
            Get_Loads_State = End_State;
        }
        break;
    }
    case End_State:
        Get_Loads_State = Stop_State;
        Get_Loads_Return = 1;
        break;
    default:
        // 异常处理，重置状态机
        Get_Loads_State = Stop_State;
        break;
    }

    return Get_Loads_Return;
}

typedef enum
{
    Put_State,          // 放置货物的初始状态
    Put_JiaoZhun_State, // 校准状态，滑轨上升
    Put_Ready_State,    // 准备状态，等待方向调整、夹爪打开和滑轨内移动完成
    Put_State1,         // 放置货物的第1状态，滑轨前进至放置位置
    Put_State2,         // 放置货物的第2状态，夹爪关闭
    Put_State3,         // 放置货物的第3状态，滑轨上升
    Put_State4,         // 放置货物的第4状态，滑轨移动到外部
    Put_State5,         // 放置货物的第5状态，滑轨下降至放置位置
    Put_State6,         // 放置货物的第6状态，夹爪打开，放置货物
    Put_State7,         // 放置货物的第7状态，滑轨再次上升摄像头
    Put_State8,         // 上升完全
    Put_End_State,      // 结束状态，操作完成，回到初始状态

} Put_Loads_States;
/**
 * @brief 获取货物的状态机处理函数
 * @param Dir 货物的方向，1-5表示放在小车位置
 * @param Tar 货物的放置位置0地底 1亚军 2冠军
 * @return uint8_t 返回状态，1代表操作完成，2代表操作中
 */
uint8_t Put_Loads(uint8_t Dir, uint8_t Tar, uint16_t Motor_HuaGui_Speed, uint16_t Motor_HuaGui_Acc)
{
    Counter_Times = 300;
    uint8_t Put_Loads_Return = 0;
    static Put_Loads_States Put_Loads_State = Put_State;

    switch (Put_Loads_State)
    {
    case Put_State:
    {
        // 滑轨上升，进入校准状态
        HuaGui_UP(Motor_HuaGui_Speed, Motor_HuaGui_Acc);
        Counter_Enable = 1;
        Put_Loads_State = Put_JiaoZhun_State;
        break;
    }
    case Put_JiaoZhun_State:
    {
        // 校准完成后进入准备状态
        if (Stop_Flag_HuaGui == 1 || Counter_Enable == 0)
        {
            Put_Loads_State = Put_Ready_State;
            Counter_Enable = 0;
        }
        break;
    }
    case Put_Ready_State:
    {
        // 调整方向，打开夹爪，滑轨移动到放置位置
        if (Stop_Flag_HuaGui == 1)
        {
            uint8_t temp2 = JiaZhua_Turn(JiaZhua_Open_Temp);
            uint8_t temp3 = HuaGui_Turn(dir_to_hguistate[Dir]);
            uint8_t temp4 = Camera_Turn(Camera_Init);
            if ((temp2 == 1) && (temp3 == 1) && temp4 == 1)
            {
                Put_Loads_State = Put_State1;
                HAL_Delay(100);
                HuaGui_Fang(Motor_HuaGui_Speed, Motor_HuaGui_Acc);
            }
        }
        break;
    }
    case Put_State1:
    {
        // 滑轨到达目标位置，进入下一状态
        if (Stop_Flag_HuaGui == 1)
        {
            Put_Loads_State = Put_State2;
        }
        break;
    }
    case Put_State2:
    {
        // 夹爪关闭，进入下一状态
        uint8_t temp1 = 0;
       if(Tar==0){
        temp1 = JiaZhua_Turn(JiaZhua_Close1);
       }
       else{
        temp1 = JiaZhua_Turn(JiaZhua_Close2);
       }
        if (temp1 == 1)
        {
            // HAL_Delay(100);
            Put_Loads_State = Put_State3;
            HuaGui_UP(Motor_HuaGui_Speed, Motor_HuaGui_Acc);
        }
        break;
    }

    case Put_State3:
    {
        // 滑轨上升后进入下一状态
        HAL_Delay(500);
        Put_Loads_State = Put_State4;
        Counter_Enable = 0;
        break;
    }

    case Put_State4:
    {
        // 准备放置货物
        if (Tar != 0)
        {
            // 方向值大于5，先进行摄像头外移再滑轨转向
            uint8_t temp2 = Camera_Turn(Camera_Out);
            HAL_Delay(700);
            uint8_t temp1 = HuaGui_Turn(HuaGui_OUT);
            if (temp1 == 1)
            {
                if (Tar == 1)
                {
                    HuaGui_Qu(Motor_HuaGui_Speed, Motor_HuaGui_Acc); // 取物高度与放物高度一至地面高度
                }
                else if (Tar == 2)
                {
                    HuaGui_Qu2(Motor_HuaGui_Speed, Motor_HuaGui_Acc);
                }
                else if (Tar == 3)
                {
                    HuaGui_Qu3(Motor_HuaGui_Speed, Motor_HuaGui_Acc);
                }
                Counter_Enable = 1;
                Put_Loads_State = Put_State5;
            }
        }
        else
        {
            uint8_t temp1 = HuaGui_Turn(HuaGui_OUT);
            if (temp1 == 1)
            {
                if (Tar == 0)
                {
                    HuaGui_Qu(Motor_HuaGui_Speed, Motor_HuaGui_Acc); // 取物高度与放物高度一至地面高度
                }
                Counter_Enable = 1;
                Put_Loads_State = Put_State5;
            }
        }
        break;
    }
    case Put_State5:
    {
        if (Stop_Flag_HuaGui == 1 || Counter_Enable == 0)
        {
            Put_Loads_State = Put_State6;
            Counter_Enable = 0;
        }
        break;
    }
    case Put_State6:
    {
        // 打开夹爪放置货物，滑轨再次上升到摄像头状态即可运动
        uint8_t temp1 = JiaZhua_Turn(JiaZhua_Open);
        Put_Loads_State = Put_State7;
        HuaGui_UP(Motor_HuaGui_Speed, Motor_HuaGui_Acc);
        HAL_Delay(400); // 上升一段距离
        Counter_Enable = 1;
        Put_Loads_Return = 2;
        break;
    }
    case Put_State7:
    {
        if (Stop_Flag_HuaGui == 1 || Counter_Enable == 0)
        {
            Put_Loads_State = Put_End_State;
            Counter_Enable = 0;
        }
        break;
    }
    case Put_End_State:
    {
        // 操作完成，返回初始状态
        Put_Loads_State = Put_State;
        Put_Loads_Return = 1;
        break;
    }
    default:
    {
        // 异常处理，重置状态机
        Put_Loads_State = Put_State;
        break;
    }
    }

    return Put_Loads_Return;
}
