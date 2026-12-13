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
#define STR_LEN(x) (sizeof(x) - 1U)  // Never pass a pointer, e.g. char *

/* Private variables ---------------------------------------------------------*/
static uint8_t gRxByte = 0U;
static char gCmdStr[CMD_MAX_LEN] = {0};
static uint8_t gCmdStrIdx = 0U;
volatile static bool gCmdReady = false;

static const char kPWMCmdStart[] = "PWM ";
static const char kPWMCmdReset[] = "PWM RESET";
static const char kADCCmdStart[] = "ADC START";
static const char kADCCmdStop[] = "ADC STOP";
static const char kDACCmdStart[] = "DAC ";
static const char kDACCmdWaveSine[] = "SINE ";
static const char kDACCmdWaveSquare[] = "SQUARE ";
static const char kDACCmdWaveTriangle[] = "TRIANGLE ";
static const char kDACCmdStop[] = "DAC STOP";

static uint32_t gLastFreqHz = 0U;
static uint32_t gLastDutyPct = 0U;

/* Private function prototypes -----------------------------------------------*/

/* Private functions ---------------------------------------------------------*/
/**
  * @brief Check if only whitespace remains until end of string
  * @param tail Pointer to first character after parsed string
  * @retval true if only whitespace remain before '\0', otherwise false
  */
static bool UART_OnlyTrailingWhitespace(const char *tail)
{
  if (tail == NULL)
  {
    return false;
  }
  while (*tail && isspace((unsigned char)*tail))
  {
    tail++;
  }
  return (*tail == '\0');
}

/**
  * @brief Parse unsigned 32-bit integer from a string
  * @param str Pointer to string to parse
  * @param end Pointer to pointer to unconverted character
  * @param out Pointer to store parsed value
  * @retval Command status
  */
static CmdStatusTypeDef UART_ParseU32(const char *str, char **end, uint32_t *out)
{
  errno = 0;
  while (*str && isspace((unsigned char)*str))
  {
    str++;
  }
  if (*str == '-')
  {
    return CMD_ERR_INVALID;
  }
  uint32_t val = strtoul(str, end, 10);
  if (errno == ERANGE)
  {
    return CMD_ERR_OVERFLOW;
  }
  if (str == *end)
  {
    return CMD_ERR_INVALID;
  }
  *out = val;
  return CMD_OK;
}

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
    HAL_UART_Transmit(huart, &gRxByte, 1U, 1U);  // Echo back to serial, block briefly
    break;
  case '\b':
  case '\x7f':  // DEL ASCII character
    if (gCmdStrIdx > 0U)
    {
      gCmdStrIdx--;
      static const char erase_seq[] = "\b \b";
      // Block briefly
      HAL_UART_Transmit(huart, (uint8_t *)erase_seq, STR_LEN(erase_seq), 1U);
    }
    break;
  default:
    if (gCmdStrIdx < (CMD_MAX_LEN - 1U))
    {
      gCmdStr[gCmdStrIdx++] = gRxByte;
      HAL_UART_Transmit(huart, &gRxByte, 1U, 1U);  // Echo back to serial, block briefly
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
  if (cmd == NULL)
  {
    return CMD_ERR_INVALID;
  }
  if (!gCmdReady)
  {
    return CMD_NO_DATA;
  }
  char cmd_str[CMD_MAX_LEN];
  strncpy(cmd_str, gCmdStr, CMD_MAX_LEN);
  cmd_str[CMD_MAX_LEN - 1U] = '\0';
  gCmdReady = false;
  if (strncmp(cmd_str, kPWMCmdReset, STR_LEN(kPWMCmdReset)) == 0U)
  {
    if (!UART_OnlyTrailingWhitespace(cmd_str + STR_LEN(kPWMCmdReset)))
    {
      return CMD_ERR_INVALID;
    }
    cmd->Op = CMD_OP_PWM_RESET;
    cmd->FreqHz = gLastFreqHz;
    cmd->DutyPct = gLastDutyPct;
    return CMD_OK;
  }
  else if (strncmp(cmd_str, kPWMCmdStart, STR_LEN(kPWMCmdStart)) == 0U)
  {
    char *end1 = NULL;
    char *end2 = NULL;
    const char *p1 = cmd_str + STR_LEN(kPWMCmdStart);
    uint32_t freq_hz;
    CmdStatusTypeDef status = UART_ParseU32(p1, &end1, &freq_hz);
    if (status != CMD_OK)
    {
      return status;
    }
    const char *p2 = end1;
    uint32_t duty_pct;
    status = UART_ParseU32(p2, &end2, &duty_pct);
    if (status != CMD_OK)
    {
      return status;
    }
    if (!UART_OnlyTrailingWhitespace(end2))
    {
      return CMD_ERR_INVALID;
    }
    gLastFreqHz = freq_hz;
    gLastDutyPct = duty_pct;
    cmd->Op = CMD_OP_PWM_SETTING;
    return CMD_OK;
  }
  else if (strncmp(cmd_str, kADCCmdStart, STR_LEN(kADCCmdStart)) == 0U)
  {
    if (!UART_OnlyTrailingWhitespace(cmd_str + STR_LEN(kADCCmdStart)))
    {
      return CMD_ERR_INVALID;
    }
    cmd->Op = CMD_OP_ADC_START;
    return CMD_OK;
  }
  else if (strncmp(cmd_str, kADCCmdStop, STR_LEN(kADCCmdStop)) == 0U)
  {
    if (!UART_OnlyTrailingWhitespace(cmd_str + STR_LEN(kADCCmdStop)))
    {
      return CMD_ERR_INVALID;
    }
    cmd->Op = CMD_OP_ADC_STOP;
    return CMD_OK;
  }
  else if (strncmp(cmd_str, kDACCmdStop, STR_LEN(kDACCmdStop)) == 0U)
  {
    if (!UART_OnlyTrailingWhitespace(cmd_str + STR_LEN(kDACCmdStop)))
    {
      return CMD_ERR_INVALID;
    }
    cmd->Op = CMD_OP_DAC_STOP;
    return CMD_OK;
  }
  else if (strncmp(cmd_str, kDACCmdStart, STR_LEN(kDACCmdStart)) == 0U)
  {
    const char *wave = cmd_str + STR_LEN(kDACCmdStart);
    const char *p1;
    if (strncmp(wave, kDACCmdWaveSine, STR_LEN(kDACCmdWaveSine)) == 0U)
    {
      cmd->Op = CMD_OP_DAC_SINE_START;
      p1 = wave + STR_LEN(kDACCmdWaveSine);
    }
    else if (strncmp(wave, kDACCmdWaveSquare, STR_LEN(kDACCmdWaveSquare)) == 0U)
    {
      cmd->Op = CMD_OP_DAC_SQUARE_START;
      p1 = wave + STR_LEN(kDACCmdWaveSquare);
    }
    else if (strncmp(wave, kDACCmdWaveTriangle, STR_LEN(kDACCmdWaveTriangle)) == 0U)
    {
      cmd->Op = CMD_OP_DAC_TRIANGLE_START;
      p1 = wave + STR_LEN(kDACCmdWaveTriangle);
    }
    else
    {
      return CMD_ERR_INVALID;
    }
    char *end1 = NULL;
    char *end2 = NULL;
    uint32_t freq_hz;
    CmdStatusTypeDef status = UART_ParseU32(p1, &end1, &freq_hz);
    if (status != CMD_OK)
    {
      return status;
    }
    const char *p2 = end1;
    uint32_t period_ms;
    status = UART_ParseU32(p2, &end2, &period_ms);
    if (status != CMD_OK)
    {
      return status;
    }
    if (!UART_OnlyTrailingWhitespace(end2))
    {
      return CMD_ERR_INVALID;
    }
    cmd->FreqHz = freq_hz;
    cmd->PeriodMs = period_ms;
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

/**
  * @brief Check if command input is currently in progress
  * @param None
  * @retval true if command is being typed currently, otherwise false
  */
bool UART_InputInProgress(void)
{
  return gCmdStrIdx > 0U;
}
