/**
  ******************************************************************************
  * @file           : dac.c
  * @brief          : 6-bit DAC functions using PG9-14 on Arduino UNO connector.
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "dac.h"

/* Private typedef -----------------------------------------------------------*/

/* Private define ------------------------------------------------------------*/
#define LOOKUP_SIZE     32
#define DAC_MAX_FREQ_HZ 5000U  // 5 kHz * 32 samples = 160 kHz IRQ rate on 16 MHz clock

#define DAC_6BIT_M  0x3FU
#define DAC_PIN_S   9U
#define DAC_RESET_S 16U

/* Private macro -------------------------------------------------------------*/

/* Private variables ---------------------------------------------------------*/
static const uint8_t gSineWaveLookup[LOOKUP_SIZE] = {32, 38, 44, 49, 54, 58, 61, 62, 63, 62, 61,
                                                     58, 54, 49, 44, 38, 32, 25, 19, 14, 9,  5,
                                                     2,  1,  0,  1,  2,  5,  9,  14, 19, 25};
static const uint8_t gSquareWaveLookup[LOOKUP_SIZE] = {63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63,
                                                       63, 63, 63, 63, 63, 0,  0,  0,  0,  0,  0,
                                                       0,  0,  0,  0,  0,  0,  0,  0,  0,  0};
static const uint8_t gTriangleWaveLookup[LOOKUP_SIZE] = {0,  4,  8,  12, 16, 20, 24, 28, 32, 36, 40,
                                                         44, 48, 52, 56, 60, 63, 60, 56, 52, 48, 44,
                                                         40, 36, 32, 28, 24, 20, 16, 12, 8,  4};
static const uint8_t *gActiveLookup = NULL;                                                         
static uint8_t gLookupIdx = 0U;

/* Private function prototypes -----------------------------------------------*/

/* External variables --------------------------------------------------------*/

/* External functions --------------------------------------------------------*/
/**
  * @brief Start DAC 6-bit signal generation to PG9-14
  * @param htim TIM handle
  * @param Waveform Waveform type (sine|square|triangle)
  * @param FreqHz DAC signal frequency in Hertz
  * @param PeriodMs DAC signal duration in milliseconds
  * @retval DAC status of signal generation
  */
DACStatusTypeDef DAC_StartSignal(TIM_HandleTypeDef *htim, DACWaveformTypeDef Waveform,
                                 uint32_t FreqHz, uint32_t PeriodMs)
{
  if (htim == NULL)
  {
    return DAC_ERR_TIM_NULL;
  }
  if (FreqHz == 0U)
  {
    return DAC_ERR_FREQ_ZERO;
  }
  if (FreqHz > DAC_MAX_FREQ_HZ)
  {
    return DAC_ERR_FREQ_TOO_HIGH;
  }
  if (PeriodMs == 0U)
  {
    return DAC_ERR_PERIOD_ZERO;
  }
  uint32_t sample_rate_hz = FreqHz * LOOKUP_SIZE;
  uint32_t clock_hz = HAL_RCC_GetHCLKFreq();
  uint32_t total_ticks = clock_hz / sample_rate_hz;
  if (total_ticks == 0U)  // protect from underflow if 0 - 1
  {
    return DAC_ERR_FREQ_TOO_HIGH;
  }
  uint32_t arr = total_ticks - 1U;
  __HAL_TIM_SET_AUTORELOAD(htim, arr);
  switch (Waveform)
  {
  case DAC_SINE:
    gActiveLookup = gSineWaveLookup;
    break;
  case DAC_SQUARE:
    gActiveLookup = gSquareWaveLookup;
    break;
  case DAC_TRIANGLE:
    gActiveLookup = gTriangleWaveLookup;
    break;
  }
  HAL_TIM_GenerateEvent(htim, TIM_EVENTSOURCE_UPDATE);
  gLookupIdx = 0U;
  if (HAL_TIM_Base_Start_IT(htim) != HAL_OK)
  {
    gActiveLookup = NULL;
    return DAC_ERR_IT;
  }
  return DAC_OK;
}

/**
  * @brief Stop DAC signal generation and reset PG9-14
  * @param htim TIM handle
  * @retval DAC status
  */
DACStatusTypeDef DAC_StopSignal(TIM_HandleTypeDef *htim)
{
  if (htim == NULL)
  {
    return DAC_ERR_TIM_NULL;
  }
  if (HAL_TIM_Base_Stop_IT(htim) != HAL_OK)
  {
    return DAC_ERR_IT;
  }
  GPIOG->BSRR = ((uint32_t)DAC_6BIT_M) << (DAC_PIN_S + DAC_RESET_S);
  gActiveLookup = NULL;
  gLookupIdx = 0U;
  return DAC_OK;
}

/**
  * @brief TIM5 period elapsed handler, outputs current lookup table value to PG9-14
  * @param htim TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  if ((htim == NULL) || (htim->Instance != TIM5) || (gActiveLookup == NULL))
  {
    return;
  }
  uint32_t reset_m = ((uint32_t)(~gActiveLookup[gLookupIdx] & DAC_6BIT_M))
                     << (DAC_PIN_S + DAC_RESET_S);
  GPIOG->BSRR = ((uint32_t)gActiveLookup[gLookupIdx] << DAC_PIN_S) | reset_m;
  gLookupIdx = (gLookupIdx + 1U) % LOOKUP_SIZE;
}
