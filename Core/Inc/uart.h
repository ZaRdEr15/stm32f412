/**
  ******************************************************************************
  * @file           : uart.h
  * @brief          : This file contains headers of UART functions.
  ******************************************************************************
  */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __UART_H
#define __UART_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f4xx_hal.h"

/* Private includes ----------------------------------------------------------*/
#include <stdbool.h>

/* Exported types ------------------------------------------------------------*/
typedef struct
{
  uint32_t FreqHz;
  uint32_t DutyPct;
  bool IsReset;
} CmdTypeDef;

/* Exported constants --------------------------------------------------------*/

/* Exported macro ------------------------------------------------------------*/

/* Exported functions prototypes ---------------------------------------------*/
HAL_StatusTypeDef UART_Arm_Rcv_Int(UART_HandleTypeDef *huart);
CmdTypeDef UART_Parse_Cmd(void);
void UART_Set_Last_PWM(uint32_t FreqHz, uint32_t DutyPct);

/* Private defines -----------------------------------------------------------*/

#ifdef __cplusplus
}
#endif

#endif /* __UART_H */
