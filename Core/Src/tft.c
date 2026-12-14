/**
  ******************************************************************************
  * @file           : tft.c
  * @brief          : 16-bit bus mode FSMC functions for TFT touchscreen color 
                      LCD (240x240).
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "tft.h"

/* Private typedef -----------------------------------------------------------*/

/* Private define ------------------------------------------------------------*/
// In 16-bit bus mode with FMC_A0 (PF0) as command/data select,
// A0 maps to address bit 1
#define TFT_CMD_ADDR  (*(__IO uint16_t *)0x60000000U)  // FSMC Bank 1 base, A0 = 0
#define TFT_DATA_ADDR (*(__IO uint16_t *)0x60000002U)  // A0 = 1 (+0x2U byte offset)

#define TFT_WIDTH  240U
#define TFT_HEIGHT 240U

#define TFT_CMD_SLPOUT 0x11U  // Exit sleep mode and power up
#define TFT_CMD_COLMOD 0x3AU  // Set pixel format
#define TFT_CMD_DISPON 0x29U  // Turn display output on
#define TFT_CMD_CASET  0x2AU  // Set column address range
#define TFT_CMD_RASET  0x2BU  // Set row address range
#define TFT_CMD_RAMWR  0x2CU  // Begin writing pixel data to display GRAM
#define TFT_CMD_INVON  0x21U  // Invert display colors

#define TFT_PIXFMT_16B 0x55U  // 16-bit/pixel RGB565

#define LCD_COLOR_RED   ((uint16_t)0xF800)
#define LCD_COLOR_GREEN ((uint16_t)0x07E0)
#define LCD_COLOR_BLUE  ((uint16_t)0x001F)

#define TFT_STRIP_BUF_SIZE 3840U  // TFT_WIDTH * TFT_STRIP_ROWS
#define TFT_STRIP_ROWS     16U

/* Private macro -------------------------------------------------------------*/

/* Private variables ---------------------------------------------------------*/
// Horizontal strip buffer for JPEG strips
static uint16_t gStripBuf[TFT_STRIP_BUF_SIZE];

/* Private function prototypes -----------------------------------------------*/

/* Private functions ---------------------------------------------------------*/
/**
  * @brief  Write 8-bit command byte to TFT controller
  * @param  Cmd Controller command byte
  * @retval None
  */
static void TFT_WriteCmd8(uint8_t Cmd)
{
  TFT_CMD_ADDR = Cmd;
}

/**
  * @brief  Write 8-bit parameter byte to TFT controller
  * @param  Data Command parameter byte
  * @retval None
  */
static void TFT_WriteData8(uint8_t Data)
{
  TFT_DATA_ADDR = Data;
}

/**
  * @brief  Write 16-bit RGB565 pixel word to TFT controller
  * @param  Data 16-bit RGB565 pixel value
  * @retval None
  */
static void TFT_WriteData16(uint16_t Data)
{
  TFT_DATA_ADDR = Data;
}

/**
  * @brief  Define active GRAM write window and start RAMWR
  * @param  X0 Start column (inclusive, 0..TFT_WIDTH-1)
  * @param  Y0 Start row (inclusive, 0..TFT_HEIGHT-1)
  * @param  X1 End column (inclusive, 0..TFT_WIDTH-1)
  * @param  Y1 End row (inclusive, 0..TFT_HEIGHT-1)
  * @retval None
  */
static void TFT_SetWindow(uint16_t X0, uint16_t Y0, uint16_t X1, uint16_t Y1)
{
  TFT_WriteCmd8(TFT_CMD_CASET);
  TFT_WriteData8((uint8_t)(X0 >> 8U));
  TFT_WriteData8((uint8_t)(X0 & 0xFFU));
  TFT_WriteData8((uint8_t)(X1 >> 8U));
  TFT_WriteData8((uint8_t)(X1 & 0xFFU));
  TFT_WriteCmd8(TFT_CMD_RASET);
  TFT_WriteData8((uint8_t)(Y0 >> 8U));
  TFT_WriteData8((uint8_t)(Y0 & 0xFFU));
  TFT_WriteData8((uint8_t)(Y1 >> 8U));
  TFT_WriteData8((uint8_t)(Y1 & 0xFFU));
  // Subsequent 16-bit data writes stream directly into this window
  TFT_WriteCmd8(TFT_CMD_RAMWR);
}

/**
  * @brief  Fill strip buffer with single RGB565 color
  * @param  Rgb565 16-bit RGB565 fill color
  * @retval None
  */
static void TFT_FillStripBuffer(uint16_t Rgb565)
{
  for (uint32_t i = 0U; i < TFT_STRIP_BUF_SIZE; i++)
  {
    gStripBuf[i] = Rgb565;
  }
}

/* External variables --------------------------------------------------------*/

/* External functions --------------------------------------------------------*/
/**
  * @brief  Initialize backlight, hardware reset pin, and display controller
  * @param  None
  * @retval None
  */
void TFT_Init(void)
{
  // Turn on LCD backlight
  HAL_GPIO_WritePin(GPIOF, GPIO_PIN_5, GPIO_PIN_SET);
  // Hardware reset according to procedure in FRD154BP2901 documentation
  HAL_GPIO_WritePin(GPIOD, GPIO_PIN_11, GPIO_PIN_RESET);
  HAL_Delay(5U);
  HAL_GPIO_WritePin(GPIOD, GPIO_PIN_11, GPIO_PIN_SET);
  HAL_Delay(10U);
  HAL_GPIO_WritePin(GPIOD, GPIO_PIN_11, GPIO_PIN_RESET);
  HAL_Delay(20U);
  HAL_GPIO_WritePin(GPIOD, GPIO_PIN_11, GPIO_PIN_SET);
  HAL_Delay(10U);
  TFT_WriteCmd8(TFT_CMD_SLPOUT);
  HAL_Delay(120U); // Stabilize
  TFT_WriteCmd8(TFT_CMD_COLMOD);
  TFT_WriteData8(TFT_PIXFMT_16B);
  TFT_WriteCmd8(TFT_CMD_DISPON); // Enable image output
  HAL_Delay(20U);
  TFT_WriteCmd8(TFT_CMD_INVON); // Render without inversion
  HAL_Delay(20U);
}

/**
  * @brief  Draw a full-width horizontal RGB565 strip starting at YStart
  * @param  YStart Top row index on the display (0..TFT_HEIGHT-1)
  * @param  Rows Number of horizontal rows to draw
  * @param  Pixels Pointer to RGB565 pixel array (TFT_WIDTH * Rows pixels)
  * @retval None
  */
void TFT_DrawStrip(uint16_t YStart, uint16_t Rows, const uint16_t *Pixels)
{
  if ((Pixels == NULL) || (Rows == 0U) || (YStart >= TFT_HEIGHT))
  {
    return;
  }
  if (((uint32_t)YStart + (uint32_t)Rows) > TFT_HEIGHT)
  {
    Rows = TFT_HEIGHT - YStart;
  }
  const uint16_t y_end = YStart + Rows - 1U;
  const uint32_t pixel_count = (uint32_t)TFT_WIDTH * (uint32_t)Rows;
  TFT_SetWindow(0U, YStart, TFT_WIDTH - 1U, y_end);
  for (uint32_t i = 0U; i < pixel_count; i++)
  {
    TFT_WriteData16(Pixels[i]);
  }
}

/**
  * @brief  Draw test horizontal strips across the screen to verify layout
  * @param  None
  * @retval None
  */
void TFT_TestStrips(void)
{
  TFT_FillStripBuffer(LCD_COLOR_BLUE);
  for (uint32_t i = 0U; i < 15U; i++)
  {
    TFT_DrawStrip(i * TFT_STRIP_ROWS, TFT_STRIP_ROWS, gStripBuf);
  }
  TFT_FillStripBuffer(LCD_COLOR_RED);
  TFT_DrawStrip(40U, TFT_STRIP_ROWS, gStripBuf);
  TFT_FillStripBuffer(LCD_COLOR_GREEN);
  TFT_DrawStrip(145U, TFT_STRIP_ROWS, gStripBuf);
}
