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
typedef enum
{
  CMD_OP_PWM_SETTING = 0U,
  CMD_OP_PWM_RESET = 1U,
  CMD_OP_ADC_START = 2U,
  CMD_OP_ADC_STOP = 3U,
  CMD_OP_DAC_SINE_START = 4U,
  CMD_OP_DAC_SQUARE_START = 5U,
  CMD_OP_DAC_TRIANGLE_START = 6U,
  CMD_OP_DAC_STOP = 7U,
} CmdOperationTypeDef;

typedef struct
{
  CmdOperationTypeDef Op;
  uint32_t FreqHz;
  uint32_t DutyPct;
  uint32_t PeriodMs;
} CmdTypeDef;

typedef enum
{
  CMD_NO_DATA = 0U,
  CMD_OK = 1U,
  CMD_ERR_OVERFLOW = 2U,
  CMD_ERR_INVALID = 3U,
} CmdStatusTypeDef;

/* Exported constants --------------------------------------------------------*/

/* Exported macro ------------------------------------------------------------*/

/* Exported functions prototypes ---------------------------------------------*/
HAL_StatusTypeDef UART_Arm_Rcv_Int(UART_HandleTypeDef *huart);
CmdStatusTypeDef UART_Parse_Cmd(CmdTypeDef *cmd);
void UART_Set_Last_PWM(uint32_t FreqHz, uint32_t DutyPct);
void UART_SendMsg(UART_HandleTypeDef *huart, const char *msg);
bool UART_InputInProgress(void);

/* Private defines -----------------------------------------------------------*/

#ifdef __cplusplus
}
#endif

#endif /* __UART_H */
