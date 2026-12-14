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

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "pwm.h"
#include "uart.h"
#include "quadspi.h"
#include "adc.h"
#include "dac.h"
#include "tft.h"
#include <stdio.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
typedef struct
{
  uint32_t FreqHz;
  uint32_t DutyPct;
} PWMStateTypeDef;

typedef struct
{
  bool Continuous;
  uint32_t LastPrintTick;
} ADCStateTypeDef;

typedef struct
{
  bool Active;
  bool StoredActive;
  uint32_t StartTick;
  uint8_t Waveform;
  uint32_t FreqHz;
  uint32_t PeriodMs;
} DACStateTypeDef;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define FLASH_EMPTY_U32  0xFFFFFFFFUL
#define FLASH_EMPTY_U8   0xFFU
#define TEMP_MSG_MAX_LEN 40U
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;

QSPI_HandleTypeDef hqspi;

TIM_HandleTypeDef htim2;
TIM_HandleTypeDef htim5;

UART_HandleTypeDef huart2;

SRAM_HandleTypeDef hsram1;

/* USER CODE BEGIN PV */
static PWMStateTypeDef gPWMState = {.FreqHz = FLASH_EMPTY_U32, .DutyPct = FLASH_EMPTY_U32};
static ADCStateTypeDef gADCState = {.Continuous = false, .LastPrintTick = 0U};
static DACStateTypeDef gDACState = {.Active = false,
                                    .StoredActive = false,
                                    .StartTick = 0U,
                                    .Waveform = FLASH_EMPTY_U8,
                                    .FreqHz = FLASH_EMPTY_U32,
                                    .PeriodMs = FLASH_EMPTY_U32};

static const uint32_t kAdcPrintIntervalMs = 2000U;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_TIM2_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_QUADSPI_Init(void);
static void MX_ADC1_Init(void);
static void MX_TIM5_Init(void);
static void MX_FSMC_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
/**
  * @brief Reports if flash write succeeded or not
  * @param Status Flash write status
  * @param OkMsg Message reported if write succeeded
  * @retval None
  */
static void ReportFlashWriteStatus(HAL_StatusTypeDef Status, const char *OkMsg)
{
  if (Status == HAL_OK)
  {
    UART_SendMsg(&huart2, OkMsg);
  }
  else
  {
    UART_SendMsg(&huart2, "ERROR: Flash write failed\r\n");
  }
}

/**
  * @brief Run DAC signal generation and persist settings
  * @param Waveform Waveform type (sine|square|triangle)
  * @param FreqHz DAC signal frequency in Hertz
  * @param PeriodMs DAC signal duration in milliseconds
  * @retval None
  */
static void HandleDACStart(DACWaveformTypeDef Waveform, uint32_t FreqHz, uint32_t PeriodMs)
{
  if (gDACState.Active)
  {
    UART_SendMsg(&huart2, "OK: DAC signal generation already started\r\n");
    return;
  }
  DACStatusTypeDef status = DAC_StartSignal(&htim5, Waveform, FreqHz, PeriodMs);
  if (status != DAC_OK)
  {
    if (status == DAC_ERR_FREQ_ZERO)
    {
      UART_SendMsg(&huart2, "ERROR: DAC frequency can't be 0\r\n");
    }
    else if (status == DAC_ERR_FREQ_TOO_HIGH)
    {
      UART_SendMsg(&huart2, "ERROR: DAC frequency too high\r\n");
    }
    else if (status == DAC_ERR_IT)
    {
      UART_SendMsg(&huart2, "ERROR: DAC failed to start\r\n");
    }
    else if (status == DAC_ERR_PERIOD_ZERO)
    {
      UART_SendMsg(&huart2, "ERROR: DAC period can't be 0\r\n");
    }
    return;
  }
  bool settings_changed = (Waveform != gDACState.Waveform) || (FreqHz != gDACState.FreqHz) ||
                          (PeriodMs != gDACState.PeriodMs);
  gDACState.Active = true;
  gDACState.StartTick = HAL_GetTick();
  gDACState.Waveform = Waveform;
  gDACState.FreqHz = FreqHz;
  gDACState.PeriodMs = PeriodMs;
  if (settings_changed)
  {
    HAL_StatusTypeDef status = QSPI_Flash_WriteDACSettings(&hqspi, Waveform, FreqHz, PeriodMs);
    ReportFlashWriteStatus(status, "OK: DAC signal generation started and setting saved to flash\r\n");
    if (status == HAL_OK)
    {
      gDACState.StoredActive = true;
    }
  }
  else
  {
    UART_SendMsg(&huart2, "OK: DAC signal generation started (unchanged)\r\n");
  }
}

/**
  * @brief Run PWM reset applying previously staged settings
  * @param FreqHz PWM signal frequency in Hertz
  * @param DutyPct PWM signal duty cycle in percentage (0-100)
  * @retval None
  */
static void HandlePWMReset(uint32_t FreqHz, uint32_t DutyPct)
{
  PWMStatusTypeDef status = PWM_Set_Freq_Duty(&htim2, FreqHz, DutyPct);
  if (status != PWM_OK)
  {
    if (status == PWM_ERR_FREQ_ZERO)
    {
      UART_SendMsg(&huart2, "ERROR: PWM frequency can't be 0\r\n");
    }
    else if (status == PWM_ERR_FREQ_TOO_HIGH)
    {
      UART_SendMsg(&huart2, "ERROR: PWM frequency too high\r\n");
    }
    else if (status == PWM_ERR_INVALID_DUTY)
    {
      UART_SendMsg(&huart2, "ERROR: PWM duty cycle incorrect (must be 0..100)\r\n");
    }
    return;
  }
  if ((FreqHz != gPWMState.FreqHz) || (DutyPct != gPWMState.DutyPct))
  {
    HAL_StatusTypeDef status = QSPI_Flash_WritePWMSettings(&hqspi, FreqHz, DutyPct);
    ReportFlashWriteStatus(status, "OK: PWM settings applied and saved to flash\r\n");
    if (status == HAL_OK)
    {
      gPWMState.FreqHz = FreqHz;
      gPWMState.DutyPct = DutyPct;
    }
  }
  else
  {
    UART_SendMsg(&huart2, "OK: PWM settings applied (unchanged)\r\n");
  }
}

/**
  * @brief Start ADC continuous reading
  * @param None
  * @retval None
  */
static void HandleADCStart(void)
{
  if (gADCState.Continuous)
  {
    UART_SendMsg(&huart2, "OK: ADC continuous reading already started\r\n");
    return;
  }
  gADCState.Continuous = true;
  gADCState.LastPrintTick = HAL_GetTick();  // Full interval before first reading
  HAL_StatusTypeDef status = QSPI_Flash_WriteADCCont(&hqspi, gADCState.Continuous);
  ReportFlashWriteStatus(status, "OK: ADC continuous reading started and saved to flash\r\n");
}

/**
  * @brief Stop ADC continuous reading
  * @param None
  * @retval None
  */
static void HandleADCStop(void)
{
  if (!gADCState.Continuous)
  {
    UART_SendMsg(&huart2, "OK: ADC continuous reading already stopped\r\n");
    return;
  }
  gADCState.Continuous = false;
  HAL_StatusTypeDef status = QSPI_Flash_WriteADCCont(&hqspi, gADCState.Continuous);
  ReportFlashWriteStatus(status, "OK: ADC continuous reading stopped and saved to flash\r\n");
}

/**
  * @brief Stop DAC signal generation
  * @param None
  * @retval None
  */
static void HandleDACStop(void)
{
  if (!gDACState.Active && !gDACState.StoredActive)
  {
    UART_SendMsg(&huart2, "OK: DAC signal generation already stopped\r\n");
    return;
  }
  if (DAC_StopSignal(&htim5) != DAC_OK)
  {
    UART_SendMsg(&huart2, "ERROR: DAC signal failed to stop\r\n");
    return;
  }
  gDACState.Active = false;
  gDACState.Waveform = 0U;
  gDACState.FreqHz = 0U;
  gDACState.PeriodMs = 0U;
  HAL_StatusTypeDef status = QSPI_Flash_WriteDACSettings(&hqspi, 0U, 0U, 0U);
  ReportFlashWriteStatus(status, "OK: DAC signal stopped and saved to flash\r\n");
  if (status == HAL_OK)
  {
    gDACState.StoredActive = false;
  }
}

/**
  * @brief Run the command depending on the operation
  * @param cmd Command to run with parameters and operation type
  * @retval None
  */
static void RunCmdOperation(CmdTypeDef cmd)
{
  switch (cmd.Op)
  {
  case CMD_OP_PWM_SETTING:
    // Last staged settings are saved in UART_Parse_Cmd()
    UART_SendMsg(&huart2, "OK: PWM settings staged\r\n");
    break;
  case CMD_OP_PWM_RESET:
  {
    HandlePWMReset(cmd.FreqHz, cmd.DutyPct);
    break;
  }
  case CMD_OP_ADC_START:
    HandleADCStart();
    break;
  case CMD_OP_ADC_STOP:
    HandleADCStop();
    break;
  case CMD_OP_DAC_SINE_START:
    HandleDACStart(DAC_SINE, cmd.FreqHz, cmd.PeriodMs);
    break;
  case CMD_OP_DAC_SQUARE_START:
    HandleDACStart(DAC_SQUARE, cmd.FreqHz, cmd.PeriodMs);
    break;
  case CMD_OP_DAC_TRIANGLE_START:
    HandleDACStart(DAC_TRIANGLE, cmd.FreqHz, cmd.PeriodMs);
    break;
  case CMD_OP_DAC_STOP:
    HandleDACStop();
    break;
  }
}

/**
  * @brief Check DAC period update and stop signal generation if elapsed
  * @param None
  * @retval None
  */
static void DACUpdatePeriod(void)
{
  if (!gDACState.Active || (gDACState.PeriodMs == 0U))
  {
    return;
  }
  if ((HAL_GetTick() - gDACState.StartTick) >= gDACState.PeriodMs)
  {
    if (DAC_StopSignal(&htim5) != DAC_OK)
    {
      UART_SendMsg(&huart2, "ERROR: DAC signal failed to stop\r\n");
    }
    else
    {
      gDACState.Active = false;
      UART_SendMsg(&huart2, "OK: DAC signal stopped after period elapsed\r\n");
    }
  }
}

/**
  * @brief Run continuous ADC reading depending on the issued command
  * @param None
  * @retval None
  */
static void RunADCContinuous(void)
{
  uint32_t adc_print_tick = HAL_GetTick();
  if (gADCState.Continuous && !UART_InputInProgress() &&
      ((adc_print_tick - gADCState.LastPrintTick) >= kAdcPrintIntervalMs))
  {
    gADCState.LastPrintTick = adc_print_tick;
    float temp_c = 0.0f;
    if (ADC_ReadTempCelsius(&hadc1, &temp_c) == ADC_OK)
    {
      int32_t tenths = (int32_t)(temp_c * 10.0f);
      int32_t whole = tenths / 10;
      int32_t frac = (tenths < 0) ? -(tenths % 10) : tenths % 10;
      char msg[TEMP_MSG_MAX_LEN];
      snprintf(msg, sizeof(msg), "ADC Temp Reading: %ld.%ld deg C\r\n", (long)whole, (long)frac);
      UART_SendMsg(&huart2, msg);
    }
    else
    {
      UART_SendMsg(&huart2, "ERROR: Temperature sensor reading failed\r\n");
    }
  }
}

/**
  * @brief Read NOR flash memory to get last saved settings
  * @param None
  * @retval None
  */
static void ReadFlashMemory(void)
{
  if (QSPI_Flash_ReadPWMSettings(&hqspi, &gPWMState.FreqHz, &gPWMState.DutyPct) != HAL_OK)
  {
    Error_Handler();
  }
  if ((gPWMState.FreqHz == FLASH_EMPTY_U32) || (gPWMState.DutyPct == FLASH_EMPTY_U32) ||
      (gPWMState.FreqHz == 0U) || (gPWMState.DutyPct > 100U))
  {
    gPWMState.FreqHz = kDefaultPWMFreqHz;
    gPWMState.DutyPct = kDefaultPWMDutyPct;
    if (QSPI_Flash_WritePWMSettings(&hqspi, gPWMState.FreqHz, gPWMState.DutyPct) != HAL_OK)
    {
      Error_Handler();
    }
  }
  if (QSPI_Flash_ReadADCCont(&hqspi, &gADCState.Continuous) != HAL_OK)
  {
    Error_Handler();
  }
  if (QSPI_Flash_ReadDACSettings(&hqspi, &gDACState.Waveform, &gDACState.FreqHz, &gDACState.PeriodMs) != HAL_OK)
  {
    Error_Handler();
  }
  if ((gDACState.Waveform == FLASH_EMPTY_U8) || (gDACState.FreqHz == FLASH_EMPTY_U32) ||
      (gDACState.PeriodMs == FLASH_EMPTY_U32))
  {
    gDACState.Waveform = 0U;
    gDACState.FreqHz = 0U;
    gDACState.PeriodMs = 0U;
  }
  gDACState.Active = (gDACState.FreqHz > 0U) ? true : false;
  gDACState.StoredActive = gDACState.Active;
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
  MX_TIM2_Init();
  MX_USART2_UART_Init();
  MX_QUADSPI_Init();
  MX_ADC1_Init();
  MX_TIM5_Init();
  MX_FSMC_Init();
  /* USER CODE BEGIN 2 */
  ReadFlashMemory();
  UART_Set_Last_PWM(gPWMState.FreqHz, gPWMState.DutyPct);
  if (PWM_Set_Freq_Duty(&htim2, gPWMState.FreqHz, gPWMState.DutyPct) != PWM_OK)
  {
    Error_Handler();
  }
  if (PWM_Start(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  if (UART_Arm_Rcv_Int(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  if (gDACState.Active)
  {
    if (DAC_StartSignal(&htim5, gDACState.Waveform, gDACState.FreqHz, gDACState.PeriodMs) != DAC_OK)
    {
      Error_Handler();
    }
    gDACState.StartTick = HAL_GetTick();
    UART_SendMsg(&huart2, "OK: DAC signal generation started from saved settings in flash\r\n");
  }
  TFT_Init();
  TFT_TestStrips();
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    CmdTypeDef cmd = {0};
    switch (UART_Parse_Cmd(&cmd))
    {
    case CMD_NO_DATA:
      break;  // Wait for data
    case CMD_OK:
      RunCmdOperation(cmd);
      break;
    case CMD_ERR_OVERFLOW:
      UART_SendMsg(&huart2, "ERROR: Overflow\r\n");
      break;
    case CMD_ERR_INVALID:
      UART_SendMsg(&huart2, "ERROR: Invalid command\r\n");
      break;
    }
    RunADCContinuous();
    DACUpdatePeriod();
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
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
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
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV2;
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
  sConfig.Channel = ADC_CHANNEL_TEMPSENSOR;
  sConfig.Rank = 1;
  sConfig.SamplingTime = ADC_SAMPLETIME_480CYCLES;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

}

/**
  * @brief QUADSPI Initialization Function
  * @param None
  * @retval None
  */
static void MX_QUADSPI_Init(void)
{

  /* USER CODE BEGIN QUADSPI_Init 0 */

  /* USER CODE END QUADSPI_Init 0 */

  /* USER CODE BEGIN QUADSPI_Init 1 */

  /* USER CODE END QUADSPI_Init 1 */
  /* QUADSPI parameter configuration*/
  hqspi.Instance = QUADSPI;
  hqspi.Init.ClockPrescaler = 0;
  hqspi.Init.FifoThreshold = 4;
  hqspi.Init.SampleShifting = QSPI_SAMPLE_SHIFTING_NONE;
  hqspi.Init.FlashSize = 23;
  hqspi.Init.ChipSelectHighTime = QSPI_CS_HIGH_TIME_2_CYCLE;
  hqspi.Init.ClockMode = QSPI_CLOCK_MODE_0;
  hqspi.Init.FlashID = QSPI_FLASH_ID_1;
  hqspi.Init.DualFlash = QSPI_DUALFLASH_DISABLE;
  if (HAL_QSPI_Init(&hqspi) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN QUADSPI_Init 2 */

  /* USER CODE END QUADSPI_Init 2 */

}

/**
  * @brief TIM2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM2_Init(void)
{

  /* USER CODE BEGIN TIM2_Init 0 */

  /* USER CODE END TIM2_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};

  /* USER CODE BEGIN TIM2_Init 1 */

  /* USER CODE END TIM2_Init 1 */
  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 0;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 0;
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
  if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim2, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htim2, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM2_Init 2 */

  /* USER CODE END TIM2_Init 2 */
  HAL_TIM_MspPostInit(&htim2);

}

/**
  * @brief TIM5 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM5_Init(void)
{

  /* USER CODE BEGIN TIM5_Init 0 */

  /* USER CODE END TIM5_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM5_Init 1 */

  /* USER CODE END TIM5_Init 1 */
  htim5.Instance = TIM5;
  htim5.Init.Prescaler = 0;
  htim5.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim5.Init.Period = 0;
  htim5.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim5.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
  if (HAL_TIM_Base_Init(&htim5) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim5, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim5, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM5_Init 2 */

  /* USER CODE END TIM5_Init 2 */

}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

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
  __HAL_RCC_GPIOF_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOE_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOG_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOF, GPIO_PIN_5, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOD, GPIO_PIN_11, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOG, GPIO_PIN_9|GPIO_PIN_10|GPIO_PIN_11|GPIO_PIN_12
                          |GPIO_PIN_13|GPIO_PIN_14, GPIO_PIN_RESET);

  /*Configure GPIO pin : PF5 */
  GPIO_InitStruct.Pin = GPIO_PIN_5;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOF, &GPIO_InitStruct);

  /*Configure GPIO pin : PD11 */
  GPIO_InitStruct.Pin = GPIO_PIN_11;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

  /*Configure GPIO pins : PG9 PG10 PG11 PG12
                           PG13 PG14 */
  GPIO_InitStruct.Pin = GPIO_PIN_9|GPIO_PIN_10|GPIO_PIN_11|GPIO_PIN_12
                          |GPIO_PIN_13|GPIO_PIN_14;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOG, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* FSMC initialization function */
static void MX_FSMC_Init(void)
{

  /* USER CODE BEGIN FSMC_Init 0 */

  /* USER CODE END FSMC_Init 0 */

  FSMC_NORSRAM_TimingTypeDef Timing = {0};

  /* USER CODE BEGIN FSMC_Init 1 */

  /* USER CODE END FSMC_Init 1 */

  /** Perform the SRAM1 memory initialization sequence
  */
  hsram1.Instance = FSMC_NORSRAM_DEVICE;
  hsram1.Extended = FSMC_NORSRAM_EXTENDED_DEVICE;
  /* hsram1.Init */
  hsram1.Init.NSBank = FSMC_NORSRAM_BANK1;
  hsram1.Init.DataAddressMux = FSMC_DATA_ADDRESS_MUX_DISABLE;
  hsram1.Init.MemoryType = FSMC_MEMORY_TYPE_SRAM;
  hsram1.Init.MemoryDataWidth = FSMC_NORSRAM_MEM_BUS_WIDTH_16;
  hsram1.Init.BurstAccessMode = FSMC_BURST_ACCESS_MODE_DISABLE;
  hsram1.Init.WaitSignalPolarity = FSMC_WAIT_SIGNAL_POLARITY_LOW;
  hsram1.Init.WaitSignalActive = FSMC_WAIT_TIMING_BEFORE_WS;
  hsram1.Init.WriteOperation = FSMC_WRITE_OPERATION_ENABLE;
  hsram1.Init.WaitSignal = FSMC_WAIT_SIGNAL_DISABLE;
  hsram1.Init.ExtendedMode = FSMC_EXTENDED_MODE_DISABLE;
  hsram1.Init.AsynchronousWait = FSMC_ASYNCHRONOUS_WAIT_DISABLE;
  hsram1.Init.WriteBurst = FSMC_WRITE_BURST_DISABLE;
  hsram1.Init.ContinuousClock = FSMC_CONTINUOUS_CLOCK_SYNC_ONLY;
  hsram1.Init.WriteFifo = FSMC_WRITE_FIFO_ENABLE;
  hsram1.Init.PageSize = FSMC_PAGE_SIZE_NONE;
  /* Timing */
  Timing.AddressSetupTime = 1;
  Timing.AddressHoldTime = 15;
  Timing.DataSetupTime = 3;
  Timing.BusTurnAroundDuration = 1;
  Timing.CLKDivision = 16;
  Timing.DataLatency = 17;
  Timing.AccessMode = FSMC_ACCESS_MODE_A;
  /* ExtTiming */

  if (HAL_SRAM_Init(&hsram1, &Timing, NULL) != HAL_OK)
  {
    Error_Handler( );
  }

  /* USER CODE BEGIN FSMC_Init 2 */

  /* USER CODE END FSMC_Init 2 */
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
