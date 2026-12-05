/**
  ******************************************************************************
  * @file           : pwm.c
  * @brief          : PWM functions for PA5/LD9.
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "pwm.h"

/* Private typedef -----------------------------------------------------------*/

/* Private define ------------------------------------------------------------*/

/* Private macro -------------------------------------------------------------*/

/* Private variables ---------------------------------------------------------*/

/* Private function prototypes -----------------------------------------------*/

/* External variables --------------------------------------------------------*/
const uint32_t kDefaultPWMFreqHz = 200U;
const uint32_t kDefaultPWMDutyPct = 70U;

/* External functions --------------------------------------------------------*/
/**
  * @brief Sets PWM frequency and duty cycle for TIM2_CH1 (PA5/LD9)
  * @param htim TIM handle
  * @param FreqHz PWM signal frequency in Hertz
  * @param DutyPct PWM signal duty cycle in percentage (0-100)
  * @retval PWM status of the configuration update
  */
PWMStatusTypeDef PWM_Set_Freq_Duty(TIM_HandleTypeDef *htim, uint32_t FreqHz, uint32_t DutyPct)
{
  if (htim == NULL)
  {
    return PWM_ERR_TIM_NULL;
  }
  if (FreqHz == 0U)
  {
    return PWM_ERR_FREQ_ZERO;
  }
  if (DutyPct > 100U)
  {
    return PWM_ERR_INVALID_DUTY;
  }
  uint32_t clock_hz = HAL_RCC_GetHCLKFreq();
  uint32_t total_ticks = clock_hz / FreqHz;
  if (total_ticks == 0U)  // protect from underflow if 0 - 1
  {
    return PWM_ERR_FREQ_TOO_HIGH;
  }
  uint32_t arr = total_ticks - 1U;                   // counter period
  uint32_t compare = (DutyPct * (arr + 1U)) / 100U;  // pulse
  __HAL_TIM_SET_AUTORELOAD(htim, arr);
  htim->Instance->CCR1 = compare;
  HAL_TIM_GenerateEvent(htim, TIM_EVENTSOURCE_UPDATE);
  return PWM_OK;
}

/**
  * @brief Start PWM TIM2_CH1 (PA5/LD9) signal generation
  * @param htim TIM handle
  * @retval HAL status
  */
HAL_StatusTypeDef PWM_Start(TIM_HandleTypeDef *htim)
{
  if (htim == NULL)
  {
    return HAL_ERROR;
  }
  return HAL_TIM_PWM_Start(htim, TIM_CHANNEL_1);
}
