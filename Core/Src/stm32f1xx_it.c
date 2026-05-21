/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    stm32f1xx_it.c
  * @brief   Interrupt Service Routines.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "stm32f1xx_it.h"
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN TD */

/* USER CODE END TD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/* External variables --------------------------------------------------------*/
extern TIM_HandleTypeDef htim6;
extern UART_HandleTypeDef huart4;
extern UART_HandleTypeDef huart5;
extern UART_HandleTypeDef huart1;
extern UART_HandleTypeDef huart2;
/* USER CODE BEGIN EV */

/* USER CODE END EV */

/******************************************************************************/
/*           Cortex-M3 Processor Interruption and Exception Handlers          */
/******************************************************************************/
/**
  * @brief This function handles Non maskable interrupt.
  */
void NMI_Handler(void)
{
  /* USER CODE BEGIN NonMaskableInt_IRQn 0 */

  /* USER CODE END NonMaskableInt_IRQn 0 */
  /* USER CODE BEGIN NonMaskableInt_IRQn 1 */
   while (1)
  {
  }
  /* USER CODE END NonMaskableInt_IRQn 1 */
}

/**
  * @brief This function handles Hard fault interrupt.
  */
void HardFault_Handler(void)
{
  /* USER CODE BEGIN HardFault_IRQn 0 */

  /* USER CODE END HardFault_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_HardFault_IRQn 0 */
    /* USER CODE END W1_HardFault_IRQn 0 */
  }
}

/**
  * @brief This function handles Memory management fault.
  */
void MemManage_Handler(void)
{
  /* USER CODE BEGIN MemoryManagement_IRQn 0 */

  /* USER CODE END MemoryManagement_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_MemoryManagement_IRQn 0 */
    /* USER CODE END W1_MemoryManagement_IRQn 0 */
  }
}

/**
  * @brief This function handles Prefetch fault, memory access fault.
  */
void BusFault_Handler(void)
{
  /* USER CODE BEGIN BusFault_IRQn 0 */

  /* USER CODE END BusFault_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_BusFault_IRQn 0 */
    /* USER CODE END W1_BusFault_IRQn 0 */
  }
}

/**
  * @brief This function handles Undefined instruction or illegal state.
  */
void UsageFault_Handler(void)
{
  /* USER CODE BEGIN UsageFault_IRQn 0 */

  /* USER CODE END UsageFault_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_UsageFault_IRQn 0 */
    /* USER CODE END W1_UsageFault_IRQn 0 */
  }
}

/**
  * @brief This function handles System service call via SWI instruction.
  */
void SVC_Handler(void)
{
  /* USER CODE BEGIN SVCall_IRQn 0 */

  /* USER CODE END SVCall_IRQn 0 */
  /* USER CODE BEGIN SVCall_IRQn 1 */

  /* USER CODE END SVCall_IRQn 1 */
}

/**
  * @brief This function handles Debug monitor.
  */
void DebugMon_Handler(void)
{
  /* USER CODE BEGIN DebugMonitor_IRQn 0 */

  /* USER CODE END DebugMonitor_IRQn 0 */
  /* USER CODE BEGIN DebugMonitor_IRQn 1 */

  /* USER CODE END DebugMonitor_IRQn 1 */
}

/**
  * @brief This function handles Pendable request for system service.
  */
void PendSV_Handler(void)
{
  /* USER CODE BEGIN PendSV_IRQn 0 */

  /* USER CODE END PendSV_IRQn 0 */
  /* USER CODE BEGIN PendSV_IRQn 1 */

  /* USER CODE END PendSV_IRQn 1 */
}

/**
  * @brief This function handles System tick timer.
  */
void SysTick_Handler(void)
{
  /* USER CODE BEGIN SysTick_IRQn 0 */

  /* USER CODE END SysTick_IRQn 0 */
  HAL_IncTick();
  /* USER CODE BEGIN SysTick_IRQn 1 */

  /* USER CODE END SysTick_IRQn 1 */
}

/******************************************************************************/
/* STM32F1xx Peripheral Interrupt Handlers                                    */
/* Add here the Interrupt Handlers for the used peripherals.                  */
/* For the available peripheral interrupt handler names,                      */
/* please refer to the startup file (startup_stm32f1xx.s).                    */
/******************************************************************************/

/**
  * @brief This function handles EXTI line2 interrupt.
  */
void EXTI2_IRQHandler(void)
{
  /* USER CODE BEGIN EXTI2_IRQn 0 */

  /* USER CODE END EXTI2_IRQn 0 */
  HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_2);
  /* USER CODE BEGIN EXTI2_IRQn 1 */

  /* USER CODE END EXTI2_IRQn 1 */
}

/**
  * @brief This function handles EXTI line3 interrupt.
  */
void EXTI3_IRQHandler(void)
{
  /* USER CODE BEGIN EXTI3_IRQn 0 */

  /* USER CODE END EXTI3_IRQn 0 */
  HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_3);
  /* USER CODE BEGIN EXTI3_IRQn 1 */

  /* USER CODE END EXTI3_IRQn 1 */
}

/**
  * @brief This function handles USART1 global interrupt.
  */
void USART1_IRQHandler(void)
{
  /* USER CODE BEGIN USART1_IRQn 0 */

  /* USER CODE END USART1_IRQn 0 */
  HAL_UART_IRQHandler(&huart1);
  /* USER CODE BEGIN USART1_IRQn 1 */

  /* USER CODE END USART1_IRQn 1 */
}

/**
  * @brief This function handles USART2 global interrupt.
  */
void USART2_IRQHandler(void)
{
  /* USER CODE BEGIN USART2_IRQn 0 */

  /* USER CODE END USART2_IRQn 0 */
  HAL_UART_IRQHandler(&huart2);
  /* USER CODE BEGIN USART2_IRQn 1 */

  /* USER CODE END USART2_IRQn 1 */
}

/**
  * @brief This function handles UART4 global interrupt.
  */
void UART4_IRQHandler(void)
{
  /* USER CODE BEGIN UART4_IRQn 0 */

  /* USER CODE END UART4_IRQn 0 */
  HAL_UART_IRQHandler(&huart4);
  /* USER CODE BEGIN UART4_IRQn 1 */

  /* USER CODE END UART4_IRQn 1 */
}

/**
  * @brief This function handles UART5 global interrupt.
  */
void UART5_IRQHandler(void)
{
  /* USER CODE BEGIN UART5_IRQn 0 */

  /* USER CODE END UART5_IRQn 0 */
  HAL_UART_IRQHandler(&huart5);
  /* USER CODE BEGIN UART5_IRQn 1 */

  /* USER CODE END UART5_IRQn 1 */
}

/**
  * @brief This function handles TIM6 global interrupt.
  */
void TIM6_IRQHandler(void)
{
  /* USER CODE BEGIN TIM6_IRQn 0 */

  /* USER CODE END TIM6_IRQn 0 */
  HAL_TIM_IRQHandler(&htim6);
  /* USER CODE BEGIN TIM6_IRQn 1 */

  /* USER CODE END TIM6_IRQn 1 */
}

/* USER CODE BEGIN 1 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
			uint8_t tem1;
		    if (huart->Instance == USART2)  
    {
				tem1=uartdata;
				IMU_Receive_Data(tem1);
    }
      uint8_t tem2;
      if (huart->Instance == USART1)
      {
				  tem2 = uart1_rxbuff;
					if(MEC_FLAG==0){
            Motor_Receive_Data(tem2);
					}
					else{
						Motor_Read_Call(tem2);
					}
      }
			
			uint8_t tem3;
      if (huart->Instance == UART4)
      {
            tem3 = uart4_rxbuff;
            PI_Receive_Data(tem3);
      }
			uint8_t tem4;
			if(huart->Instance == UART5)//LCD
			{
				  tem4 = uart5_rxbuff;
				  LCD_Receive_Data(tem4);
			}
// 重新启动中断
			HAL_UART_Receive_IT(&huart1, &uart1_rxbuff, 1);
			HAL_UART_Receive_IT(&huart2, &uartdata, 1);
      HAL_UART_Receive_IT(&huart4, &uart4_rxbuff, 1);
			HAL_UART_Receive_IT(&huart5, &uart5_rxbuff, 1);
}  
volatile uint8_t stop_car=0;
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin){
  if(GPIO_Pin == GPIO_PIN_2){
    HAL_NVIC_DisableIRQ(EXTI2_IRQn);
    start_uart=1;
  }
  if(GPIO_Pin == GPIO_PIN_3){
	HAL_NVIC_DisableIRQ(EXTI3_IRQn);
    stop_car=1;
  }
}
volatile uint8_t start_number = 0;
// 定时器中断回调函数，当定时器达到预定时间时触发
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
      // 判断是否为定时器6的中断
      if (htim == (&htim6))
      {
            // 通用计时器的处理逻辑
            if (Counter_Enable == 1)
            {
                  Counter++;                    // 计数递增
                  if (Counter >= Counter_Times) // 如果计数达到目标值
                  {
                        Counter = 0;        // 重置计数
                        Counter_Enable = 0; // 禁用计数
                  }
            }
            else if (Counter_Enable == 0)
            {
                  Counter = 0; // 如果计数器未启用，重置计数器
            }

            // 小车计时器的处理逻辑
            if (Car_Counter_Enable == 1)
            {
                  Car_Counter++;                        // 小车计数递增
                  if (Car_Counter >= Car_Counter_Times) // 如果小车计数达到目标值
                  {
                        Car_Counter = 0;        // 重置小车计数
                        Car_Counter_Enable = 0; // 禁用小车计数器
                  }
            }
            else if (Car_Counter_Enable == 0)
            {
                  Car_Counter = 0; // 如果小车计数器未启用，重置小车计数器
            }
            // 开始按键消抖处理逻辑
            if (start_uart)
            {
                  start_number++;
                  if (start_number == 2)
                  {
                        if (HAL_GPIO_ReadPin(GPIOE, GPIO_PIN_2) == RESET) // 有效
                        {
                              flag1=1;
                        }
                        start_number = 0;
                        start_uart = 0;
                        HAL_NVIC_EnableIRQ(EXTI2_IRQn);
                  }
            }
			 if (stop_car)
            {
                  start_number++;
                  if (start_number == 2)
                  {
                        if (HAL_GPIO_ReadPin(GPIOE, GPIO_PIN_3) == RESET) // 有效
                        {
							  flag1=2;
                        }
                        start_number = 0;
                        stop_car = 0;
                        HAL_NVIC_EnableIRQ(EXTI3_IRQn);
                  }
            }
            if (MEC_FLAG)
            {
                  acceleration_factor += 0.01;
                  if (acceleration_factor > 1.0f)
                  {
                        acceleration_factor = 1.0f;
                  }
            }
            // 每10毫秒计时的处理逻辑
            u10ms++;
            if (u10ms % 10 == 0)
            {
                  motortest = (motortest + 1) % 3;
                  motorflag = 1;
            }
            if (u10ms >= 100) // 每达到100次10毫秒（即1秒）
            {
                  u10ms = 0; // 重置10毫秒计数器
                  if (startcompensate == 1)
                  {
                        Yaw_Compensate += 0.007; // 0.005;  // 增加偏航补偿值
                  }
            }

            Servo_CallBack(); // 调用舵机回调函数，用于控制舵机动作
      }
}
/* USER CODE END 1 */
