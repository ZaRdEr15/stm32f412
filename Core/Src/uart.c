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
#include <ctype.h>
#include <errno.h>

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
  switch (gRxByte)
  {
  case '\n':
    break;  // Ignore
  case '\r':
    if (!gCmdReady)
    {
      gCmdStr[gCmdStrIdx] = '\0';
      gCmdReady = true;
    }
    gCmdStrIdx = 0U;
    gRxByte = '\n';
    HAL_UART_Transmit(huart, &gRxByte, 1U, 1U);  // Echo back to serial
    break;
  case '\b':
  case '\x7f':  // DEL ASCII character
    if (gCmdStrIdx > 0U)
    {
      gCmdStrIdx--;
      static const char erase_seq[] = "\b \b";
      HAL_UART_Transmit(huart, (uint8_t *)erase_seq, sizeof(erase_seq) - 1U, 1U);
    }
    break;
  default:
    if (gCmdStrIdx < (CMD_MAX_LEN - 1U))
    {
      gCmdStr[gCmdStrIdx++] = gRxByte;
      HAL_UART_Transmit(huart, &gRxByte, 1U, 1U);  // Echo back to serial
    }
    break;
  }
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
  * @param cmd Command struct with parameters
  * @retval Command parse status
  */
CmdStatusTypeDef UART_Parse_Cmd(CmdTypeDef *cmd)
{
  if (!gCmdReady)
  {
    return CMD_NO_DATA;
  }
  gCmdReady = false;
  size_t reset_len = strlen(kPWMCmdReset);
  size_t start_len = strlen(kPWMCmdStart);
  if (strncmp(gCmdStr, kPWMCmdReset, reset_len) == 0U)
  {
    const char *tail = gCmdStr + reset_len;
    while (*tail && isspace((unsigned char)*tail))
    {
      tail++;
    }
    if (*tail != '\0')
    {
      return CMD_ERR_INVALID;
    }
    cmd->Op = CMD_OP_PWM_RESET;
    cmd->FreqHz = gLastFreqHz;
    cmd->DutyPct = gLastDutyPct;
    return CMD_OK;
  }
  else if (strncmp(gCmdStr, kPWMCmdStart, start_len) == 0U)
  {
    char *end1 = NULL;
    char *end2 = NULL;
    errno = 0;
    const char *p1 = gCmdStr + start_len;
    uint32_t freq_hz = strtoul(p1, &end1, 10);
    if (errno == ERANGE)
    {
      return CMD_ERR_OVERFLOW;
    }
    if (p1 == end1)
    {
      return CMD_ERR_INVALID;
    }
    errno = 0;
    const char *p2 = end1;
    uint32_t duty_pct = strtoul(p2, &end2, 10);
    if (errno == ERANGE)
    {
      return CMD_ERR_OVERFLOW;
    }
    if (p2 == end2)
    {
      return CMD_ERR_INVALID;
    }
    const char *tail = end2;
    while (*tail && isspace((unsigned char)*tail))
    {
      tail++;
    }
    if (*tail != '\0')
    {
      return CMD_ERR_INVALID;
    }
    gLastFreqHz = freq_hz;
    gLastDutyPct = duty_pct;
    cmd->Op = CMD_OP_PWM_SETTING;
    return CMD_OK;
  }
  return CMD_ERR_INVALID;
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

/**
  * @brief Display message via UART
  * @param huart UART handle
  * @param msg Message to display via UART
  * @retval None
  */
void UART_SendMsg(UART_HandleTypeDef *huart, const char *msg)
{
  if ((huart == NULL) || (msg == NULL))
  {
    return;
  }
  HAL_UART_Transmit(huart, (uint8_t *)msg, (uint16_t)strlen(msg), 50U);
}
