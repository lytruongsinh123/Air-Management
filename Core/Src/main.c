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
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "bmp280.h"
#include "bluetooth.h"
#include "buzzer.h"
#include "ctrl_fan.h"
#include "dustsensor.h"
#include "ens160.h"
#include "app.h"
#include "st7789.h"
#include "mold_detection.h"
#include "fall_detection.h"
#include <string.h>
#include <stdio.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;

I2C_HandleTypeDef hi2c1;
I2C_HandleTypeDef hi2c2;

SPI_HandleTypeDef hspi1;

TIM_HandleTypeDef htim1;

UART_HandleTypeDef huart1;

osThreadId Bmp280TaskHandle;
osThreadId BluetoothTaskHandle;
osThreadId DustTaskHandle;
osThreadId Ens160TaskHandle;
osThreadId FanTaskHandle;
osThreadId LcdTaskHandle;
osThreadId AiTaskHandle;
/* USER CODE BEGIN PV */
BMP280_HandleTypedef bmp;
HC06_HandleTypeDef hc06;
Dust_HandleTypeDef dust;
ENS160_HandleTypeDef ens160;
Fan_HandleTypeDef fan;
static volatile uint16_t g_co2  = VAL_INVALID;
static volatile uint16_t g_dust = VAL_INVALID;

static volatile MoldStatus_t g_mold_risk = MOLD_SAFE;
static volatile float g_mold_prob_danger = 0.0f;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_ADC1_Init(void);
static void MX_I2C1_Init(void);
static void MX_I2C2_Init(void);
static void MX_TIM1_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_SPI1_Init(void);
void Bmp280Task01(void const * argument);
void BluetoothTask02(void const * argument);
void DustTask03(void const * argument);
void Ens160Task04(void const * argument);
void FanTask05(void const * argument);
void LcdTask06(void const * argument);
void AiTask07(void const * argument);

/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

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
  MX_ADC1_Init();
  MX_I2C1_Init();
  MX_I2C2_Init();
  MX_TIM1_Init();
  MX_USART1_UART_Init();
  MX_SPI1_Init();
  /* USER CODE BEGIN 2 */
  BMP280_Init(&bmp, &hi2c1);
  HC06_Init(&hc06, &huart1);
  Dust_Init(&dust, &hadc1);
  ENS160_Init(&ens160, &hi2c2);
  Fan_Init(&fan, &htim1, TIM_CHANNEL_1, &hc06);
  /* USER CODE END 2 */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* definition and creation of Bmp280Task */
  osThreadDef(Bmp280Task, Bmp280Task01, osPriorityNormal, 0, 256);
  Bmp280TaskHandle = osThreadCreate(osThread(Bmp280Task), NULL);

  /* definition and creation of BluetoothTask */
  osThreadDef(BluetoothTask, BluetoothTask02, osPriorityNormal, 0, 1028);
  BluetoothTaskHandle = osThreadCreate(osThread(BluetoothTask), NULL);

  /* definition and creation of DustTask */
  osThreadDef(DustTask, DustTask03, osPriorityAboveNormal, 0, 256);
  DustTaskHandle = osThreadCreate(osThread(DustTask), NULL);

  /* definition and creation of Ens160Task */
  osThreadDef(Ens160Task, Ens160Task04, osPriorityNormal, 0, 256);
  Ens160TaskHandle = osThreadCreate(osThread(Ens160Task), NULL);

  /* definition and creation of FanTask */
  osThreadDef(FanTask, FanTask05, osPriorityHigh, 0, 256);
  FanTaskHandle = osThreadCreate(osThread(FanTask), NULL);

  /* definition and creation of LcdTask */
  osThreadDef(LcdTask, LcdTask06, osPriorityAboveNormal, 0, 128);
  LcdTaskHandle = osThreadCreate(osThread(LcdTask), NULL);

  /* definition and creation of AiTask */
  osThreadDef(AiTask, AiTask07, osPriorityLow, 0, 256);
  AiTaskHandle = osThreadCreate(osThread(AiTask), NULL);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* Start scheduler */
  osKernelStart();

  /* We should never get here as control is now taken by the scheduler */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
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

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 8;
  RCC_OscInitStruct.PLL.PLLN = 100;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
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

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_3) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief ADC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC1_Init(void)
{

  /* USER CODE BEGIN ADC1_Init 0 */

  /* USER CODE END ADC1_Init 0 */

  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC1_Init 1 */

  /* USER CODE END ADC1_Init 1 */

  /** Configure the global features of the ADC (Clock, Resolution, Data Alignment and number of conversion)
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.ScanConvMode = DISABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion = 1;
  hadc1.Init.DMAContinuousRequests = DISABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_0;
  sConfig.Rank = 1;
  sConfig.SamplingTime = ADC_SAMPLETIME_3CYCLES;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.ClockSpeed = 100000;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief I2C2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C2_Init(void)
{

  /* USER CODE BEGIN I2C2_Init 0 */

  /* USER CODE END I2C2_Init 0 */

  /* USER CODE BEGIN I2C2_Init 1 */

  /* USER CODE END I2C2_Init 1 */
  hi2c2.Instance = I2C2;
  hi2c2.Init.ClockSpeed = 100000;
  hi2c2.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c2.Init.OwnAddress1 = 0;
  hi2c2.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c2.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c2.Init.OwnAddress2 = 0;
  hi2c2.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c2.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C2_Init 2 */

  /* USER CODE END I2C2_Init 2 */

}

/**
  * @brief SPI1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI1_Init(void)
{

  /* USER CODE BEGIN SPI1_Init 0 */

  /* USER CODE END SPI1_Init 0 */

  /* USER CODE BEGIN SPI1_Init 1 */

  /* USER CODE END SPI1_Init 1 */
  /* SPI1 parameter configuration*/
  hspi1.Instance = SPI1;
  hspi1.Init.Mode = SPI_MODE_MASTER;
  hspi1.Init.Direction = SPI_DIRECTION_2LINES;
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi1.Init.CLKPolarity = SPI_POLARITY_HIGH;
  hspi1.Init.CLKPhase = SPI_PHASE_2EDGE;
  hspi1.Init.NSS = SPI_NSS_SOFT;
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_8;
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi1.Init.CRCPolynomial = 10;
  if (HAL_SPI_Init(&hspi1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI1_Init 2 */

  /* USER CODE END SPI1_Init 2 */

}

/**
  * @brief TIM1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM1_Init(void)
{

  /* USER CODE BEGIN TIM1_Init 0 */

  /* USER CODE END TIM1_Init 0 */

  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};
  TIM_BreakDeadTimeConfigTypeDef sBreakDeadTimeConfig = {0};

  /* USER CODE BEGIN TIM1_Init 1 */

  /* USER CODE END TIM1_Init 1 */
  htim1.Instance = TIM1;
  htim1.Init.Prescaler = 99;
  htim1.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim1.Init.Period = 999;
  htim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim1.Init.RepetitionCounter = 0;
  htim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_PWM_Init(&htim1) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim1, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCNPolarity = TIM_OCNPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  sConfigOC.OCIdleState = TIM_OCIDLESTATE_RESET;
  sConfigOC.OCNIdleState = TIM_OCNIDLESTATE_RESET;
  if (HAL_TIM_PWM_ConfigChannel(&htim1, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  sBreakDeadTimeConfig.OffStateRunMode = TIM_OSSR_DISABLE;
  sBreakDeadTimeConfig.OffStateIDLEMode = TIM_OSSI_DISABLE;
  sBreakDeadTimeConfig.LockLevel = TIM_LOCKLEVEL_OFF;
  sBreakDeadTimeConfig.DeadTime = 0;
  sBreakDeadTimeConfig.BreakState = TIM_BREAK_DISABLE;
  sBreakDeadTimeConfig.BreakPolarity = TIM_BREAKPOLARITY_HIGH;
  sBreakDeadTimeConfig.AutomaticOutput = TIM_AUTOMATICOUTPUT_DISABLE;
  if (HAL_TIMEx_ConfigBreakDeadTime(&htim1, &sBreakDeadTimeConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM1_Init 2 */

  /* USER CODE END TIM1_Init 2 */
  HAL_TIM_MspPostInit(&htim1);

}

/**
  * @brief USART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 9600;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, DUST_LED_Pin|ST7789_CS_Pin|ST7789_DC_Pin|ST7789_RST_Pin
                          |MANUAL_MODE_Pin|AUTO_MODE_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(BUZZER_OUT_GPIO_Port, BUZZER_OUT_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pins : DUST_LED_Pin ST7789_CS_Pin ST7789_DC_Pin ST7789_RST_Pin
                           MANUAL_MODE_Pin AUTO_MODE_Pin */
  GPIO_InitStruct.Pin = DUST_LED_Pin|ST7789_CS_Pin|ST7789_DC_Pin|ST7789_RST_Pin
                          |MANUAL_MODE_Pin|AUTO_MODE_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : BUZZER_OUT_Pin */
  GPIO_InitStruct.Pin = BUZZER_OUT_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(BUZZER_OUT_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : BUTTON_SET_Pin BUTTON_UP_Pin BUTTON_DWN_Pin FAN_MODE_Pin */
  GPIO_InitStruct.Pin = BUTTON_SET_Pin|BUTTON_UP_Pin|BUTTON_DWN_Pin|FAN_MODE_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/* USER CODE BEGIN Header_Bmp280Task01 */
/**
  * @brief  Function implementing the Bmp280Task thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_Bmp280Task01 */
void Bmp280Task01(void const * argument)
{
  /* USER CODE BEGIN 5 */
  /* Infinite loop */
  for(;;)
  {
	   BMP280_ReadTempRaw(&bmp);
	   BMP280_ReadPressRaw(&bmp);
	   BMP280_ReadTemperature(&bmp);
	   BMP280_ReadPressure(&bmp);
	   osDelay(500);
  }
  /* USER CODE END 5 */
}

/* USER CODE BEGIN Header_BluetoothTask02 */
/**
* @brief Function implementing the BluetoothTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_BluetoothTask02 */
void BluetoothTask02(void const * argument)
{
  /* USER CODE BEGIN BluetoothTask02 */
  /* Infinite loop */
	  char txBuffer[400];
	  for(;;)
	  {

		  double temp     = bmp.temp;
		  double press    = bmp.press;
		  double humidity = ens160.humidity;
		  uint8_t aqi   = ens160.aqi;
		  uint16_t eco2 = ens160.eco2;
//		  double dew_point = g_predicted_dew_point;
//		  MoldRiskLevel risk = g_mold_risk;
//		  const char *risk_str = (risk == MOLD_DANGER)  ? "DANGER" : (risk == MOLD_WARNING) ? "WARNING" : "SAFE";
		  MoldStatus_t risk = g_mold_risk;
		  const char *risk_str;
		  switch (risk) {
		        case MOLD_DANGER:  risk_str = "DANGER"; break;
		        case MOLD_WARNING: risk_str = "WARNING"; break;
		        case MOLD_SAFE:    risk_str = "SAFE"; break;
		        default:           risk_str = "UNKNOWN"; break;
		  }
		  int len = snprintf(txBuffer,
						  sizeof(txBuffer),
						  "\r\nTemp: %.2f C\r\n"
						  "Press: %.2f Pa\r\n"
						  "Humidity: %.2f %%\r\n"
						  "AQI: %u\r\n"
						  "eCO2: %u ppm\r\n"
						  "Mold Risk: %s (Prob: %.1f%%)\r\n"
						  "--------------------\r\n",
						  temp,
						  press,
						  humidity,
						  (unsigned int)aqi,
						  (unsigned int)eco2,
						  risk_str,
						  g_mold_prob_danger);

		  if (len > 0 && len < (int)sizeof(txBuffer))
		  {
		       HAL_UART_Transmit(&huart1,(uint8_t *)txBuffer,(uint16_t)len,1000);
		  }
		  osDelay(1000);
	  }
  /* USER CODE END BluetoothTask02 */
}

/* USER CODE BEGIN Header_DustTask03 */
/**
* @brief Function implementing the DustTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_DustTask03 */
void DustTask03(void const * argument)
{
  /* USER CODE BEGIN DustTask03 */
  /* Infinite loop */
	  for(;;)
	  {
		  Dust_Sampling(&dust);
		  if (Dust_Read(&dust) == 1U)
		  {
			  Fan_AutoControl(&fan, dust.dust_density, (float)App_GetDustThreshold());
			  float d = (float)dust.dust_density;
			  g_dust = (d <= 0.0f) ? 0 : (d >= 9999.0f) ? 9999 : (uint16_t)(d + 0.5f);
		  }
		  osDelay(10);
	  }
  /* USER CODE END DustTask03 */
}

/* USER CODE BEGIN Header_Ens160Task04 */
/**
* @brief Function implementing the Ens160Task thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_Ens160Task04 */
void Ens160Task04(void const * argument)
{
  /* USER CODE BEGIN Ens160Task04 */
  /* Infinite loop */
	  for(;;)
	  {
		  ENS160_Read(&ens160);       // AQI, eCO2, TVOC
		  ENS160_ReadAHT21(&ens160);  // Do am
		  g_co2 = ens160.eco2;
		  osDelay(1000);
	  }
  /* USER CODE END Ens160Task04 */
}

/* USER CODE BEGIN Header_FanTask05 */
/**
* @brief Function implementing the FanTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_FanTask05 */
void FanTask05(void const * argument)
{
  /* USER CODE BEGIN FanTask05 */
  /* Infinite loop */
	  for(;;)
	  {
		  App_ButtonScan();
		  Fan_ButtonProcess(&fan);
		  Fan_ProcessBluetooth(&fan);
		  osDelay(1);
	  }
  /* USER CODE END FanTask05 */
}

/* USER CODE BEGIN Header_LcdTask06 */
/**
* @brief Function implementing the LcdTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_LcdTask06 */
void LcdTask06(void const * argument)
{
  /* USER CODE BEGIN LcdTask06 */
  /* Infinite loop */
	  App_Init();
	  for(;;)
	  {
		    uint32_t now = HAL_GetTick();
		    App_UpdateSensor(g_co2, g_dust);
		    App_Loop();
		    if (App_IsCo2Alarm() && ((now / 300) & 1)) Buzzer_On();
		    else                                       Buzzer_Off();
		    osDelay(5);
	  }
  /* USER CODE END LcdTask06 */
}

/* USER CODE BEGIN Header_AiTask07 */
/**
* @brief Function implementing the AiTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_AiTask07 */
void AiTask07(void const * argument)
{
  /* USER CODE BEGIN AiTask07 */
  /* Infinite loop */
	if (Mold_AI_Init() != 0) {
	      // AI Init Error handling nếu cần
	  }

	  /* Infinite loop */
	  for(;;)
	  {
	      float temp  = (float)bmp.temp;
	      float press = (float)bmp.press / 100.0f;
	      float hum   = (float)ens160.humidity;
	      if (temp > -40.0f && hum >= 0.0f) {
	          g_mold_risk = Mold_AI_Predict(temp, hum, press);
	          float probs[3] = {0.0f};
	          Mold_AI_GetProbabilities(probs);
	          g_mold_prob_danger = probs[2] * 100.0f;
	      }
	      osDelay(2000);
	  }
  /* USER CODE END AiTask07 */
}

/**
  * @brief  Period elapsed callback in non blocking mode
  * @note   This function is called  when TIM2 interrupt took place, inside
  * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
  * a global variable "uwTick" used as application time base.
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* USER CODE BEGIN Callback 0 */

  /* USER CODE END Callback 0 */
  if (htim->Instance == TIM2)
  {
    HAL_IncTick();
  }
  /* USER CODE BEGIN Callback 1 */

  /* USER CODE END Callback 1 */
}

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
#ifdef USE_FULL_ASSERT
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
