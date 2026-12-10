/**
  ******************************************************************************
  * @file           : adc.h
  * @brief          : This file contains headers of ADC functions.
  ******************************************************************************
  */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __ADC_H
#define __ADC_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f4xx_hal.h"

/* Private includes ----------------------------------------------------------*/

/* Exported types ------------------------------------------------------------*/
typedef enum
{
  ADC_OK = 0U,
  ADC_ERR = 1U,
} ADCStatusTypeDef;

/* Exported constants --------------------------------------------------------*/

/* Exported macro ------------------------------------------------------------*/

/* Exported functions prototypes ---------------------------------------------*/
ADCStatusTypeDef ADC_ReadTempCelsius(ADC_HandleTypeDef *hadc, float *TempCelsius);

/* Private defines -----------------------------------------------------------*/

#ifdef __cplusplus
}
#endif

#endif /* __ADC_H */
