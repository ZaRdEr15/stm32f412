/**
  ******************************************************************************
  * @file           : quadspi.c
  * @brief          : QUADSPI functions for 128-Mbit QUAD-SPI Flash memory.
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "quadspi.h"

/* Private typedef -----------------------------------------------------------*/

/* Private define ------------------------------------------------------------*/
// Micron MT25QL128ABA1EW9-0SIT
#define CMD_WRITE_ENABLE    0x06U
#define CMD_READ_STATUS_REG 0x05U
#define CMD_SECTOR_ERASE_4K 0x20U
#define SR1_WIP_MASK        0x01U // Write in progress
#define SR1_WEL_MASK        0x02U // Write enable latch
#define CMD_PAGE_PROGRAM    0x02U
#define CMD_READ            0x03U

#define PWM_SECTOR_ADDR 0x00FFF000U
#define ADC_SECTOR_ADDR 0x00FFE000U
#define DAC_SECTOR_ADDR 0x00FFD000U

/* Private macro -------------------------------------------------------------*/

/* Private variables ---------------------------------------------------------*/

/* Private function prototypes -----------------------------------------------*/

/* Private functions ---------------------------------------------------------*/
/**
  * @brief Enable writing to flash and confirm chip entered write enable state
  * @param hqspi QSPI handle
  * @retval HAL status
  */
static HAL_StatusTypeDef QSPI_WriteEnable(QSPI_HandleTypeDef *hqspi)
{
  QSPI_CommandTypeDef cmd = {0};  // Sets all to 0s
  cmd.InstructionMode = QSPI_INSTRUCTION_1_LINE;
  cmd.Instruction = CMD_WRITE_ENABLE;
  if (HAL_QSPI_Command(hqspi, &cmd, HAL_QSPI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
  {
    return HAL_ERROR;
  }
  QSPI_CommandTypeDef poll_cmd = {0};  // Sets all to 0s
  poll_cmd.InstructionMode = QSPI_INSTRUCTION_1_LINE;
  poll_cmd.Instruction = CMD_READ_STATUS_REG;
  poll_cmd.DataMode = QSPI_DATA_1_LINE;
  poll_cmd.NbData = 1U;
  QSPI_AutoPollingTypeDef cfg = {0};  // Sets all to 0s
  cfg.Match = SR1_WEL_MASK;
  cfg.MatchMode = QSPI_MATCH_MODE_AND;
  cfg.Mask = SR1_WEL_MASK;
  cfg.StatusBytesSize = 1;
  cfg.Interval = 0x10U;
  cfg.AutomaticStop = QSPI_AUTOMATIC_STOP_ENABLE;
  return HAL_QSPI_AutoPolling(hqspi, &poll_cmd, &cfg, 500U);
}

/**
  * @brief Poll flash status register until write-in-progress clears
  * @param hqspi QSPI handle
  * @param TimeoutMs Timeout duration in milliseconds
  * @retval HAL status
  */
static HAL_StatusTypeDef QSPI_WaitWhileBusy(QSPI_HandleTypeDef *hqspi, uint32_t TimeoutMs)
{
  QSPI_CommandTypeDef cmd = {0};  // Sets all to 0s
  cmd.InstructionMode = QSPI_INSTRUCTION_1_LINE;
  cmd.Instruction = CMD_READ_STATUS_REG;
  cmd.DataMode = QSPI_DATA_1_LINE;
  cmd.NbData = 1U;
  QSPI_AutoPollingTypeDef cfg = {0};  // Sets all to 0s
  cfg.Match = 0x00U;
  cfg.MatchMode = QSPI_MATCH_MODE_AND;
  cfg.Mask = SR1_WIP_MASK;
  cfg.StatusBytesSize = 1;
  cfg.Interval = 0x10U;
  cfg.AutomaticStop = QSPI_AUTOMATIC_STOP_ENABLE;
  return HAL_QSPI_AutoPolling(hqspi, &cmd, &cfg, TimeoutMs);
}

/* External variables --------------------------------------------------------*/

/* External functions --------------------------------------------------------*/
/**
  * @brief Read two 4-byte PWM settings stored in flash memory
  * @param hqspi QSPI handle
  * @param FreqHz Contains PWM signal frequency in Hertz
  * @param DutyPct Contains PWM signal duty cycle in percentage (0-100)
  * @retval HAL status
  */
HAL_StatusTypeDef QSPI_Flash_ReadPWMSettings(QSPI_HandleTypeDef *hqspi, uint32_t *FreqHz,
                                             uint32_t *DutyPct)
{
  if ((hqspi == NULL) || (FreqHz == NULL) || (DutyPct == NULL))
  {
    return HAL_ERROR;
  }
  uint8_t raw[8] = {0};  // 2 * 4 byte data, frequency and duty cycle
  QSPI_CommandTypeDef cmd = {0};
  cmd.InstructionMode = QSPI_INSTRUCTION_1_LINE;
  cmd.Instruction = CMD_READ;
  cmd.AddressMode = QSPI_ADDRESS_1_LINE;
  cmd.AddressSize = QSPI_ADDRESS_24_BITS;
  cmd.Address = PWM_SECTOR_ADDR;
  cmd.DataMode = QSPI_DATA_1_LINE;
  cmd.NbData = sizeof(raw);
  if (HAL_QSPI_Command(hqspi, &cmd, HAL_QSPI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
  {
    return HAL_ERROR;
  }
  if (HAL_QSPI_Receive(hqspi, raw, HAL_QSPI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
  {
    return HAL_ERROR;
  }
  *FreqHz = ((uint32_t)raw[0]) | ((uint32_t)raw[1] << 8) | ((uint32_t)raw[2] << 16) |
            ((uint32_t)raw[3] << 24);
  *DutyPct = ((uint32_t)raw[4]) | ((uint32_t)raw[5] << 8) | ((uint32_t)raw[6] << 16) |
             ((uint32_t)raw[7] << 24);
  return HAL_OK;
}

/**
  * @brief Write two 4-byte PWM settings to flash memory
  * @param hqspi QSPI handle
  * @param FreqHz PWM signal frequency in Hertz to be stored
  * @param DutyPct PWM signal duty cycle in percentage (0-100) to be stored
  * @retval HAL status
  */
HAL_StatusTypeDef QSPI_Flash_WritePWMSettings(QSPI_HandleTypeDef *hqspi, uint32_t FreqHz,
                                              uint32_t DutyPct)
{
  if (hqspi == NULL)
  {
    return HAL_ERROR;
  }
  uint8_t raw[8];  // 2 * 4 byte data, frequency and duty cycle
  raw[0] = (uint8_t)(FreqHz & 0xFFU);
  raw[1] = (uint8_t)((FreqHz >> 8) & 0xFFU);
  raw[2] = (uint8_t)((FreqHz >> 16) & 0xFFU);
  raw[3] = (uint8_t)((FreqHz >> 24) & 0xFFU);
  raw[4] = (uint8_t)(DutyPct & 0xFFU);
  raw[5] = (uint8_t)((DutyPct >> 8) & 0xFFU);
  raw[6] = (uint8_t)((DutyPct >> 16) & 0xFFU);
  raw[7] = (uint8_t)((DutyPct >> 24) & 0xFFU);
  if (QSPI_WriteEnable(hqspi) != HAL_OK)
  {
    return HAL_ERROR;
  }
  QSPI_CommandTypeDef erase_cmd = {0};
  erase_cmd.InstructionMode = QSPI_INSTRUCTION_1_LINE;
  erase_cmd.Instruction = CMD_SECTOR_ERASE_4K;
  erase_cmd.AddressMode = QSPI_ADDRESS_1_LINE;
  erase_cmd.AddressSize = QSPI_ADDRESS_24_BITS;
  erase_cmd.Address = PWM_SECTOR_ADDR;
  if (HAL_QSPI_Command(hqspi, &erase_cmd, HAL_QSPI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
  {
    return HAL_ERROR;
  }
  if (QSPI_WaitWhileBusy(hqspi, 2000U) != HAL_OK)
  {
    return HAL_TIMEOUT;
  }
  if (QSPI_WriteEnable(hqspi) != HAL_OK)
  {
    return HAL_ERROR;
  }
  QSPI_CommandTypeDef prog_cmd = {0};
  prog_cmd.InstructionMode = QSPI_INSTRUCTION_1_LINE;
  prog_cmd.Instruction = CMD_PAGE_PROGRAM;
  prog_cmd.AddressMode = QSPI_ADDRESS_1_LINE;
  prog_cmd.AddressSize = QSPI_ADDRESS_24_BITS;
  prog_cmd.Address = PWM_SECTOR_ADDR;
  prog_cmd.DataMode = QSPI_DATA_1_LINE;
  prog_cmd.NbData = sizeof(raw);
  if (HAL_QSPI_Command(hqspi, &prog_cmd, HAL_QSPI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
  {
    return HAL_ERROR;
  }
  if (HAL_QSPI_Transmit(hqspi, raw, HAL_QSPI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
  {
    return HAL_ERROR;
  }
  return QSPI_WaitWhileBusy(hqspi, 500U);
}

/**
  * @brief Read ADC continuous mode state stored in flash memory
  * @param hqspi QSPI handle
  * @param AdcContinuous Output for saved continous state
  * @retval HAL status
  */
HAL_StatusTypeDef QSPI_Flash_ReadADCCont(QSPI_HandleTypeDef *hqspi, bool *AdcContinuous)
{
  if ((hqspi == NULL) || (AdcContinuous == NULL))
  {
    return HAL_ERROR;
  }
  uint8_t raw;
  QSPI_CommandTypeDef cmd = {0};
  cmd.InstructionMode = QSPI_INSTRUCTION_1_LINE;
  cmd.Instruction = CMD_READ;
  cmd.AddressMode = QSPI_ADDRESS_1_LINE;
  cmd.AddressSize = QSPI_ADDRESS_24_BITS;
  cmd.Address = ADC_SECTOR_ADDR;
  cmd.DataMode = QSPI_DATA_1_LINE;
  cmd.NbData = 1U;
  if (HAL_QSPI_Command(hqspi, &cmd, HAL_QSPI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
  {
    return HAL_ERROR;
  }
  if (HAL_QSPI_Receive(hqspi, &raw, HAL_QSPI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
  {
    return HAL_ERROR;
  }
  *AdcContinuous = raw == 0x01U;
  return HAL_OK;
}

/**
  * @brief Write ADC continuous state to flash memory
  * @param hqspi QSPI handle
  * @param AdcContinuous ADC continuous state to be stored
  * @retval HAL status
  */
HAL_StatusTypeDef QSPI_Flash_WriteADCCont(QSPI_HandleTypeDef *hqspi, bool AdcContinuous)
{
  if (hqspi == NULL)
  {
    return HAL_ERROR;
  }
  uint8_t raw = (int)AdcContinuous ? 0x01U : 0x00U;
  if (QSPI_WriteEnable(hqspi) != HAL_OK)
  {
    return HAL_ERROR;
  }
  QSPI_CommandTypeDef erase_cmd = {0};
  erase_cmd.InstructionMode = QSPI_INSTRUCTION_1_LINE;
  erase_cmd.Instruction = CMD_SECTOR_ERASE_4K;
  erase_cmd.AddressMode = QSPI_ADDRESS_1_LINE;
  erase_cmd.AddressSize = QSPI_ADDRESS_24_BITS;
  erase_cmd.Address = ADC_SECTOR_ADDR;
  if (HAL_QSPI_Command(hqspi, &erase_cmd, HAL_QSPI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
  {
    return HAL_ERROR;
  }
  if (QSPI_WaitWhileBusy(hqspi, 2000U) != HAL_OK)
  {
    return HAL_TIMEOUT;
  }
  if (QSPI_WriteEnable(hqspi) != HAL_OK)
  {
    return HAL_ERROR;
  }
  QSPI_CommandTypeDef prog_cmd = {0};
  prog_cmd.InstructionMode = QSPI_INSTRUCTION_1_LINE;
  prog_cmd.Instruction = CMD_PAGE_PROGRAM;
  prog_cmd.AddressMode = QSPI_ADDRESS_1_LINE;
  prog_cmd.AddressSize = QSPI_ADDRESS_24_BITS;
  prog_cmd.Address = ADC_SECTOR_ADDR;
  prog_cmd.DataMode = QSPI_DATA_1_LINE;
  prog_cmd.NbData = 1U;
  if (HAL_QSPI_Command(hqspi, &prog_cmd, HAL_QSPI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
  {
    return HAL_ERROR;
  }
  if (HAL_QSPI_Transmit(hqspi, &raw, HAL_QSPI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
  {
    return HAL_ERROR;
  }
  return QSPI_WaitWhileBusy(hqspi, 500U);
}

/**
  * @brief Read DAC signal generation settings stored in flash memory
  * @param hqspi QSPI handle
  * @param Waveform Output for DAC signal waveform
  * @param FreqHz Output for DAC signal frequency in Hertz
  * @param PeriodMs Output for DAC signal duration in milliseconds
  * @retval HAL status
  */
HAL_StatusTypeDef QSPI_Flash_ReadDACSettings(QSPI_HandleTypeDef *hqspi, uint8_t *Waveform,
                                             uint32_t *FreqHz, uint32_t *PeriodMs)
{
  if ((hqspi == NULL) || (Waveform == NULL) || (FreqHz == NULL) || (PeriodMs == NULL))
  {
    return HAL_ERROR;
  }
  uint8_t raw[9] = {0};
  QSPI_CommandTypeDef cmd = {0};
  cmd.InstructionMode = QSPI_INSTRUCTION_1_LINE;
  cmd.Instruction = CMD_READ;
  cmd.AddressMode = QSPI_ADDRESS_1_LINE;
  cmd.AddressSize = QSPI_ADDRESS_24_BITS;
  cmd.Address = DAC_SECTOR_ADDR;
  cmd.DataMode = QSPI_DATA_1_LINE;
  cmd.NbData = sizeof(raw);
  if (HAL_QSPI_Command(hqspi, &cmd, HAL_QSPI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
  {
    return HAL_ERROR;
  }
  if (HAL_QSPI_Receive(hqspi, raw, HAL_QSPI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
  {
    return HAL_ERROR;
  }
  *Waveform = raw[0];
  *FreqHz = ((uint32_t)raw[1]) | ((uint32_t)raw[2] << 8) | ((uint32_t)raw[3] << 16) |
            ((uint32_t)raw[4] << 24);
  *PeriodMs = ((uint32_t)raw[5]) | ((uint32_t)raw[6] << 8) | ((uint32_t)raw[7] << 16) |
              ((uint32_t)raw[8] << 24);
  return HAL_OK;
}

/**
  * @brief Write DAC signal generation settings to flash memory
  * @param hqspi QSPI handle
  * @param Waveform DAC signal waveform
  * @param FreqHz DAC signal frequency in Hertz
  * @param PeriodMs DAC signal duration in milliseconds
  * @retval HAL status
  */
HAL_StatusTypeDef QSPI_Flash_WriteDACSettings(QSPI_HandleTypeDef *hqspi, uint8_t Waveform,
                                             uint32_t FreqHz, uint32_t PeriodMs)
{
  if (hqspi == NULL)
  {
    return HAL_ERROR;
  }
  uint8_t raw[9]; // 1 + 2 * 4 byte data, waveform, frequency and period
  raw[0] = Waveform;
  raw[1] = (uint8_t)(FreqHz & 0xFFU);
  raw[2] = (uint8_t)((FreqHz >> 8) & 0xFFU);
  raw[3] = (uint8_t)((FreqHz >> 16) & 0xFFU);
  raw[4] = (uint8_t)((FreqHz >> 24) & 0xFFU);
  raw[5] = (uint8_t)(PeriodMs & 0xFFU);
  raw[6] = (uint8_t)((PeriodMs >> 8) & 0xFFU);
  raw[7] = (uint8_t)((PeriodMs >> 16) & 0xFFU);
  raw[8] = (uint8_t)((PeriodMs >> 24) & 0xFFU);
  if (QSPI_WriteEnable(hqspi) != HAL_OK)
  {
    return HAL_ERROR;
  }
  QSPI_CommandTypeDef erase_cmd = {0};
  erase_cmd.InstructionMode = QSPI_INSTRUCTION_1_LINE;
  erase_cmd.Instruction = CMD_SECTOR_ERASE_4K;
  erase_cmd.AddressMode = QSPI_ADDRESS_1_LINE;
  erase_cmd.AddressSize = QSPI_ADDRESS_24_BITS;
  erase_cmd.Address = DAC_SECTOR_ADDR;
  if (HAL_QSPI_Command(hqspi, &erase_cmd, HAL_QSPI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
  {
    return HAL_ERROR;
  }
  if (QSPI_WaitWhileBusy(hqspi, 2000U) != HAL_OK)
  {
    return HAL_TIMEOUT;
  }
  if (QSPI_WriteEnable(hqspi) != HAL_OK)
  {
    return HAL_ERROR;
  }
  QSPI_CommandTypeDef prog_cmd = {0};
  prog_cmd.InstructionMode = QSPI_INSTRUCTION_1_LINE;
  prog_cmd.Instruction = CMD_PAGE_PROGRAM;
  prog_cmd.AddressMode = QSPI_ADDRESS_1_LINE;
  prog_cmd.AddressSize = QSPI_ADDRESS_24_BITS;
  prog_cmd.Address = DAC_SECTOR_ADDR;
  prog_cmd.DataMode = QSPI_DATA_1_LINE;
  prog_cmd.NbData = sizeof(raw);
  if (HAL_QSPI_Command(hqspi, &prog_cmd, HAL_QSPI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
  {
    return HAL_ERROR;
  }
  if (HAL_QSPI_Transmit(hqspi, raw, HAL_QSPI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
  {
    return HAL_ERROR;
  }
  return QSPI_WaitWhileBusy(hqspi, 500U);
}
