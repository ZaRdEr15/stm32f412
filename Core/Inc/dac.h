/**
  ******************************************************************************
  * @file           : dac.h
  * @brief          : This file contains headers of DAC functions.
  ******************************************************************************
  */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __DAC_H
#define __DAC_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f4xx_hal.h"

/* Private includes ----------------------------------------------------------*/

/* Exported types ------------------------------------------------------------*/
typedef enum
{
  DAC_SINE = 0U,
  DAC_SQUARE = 1U,
  DAC_TRIANGLE = 2U,
} DACWaveformTypeDef;

typedef enum
{
  DAC_OK = 0U,
  DAC_ERR_TIM_NULL = 1U,
  DAC_ERR_FREQ_ZERO = 2U,
  DAC_ERR_FREQ_TOO_HIGH = 3U,
  DAC_ERR_IT = 4U,
  DAC_ERR_PERIOD_ZERO = 5U,
} DACStatusTypeDef;

/* Exported constants --------------------------------------------------------*/

/* Exported macro ------------------------------------------------------------*/

/* Exported functions prototypes ---------------------------------------------*/
DACStatusTypeDef DAC_StartSignal(TIM_HandleTypeDef *htim, DACWaveformTypeDef Waveform,
                                 uint32_t FreqHz, uint32_t PeriodMs);
DACStatusTypeDef DAC_StopSignal(TIM_HandleTypeDef *htim);

/* Private defines -----------------------------------------------------------*/

#ifdef __cplusplus
}
#endif

#endif /* __DAC_H */
