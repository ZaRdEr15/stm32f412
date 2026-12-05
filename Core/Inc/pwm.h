/**
  ******************************************************************************
  * @file           : pwm.h
  * @brief          : This file contains headers of PWM functions.
  ******************************************************************************
  */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __PWM_H
#define __PWM_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f4xx_hal.h"

/* Private includes ----------------------------------------------------------*/

/* Exported types ------------------------------------------------------------*/
typedef enum
{
  PWM_OK = 0U,
  PWM_ERR_FREQ_ZERO = 1U,
  PWM_ERR_FREQ_TOO_HIGH = 2U,
  PWM_ERR_INVALID_DUTY = 3U,
  PWM_ERR_TIM_NULL = 4U,
} PWMStatusTypeDef;

/* Exported constants --------------------------------------------------------*/
// Default settings for PWM configuration
extern const uint32_t kDefaultPWMFreqHz;
extern const uint32_t kDefaultPWMDutyPct;

/* Exported macro ------------------------------------------------------------*/

/* Exported functions prototypes ---------------------------------------------*/
PWMStatusTypeDef PWM_Set_Freq_Duty(TIM_HandleTypeDef *htim, uint32_t FreqHz, uint32_t DutyPct);
HAL_StatusTypeDef PWM_Start(TIM_HandleTypeDef *htim);

/* Private defines -----------------------------------------------------------*/

#ifdef __cplusplus
}
#endif

#endif /* __PWM_H */
