/**
  ******************************************************************************
  * @file           : adc.c
  * @brief          : ADC functions for Temperature Sensor Channel ADC1_IN18.
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "adc.h"

/* Private typedef -----------------------------------------------------------*/

/* Private define ------------------------------------------------------------*/
// Table 78. Temperature sensor characteristics (Datasheet)
#define ADC_MAX_12BIT     4095.0f
#define VDDA_MV           3300.0f
#define TEMP_V25_MV       760.0f
#define TEMP_AVG_SLOPE_MV 2.5f
#define TEMP_REF_CELSIUS  25.0f

/* Private macro -------------------------------------------------------------*/

/* Private variables ---------------------------------------------------------*/

/* Private function prototypes -----------------------------------------------*/

/* External variables --------------------------------------------------------*/

/* External functions --------------------------------------------------------*/
/**
  * @brief Convert raw ADC to relative temperature in Celsius
  * @param hadc ADC handle
  * @param TempCelsius Location for storing temperature in celsius
  * @retval ADC status of reading temperature
  */
ADCStatusTypeDef ADC_ReadTempCelsius(ADC_HandleTypeDef *hadc, float *TempCelsius)
{
  if ((hadc == NULL) || (TempCelsius == NULL))
  {
    return ADC_ERR;
  }
  if (HAL_ADC_Start(hadc) != HAL_OK)
  {
    return ADC_ERR;
  }
  if (HAL_ADC_PollForConversion(hadc, 10U) != HAL_OK)
  {
    HAL_ADC_Stop(hadc);
    return ADC_ERR;
  }
  uint16_t raw_adc = HAL_ADC_GetValue(hadc);
  if (HAL_ADC_Stop(hadc) != HAL_OK)
  {
    return ADC_ERR;
  }
  // 13.9 Reading the temperature (Reference Manual)
  float vsense_mv = ((float)raw_adc * VDDA_MV) / ADC_MAX_12BIT;
  *TempCelsius = ((vsense_mv - TEMP_V25_MV) / TEMP_AVG_SLOPE_MV) + TEMP_REF_CELSIUS;
  return ADC_OK;
}
