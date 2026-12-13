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

#define PROG_TIMEOUT         500U
#define ERASE_TIMEOUT        2000U
#define WRITE_ENABLE_TIMEOUT 500U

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
  return HAL_QSPI_AutoPolling(hqspi, &poll_cmd, &cfg, WRITE_ENABLE_TIMEOUT);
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

/**
  * @brief Read QSPI flash memory sector
  * @param hqspi QSPI handle
  * @param Addr Sector address
  * @param Data Pointer to data buffer
  * @param Len Number of data to transfer
  * @retval HAL status
  */
static HAL_StatusTypeDef QSPI_ReadSectorData(QSPI_HandleTypeDef *hqspi, uint32_t Addr,
                                             uint8_t *Data, uint32_t Len)
{
  QSPI_CommandTypeDef cmd = {0};
  cmd.InstructionMode = QSPI_INSTRUCTION_1_LINE;
  cmd.Instruction = CMD_READ;
  cmd.AddressMode = QSPI_ADDRESS_1_LINE;
  cmd.AddressSize = QSPI_ADDRESS_24_BITS;
  cmd.Address = Addr;
  cmd.DataMode = QSPI_DATA_1_LINE;
  cmd.NbData = Len;
  if (HAL_QSPI_Command(hqspi, &cmd, HAL_QSPI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
  {
    return HAL_ERROR;
  }
  return HAL_QSPI_Receive(hqspi, Data, HAL_QSPI_TIMEOUT_DEFAULT_VALUE);
}

/**
  * @brief Erase QSPI sector address and program with data
  * @param hqspi QSPI handle
  * @param Addr Sector address
  * @param Data Pointer to data buffer
  * @param Len Number of data to transfer
  * @retval HAL status
  */
static HAL_StatusTypeDef QSPI_EraseAndProgramSector(QSPI_HandleTypeDef *hqspi, uint32_t Addr,
                                                    uint8_t *Data, uint32_t Len)
{
  if (QSPI_WriteEnable(hqspi) != HAL_OK)
  {
    return HAL_ERROR;
  }
  QSPI_CommandTypeDef erase_cmd = {0};
  erase_cmd.InstructionMode = QSPI_INSTRUCTION_1_LINE;
  erase_cmd.Instruction = CMD_SECTOR_ERASE_4K;
  erase_cmd.AddressMode = QSPI_ADDRESS_1_LINE;
  erase_cmd.AddressSize = QSPI_ADDRESS_24_BITS;
  erase_cmd.Address = Addr;
  if (HAL_QSPI_Command(hqspi, &erase_cmd, HAL_QSPI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
  {
    return HAL_ERROR;
  }
  if (QSPI_WaitWhileBusy(hqspi, ERASE_TIMEOUT) != HAL_OK)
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
  prog_cmd.Address = Addr;
  prog_cmd.DataMode = QSPI_DATA_1_LINE;
  prog_cmd.NbData = Len;
  if (HAL_QSPI_Command(hqspi, &prog_cmd, HAL_QSPI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
  {
    return HAL_ERROR;
  }
  if (HAL_QSPI_Transmit(hqspi, Data, HAL_QSPI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
  {
    return HAL_ERROR;
  }
  return QSPI_WaitWhileBusy(hqspi, PROG_TIMEOUT);
}

/**
  * @brief Pack a 32-bit value into byte buffer
  * @param Data Pointer to byte buffer
  * @param Val 32-bit value to pack into byte buffer
  * @retval None
  */
static void QSPI_PackU32(uint8_t *Data, uint32_t Val)
{
  Data[0] = (uint8_t)(Val & 0xFFU);
  Data[1] = (uint8_t)((Val >> 8) & 0xFFU);
  Data[2] = (uint8_t)((Val >> 16) & 0xFFU);
  Data[3] = (uint8_t)((Val >> 24) & 0xFFU);
}

/**
  * @brief Unpack a byte buffer into 32-bit value
  * @param Data Pointer to byte buffer
  * @retval Unpacked 32-bit value
  */
static uint32_t QSPI_UnpackU32(const uint8_t *Data)
{
  return ((uint32_t)Data[0]) | ((uint32_t)Data[1] << 8) | ((uint32_t)Data[2] << 16) |
         ((uint32_t)Data[3] << 24);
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
  // 2 * 4 byte data, frequency and duty cycle
  uint8_t raw[sizeof(*FreqHz) + sizeof(*DutyPct)] = {0};
  if (QSPI_ReadSectorData(hqspi, PWM_SECTOR_ADDR, raw, sizeof(raw)) != HAL_OK)
  {
    return HAL_ERROR;
  }
  *FreqHz = QSPI_UnpackU32(raw);
  *DutyPct = QSPI_UnpackU32(raw + sizeof(*FreqHz));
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
  uint8_t raw[sizeof(FreqHz) + sizeof(DutyPct)];  // 2 * 4 byte data, frequency and duty cycle
  QSPI_PackU32(raw, FreqHz);
  QSPI_PackU32(raw + sizeof(FreqHz), DutyPct);
  return QSPI_EraseAndProgramSector(hqspi, PWM_SECTOR_ADDR, raw, sizeof(raw));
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
  if (QSPI_ReadSectorData(hqspi, ADC_SECTOR_ADDR, &raw, sizeof(raw)) != HAL_OK)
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
  return QSPI_EraseAndProgramSector(hqspi, ADC_SECTOR_ADDR, &raw, sizeof(raw));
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
  uint8_t raw[sizeof(*Waveform) + sizeof(*FreqHz) + sizeof(*PeriodMs)] = {0};
  if (QSPI_ReadSectorData(hqspi, DAC_SECTOR_ADDR, raw, sizeof(raw)) != HAL_OK)
  {
    return HAL_ERROR;
  }
  *Waveform = raw[0];
  *FreqHz = QSPI_UnpackU32(raw + sizeof(*Waveform));
  *PeriodMs = QSPI_UnpackU32(raw + sizeof(*Waveform) + sizeof(*FreqHz));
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
  // 1 + 2 * 4 byte data, waveform, frequency and period
  uint8_t raw[sizeof(Waveform) + sizeof(FreqHz) + sizeof(PeriodMs)];
  raw[0] = Waveform;
  QSPI_PackU32(raw + sizeof(Waveform), FreqHz);
  QSPI_PackU32(raw + sizeof(Waveform) + sizeof(FreqHz), PeriodMs);
  return QSPI_EraseAndProgramSector(hqspi, DAC_SECTOR_ADDR, raw, sizeof(raw));
}
