/**
  ******************************************************************************
  * @file           : quadspi.h
  * @brief          : This file contains headers of QUADSPI functions.
  ******************************************************************************
  */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __QUADSPI_H
#define __QUADSPI_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f4xx_hal.h"

/* Private includes ----------------------------------------------------------*/
#include <stdbool.h>

/* Exported types ------------------------------------------------------------*/

/* Exported constants --------------------------------------------------------*/

/* Exported macro ------------------------------------------------------------*/

/* Exported functions prototypes ---------------------------------------------*/
HAL_StatusTypeDef QSPI_Flash_ReadPWMSettings(QSPI_HandleTypeDef *hqspi, uint32_t *FreqHz,
                                             uint32_t *DutyPct);
HAL_StatusTypeDef QSPI_Flash_WritePWMSettings(QSPI_HandleTypeDef *hqspi, uint32_t FreqHz,
                                              uint32_t DutyPct);
HAL_StatusTypeDef QSPI_Flash_ReadADCCont(QSPI_HandleTypeDef *hqspi, bool *AdcContinuous);
HAL_StatusTypeDef QSPI_Flash_WriteADCCont(QSPI_HandleTypeDef *hqspi, bool AdcContinuous);
HAL_StatusTypeDef QSPI_Flash_ReadDACSettings(QSPI_HandleTypeDef *hqspi, uint8_t *Waveform,
                                             uint32_t *FreqHz, uint32_t *PeriodMs);
HAL_StatusTypeDef QSPI_Flash_WriteDACSettings(QSPI_HandleTypeDef *hqspi, uint8_t Waveform,
                                             uint32_t FreqHz, uint32_t PeriodMs);

/* Private defines -----------------------------------------------------------*/

#ifdef __cplusplus
}
#endif

#endif /* __QUADSPI_H */
