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

/* Exported types ------------------------------------------------------------*/

/* Exported constants --------------------------------------------------------*/

/* Exported macro ------------------------------------------------------------*/

/* Exported functions prototypes ---------------------------------------------*/
HAL_StatusTypeDef QSPI_Flash_ReadPWMSettings(QSPI_HandleTypeDef *hqspi, uint32_t *FreqHz,
                                             uint32_t *DutyPct);
HAL_StatusTypeDef QSPI_Flash_WritePWMSettings(QSPI_HandleTypeDef *hqspi, uint32_t FreqHz,
                                              uint32_t DutyPct);

/* Private defines -----------------------------------------------------------*/

#ifdef __cplusplus
}
#endif

#endif /* __QUADSPI_H */
