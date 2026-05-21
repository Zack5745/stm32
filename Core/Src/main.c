/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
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
#include "tim.h"
#include "usart.h"
#include "gpio.h"
#include "Motor.h"
#include "Servo.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
/* 逐个电机测试参数 - 速度模式 */
#define TEST_SPEED      150     // 目标速度 RPM
#define TEST_ACC        100     // 加速度
#define TEST_RUN_TIME   2000    // 每个电机转动持续时间(ms)
#define TEST_STOP_TIME  1000    // 停止等待时间(ms)

#define POWER_ON_TEST_DISTANCE       ((int32_t)(100 * 132.81f))
#define POWER_ON_TEST_CAR_SPEED      100
#define POWER_ON_TEST_CAR_ACC        100
#define POWER_ON_TEST_ARM_SPEED      400
#define POWER_ON_TEST_ARM_ACC        200
#define POWER_ON_TEST_ARM_UP_PULSE   0
#define POWER_ON_TEST_ARM_DOWN_PULSE 12850
#define POWER_ON_TEST_CAR_TIMEOUT    8000
#define POWER_ON_TEST_ARM_TIMEOUT    8000
#define POWER_ON_TEST_SERVO_TIMEOUT  3000
/* USER CODE END PD */



/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
/* 调试阶段：MOTOR_TEST 置空，不发送任何查询指令干扰电机 */
void MOTOR_TEST(void)
{
  motorflag = 0;
}
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

static uint8_t Wait_Car_Stop(uint32_t timeout_ms)
{
  uint32_t start_tick = HAL_GetTick();

  while (Stop_Flag_Car != 1)
  {
    if ((HAL_GetTick() - start_tick) >= timeout_ms)
    {
      Motor_Stop();
      return 0;
    }
  }

  return 1;
}

static uint8_t Wait_HuaGui_Stop(uint32_t timeout_ms)
{
  uint32_t start_tick = HAL_GetTick();

  while (Stop_Flag_HuaGui != 1)
  {
    if ((HAL_GetTick() - start_tick) >= timeout_ms)
    {
      Motor_Stop();
      return 0;
    }
  }

  return 1;
}

static uint8_t Wait_HuaGui_Servo(HuaGui_Servo_States state, uint32_t timeout_ms)
{
  uint32_t start_tick = HAL_GetTick();

  while (HuaGui_Turn(state) != 1)
  {
    if ((HAL_GetTick() - start_tick) >= timeout_ms)
    {
      return 0;
    }
    HAL_Delay(10);
  }

  return 1;
}

static uint8_t Wait_JiaZhua_Servo(JiaZhua_States state, uint32_t timeout_ms)
{
  uint32_t start_tick = HAL_GetTick();

  while (JiaZhua_Turn(state) != 1)
  {
    if ((HAL_GetTick() - start_tick) >= timeout_ms)
    {
      return 0;
    }
    HAL_Delay(10);
  }

  return 1;
}

static void Power_On_Move_Arm_Test(void)
{
  HAL_Delay(1000);

  Wait_HuaGui_Servo(HuaGui_Init, POWER_ON_TEST_SERVO_TIMEOUT);
  Wait_JiaZhua_Servo(JiaZhua_Open, POWER_ON_TEST_SERVO_TIMEOUT);

  Car_Go_Target(POWER_ON_TEST_DISTANCE, 0, POWER_ON_TEST_CAR_SPEED, POWER_ON_TEST_CAR_ACC);
  Wait_Car_Stop(POWER_ON_TEST_CAR_TIMEOUT);
  Motor_Stop();
  HAL_Delay(500);

  Motor_SetPosition_A(5, POWER_ON_TEST_ARM_UP_PULSE, POWER_ON_TEST_ARM_SPEED, POWER_ON_TEST_ARM_ACC);
  Wait_HuaGui_Stop(POWER_ON_TEST_ARM_TIMEOUT);
  HAL_Delay(500);

  Wait_HuaGui_Servo(HuaGui_OUT, POWER_ON_TEST_SERVO_TIMEOUT);
  HAL_Delay(300);

  Wait_JiaZhua_Servo(JiaZhua_Close1, POWER_ON_TEST_SERVO_TIMEOUT);
  HAL_Delay(500);

  Wait_HuaGui_Servo(HuaGui_Init, POWER_ON_TEST_SERVO_TIMEOUT);
  HAL_Delay(300);

  Car_Go_Target(-POWER_ON_TEST_DISTANCE, 0, POWER_ON_TEST_CAR_SPEED, POWER_ON_TEST_CAR_ACC);
  Wait_Car_Stop(POWER_ON_TEST_CAR_TIMEOUT);
  Motor_Stop();
}

/* USER CODE END 0 */
/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_TIM3_Init();
  MX_TIM6_Init();
  MX_UART4_Init();
  MX_UART5_Init();
  MX_USART1_UART_Init();
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */
  Other_Servo_Init();
  //IMU_Init();
  Motor_Init();
  HuaGui_Servo_Init();
  //Move_Init();
  //LCD_Init();
  HAL_TIM_Base_Start_IT(&htim6);
  //PI_Init();
  //HAL_Delay(3000);
  //-Stop_Flag_HuaGui = 1;
  //E2引脚开始 E3急停

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  Power_On_Move_Arm_Test();
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    //MOTOR_TEST();
    //Motor_Test_Proc();


  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */

