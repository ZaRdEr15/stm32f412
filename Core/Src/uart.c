/**
  ******************************************************************************
  * @file           : uart.c
  * @brief          : UART functions for USB-UART.
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "uart.h"
#include <string.h>
#include <stdlib.h>

/* Private typedef -----------------------------------------------------------*/

/* Private define ------------------------------------------------------------*/
#define CMD_MAX_LEN 40U

/* Private macro -------------------------------------------------------------*/

/* Private variables ---------------------------------------------------------*/
static uint8_t gRxByte = 0U;
static char gCmdStr[CMD_MAX_LEN] = {0};
static uint8_t gCmdStrIdx = 0U;
volatile static bool gCmdReady = false;

static const char kPWMCmdStart[] = "PWM ";
static const char kPWMCmdReset[] = "PWM RESET";

static uint32_t gLastFreqHz = 0U;
static uint32_t gLastDutyPct = 0U;

/* Private function prototypes -----------------------------------------------*/

/* External variables --------------------------------------------------------*/

/* External functions --------------------------------------------------------*/
/**
  * @brief Arm USB USART2 1-byte receive interrupt
  * @param huart UART handle
  * @retval HAL status
  */
HAL_StatusTypeDef UART_Arm_Rcv_Int(UART_HandleTypeDef *huart)
{
  if (huart == NULL)
  {
    return HAL_ERROR;
  }
  return HAL_UART_Receive_IT(huart, &gRxByte, 1U);
}

/**
  * @brief Receive complete USB USART2 handler
  * @param huart UART handle
  * @retval None
  */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  if ((huart == NULL) || (huart->Instance != USART2))
  {
    return;
  }
  if (gRxByte == '\r')
  {
    if (!gCmdReady)
    {
      gCmdStr[gCmdStrIdx] = '\0';
      gCmdReady = true;
    }
    gCmdStrIdx = 0U;
    gRxByte = '\n';
  }
  else
  {
    if (gCmdStrIdx < (CMD_MAX_LEN - 1U))
    {
      gCmdStr[gCmdStrIdx++] = gRxByte;
    }
  }
  HAL_UART_Transmit(huart, &gRxByte, 1U, 1U);  // Echo back to serial
  HAL_UART_Receive_IT(huart, &gRxByte, 1U);
}

/**
  * @brief Error USB USART2 handler
  * @param huart UART handle
  * @retval None
  */
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
  if ((huart == NULL) || (huart->Instance != USART2))
  {
    return;
  }
  gCmdStrIdx = 0U;
  HAL_UART_Receive_IT(huart, &gRxByte, 1U);
}

/**
  * @brief Parse the incoming UART command
  * @param None
  * @retval Parsed command struct (zeroed when no line is ready)
  */
CmdTypeDef UART_Parse_Cmd(void)
{
  CmdTypeDef cmd = {0};
  if (!gCmdReady)
  {
    return cmd;
  }
  if (strncmp(gCmdStr, kPWMCmdReset, strlen(kPWMCmdReset)) == 0U)
  {
    cmd.FreqHz = gLastFreqHz;
    cmd.DutyPct = gLastDutyPct;
    cmd.IsReset = true;
  }
  else if (strncmp(gCmdStr, kPWMCmdStart, strlen(kPWMCmdStart)) == 0U)
  {
    char *end1 = NULL;
    char *end2 = NULL;
    gLastFreqHz = strtoul(gCmdStr + strlen(kPWMCmdStart), &end1, 10);
    gLastDutyPct = strtoul(end1, &end2, 10);
  }
  gCmdReady = false;
  return cmd;
}

/**
  * @brief Update last-known PWM settings in the UART module
  * @param FreqHz PWM signal frequency in Hertz
  * @param DutyPct PWM signal duty cycle in percentage (0-100)
  * @retval None
  */
void UART_Set_Last_PWM(uint32_t FreqHz, uint32_t DutyPct)
{
  gLastFreqHz = FreqHz;
  gLastDutyPct = DutyPct;
}
