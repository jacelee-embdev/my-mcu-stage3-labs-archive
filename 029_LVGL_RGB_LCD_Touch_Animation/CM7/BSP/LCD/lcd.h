/*******************************************************************************
 * Project licensing is documented in the root LICENSE file.
 * Original board example attribution: Waiken-Smart.
 *
 * @file lcd.h
 *
 * @par dependencies
 * - stdint.h
 * - lcd_ltdc.h
 *
 * @author Unknown
 *
 * @par Organized by
 * Jace | Development Dept. | JesMicro
 *
 * @brief Declares the RGB LCD application interface.
 *
 * Processing flow:
 *
 * Initialize the display before issuing draw or fill requests.
 * Select colors from the palette for the configured pixel format.
 *
 * @version v1.0 2026-12-14
 *
 * @note 1 tab == 4 spaces!
 *
 ******************************************************************************/

#ifndef __LCD_H__
#define __LCD_H__

/********************************** Includes **********************************/

#include <stdint.h>                       /* C standard library               */

#include "lcd_ltdc.h"                     /* User modules                     */

/********************************** Includes **********************************/

/********************************** Defines ***********************************/

#define LCD_PWREN_GPIO_PORT GPIOI         /* Panel power port.                */
#define LCD_PWREN_GPIO_PIN  GPIO_PIN_11   /* Panel power pin.                 */
#define LCD_PWREN_GPIO_CLK_ENABLE()                                            \
    do                                                                         \
    {                                                                          \
        __HAL_RCC_GPIOI_CLK_ENABLE();                                          \
    } while (0)

#define LCD_PWREN(enabled)                                                     \
    do                                                                         \
    {                                                                          \
        (enabled) ?                                                            \
            HAL_GPIO_WritePin(LCD_PWREN_GPIO_PORT, LCD_PWREN_GPIO_PIN,         \
                              GPIO_PIN_SET) :                                  \
            HAL_GPIO_WritePin(LCD_PWREN_GPIO_PORT, LCD_PWREN_GPIO_PIN,         \
                              GPIO_PIN_RESET);                                 \
    } while (0)

#define LCD_BL(enabled)                                                        \
    do                                                                         \
    {                                                                          \
        (enabled) ?                                                            \
            HAL_GPIO_WritePin(LTDC_BL_GPIO_PORT, LTDC_BL_GPIO_PIN,             \
                              GPIO_PIN_SET) :                                  \
            HAL_GPIO_WritePin(LTDC_BL_GPIO_PORT, LTDC_BL_GPIO_PIN,             \
                              GPIO_PIN_RESET);                                 \
    } while (0)

#define LCD_RST(enabled)                                                       \
    do                                                                         \
    {                                                                          \
        (enabled) ?                                                            \
            HAL_GPIO_WritePin(LTDC_RST_GPIO_PORT, LTDC_RST_GPIO_PIN,           \
                              GPIO_PIN_SET) :                                  \
            HAL_GPIO_WritePin(LTDC_RST_GPIO_PORT, LTDC_RST_GPIO_PIN,           \
                              GPIO_PIN_RESET);                                 \
    } while (0)

#if LTDC_PIXEL_FORMAT == LTDC_PIXEL_FORMAT_RGB565

#define LCD_COLOR_WHITE               (0xFFFFU)       /* White.               */
#define LCD_COLOR_BLACK               (0x0000U)       /* Black.               */
#define LCD_COLOR_RED                 (0xF800U)       /* Red.                 */
#define LCD_COLOR_GREEN               (0x07E0U)       /* Green.               */
#define LCD_COLOR_BLUE                (0x001FU)       /* Blue.                */
#define LCD_COLOR_MAGENTA             (0XF81FU)       /* Magenta.             */
#define LCD_COLOR_YELLOW              (0XFFE0U)       /* Yellow.              */
#define LCD_COLOR_CYAN                (0X07FFU)       /* Cyan.                */

#define LCD_COLOR_BROWN               (0XBC40U)       /* Brown.               */
#define LCD_COLOR_BROWN_RED           (0XFC07U)       /* Brown red.           */
#define LCD_COLOR_GRAY                (0X8430U)       /* Gray.                */
#define LCD_COLOR_DARK_BLUE           (0X01CFU)       /* Dark blue.           */
#define LCD_COLOR_LIGHT_BLUE          (0X7D7CU)       /* Light blue.          */
#define LCD_COLOR_GRAY_BLUE           (0X5458U)       /* Gray blue.           */
#define LCD_COLOR_LIGHT_GREEN         (0X841FU)       /* Light green.         */
#define LCD_COLOR_LIGHT_GRAY          (0XC618U)       /* Light gray.          */
#define LCD_COLOR_LIGHT_GRAY_BLUE     (0XA651U)       /* Light gray blue.     */
#define LCD_COLOR_LIGHT_BRIGHT_BLUE   (0X2B12U)       /* Light bright blue.   */

#elif LTDC_PIXEL_FORMAT == LTDC_PIXFORMAT_RGB888

#define LCD_COLOR_WHITE               (0xFFFFFFU)     /* White.               */
#define LCD_COLOR_BLACK               (0x000000U)     /* Black.               */
#define LCD_COLOR_RED                 (0xFF0000U)     /* Red.                 */
#define LCD_COLOR_GREEN               (0x00FF00U)     /* Green.               */
#define LCD_COLOR_BLUE                (0x0000FFU)     /* Blue.                */
#define LCD_COLOR_MAGENTA             (0XFF00FFU)     /* Magenta.             */
#define LCD_COLOR_YELLOW              (0XFFFF00U)     /* Yellow.              */
#define LCD_COLOR_CYAN                (0X00FFFFU)     /* Cyan.                */

#define LCD_COLOR_BROWN               (0xB88800U)     /* Brown.               */
#define LCD_COLOR_BROWN_RED           (0XF88038U)     /* Brown red.           */
#define LCD_COLOR_GRAY                (0X808480U)     /* Gray.                */
#define LCD_COLOR_DARK_BLUE           (0X003878U)     /* Dark blue.           */
#define LCD_COLOR_LIGHT_BLUE          (0X78ACE0U)     /* Light blue.          */
#define LCD_COLOR_GRAY_BLUE           (0X5088C0U)     /* Gray blue.           */
#define LCD_COLOR_LIGHT_GREEN         (0X8080F8U)     /* Light green.         */
#define LCD_COLOR_LIGHT_GRAY          (0XC0C0C0U)     /* Light gray.          */
#define LCD_COLOR_LIGHT_GRAY_BLUE     (0XA0C888U)     /* Light gray blue.     */
#define LCD_COLOR_LIGHT_BRIGHT_BLUE   (0x286090U)     /* Light bright blue.   */

#elif LTDC_PIXEL_FORMAT == LTDC_PIXFORMAT_ARGB8888

#define LCD_COLOR_WHITE               (0xFFFFFFFFU)   /* White.               */
#define LCD_COLOR_BLACK               (0xFF000000U)   /* Black.               */
#define LCD_COLOR_RED                 (0xFFFF0000U)   /* Red.                 */
#define LCD_COLOR_GREEN               (0xFF00FF00U)   /* Green.               */
#define LCD_COLOR_BLUE                (0xFF0000FFU)   /* Blue.                */
#define LCD_COLOR_MAGENTA             (0XFFFF00FFU)   /* Magenta.             */
#define LCD_COLOR_YELLOW              (0XFFFFFF00U)   /* Yellow.              */
#define LCD_COLOR_CYAN                (0XFF00FFFFU)   /* Cyan.                */

#define LCD_COLOR_BROWN               (0xFFB88800U)   /* Brown.               */
#define LCD_COLOR_BROWN_RED           (0XFFF88038U)   /* Brown red.           */
#define LCD_COLOR_GRAY                (0XFF808480U)   /* Gray.                */
#define LCD_COLOR_DARK_BLUE           (0XFF003878U)   /* Dark blue.           */
#define LCD_COLOR_LIGHT_BLUE          (0XFF78ACE0U)   /* Light blue.          */
#define LCD_COLOR_GRAY_BLUE           (0XFF5088C0U)   /* Gray blue.           */
#define LCD_COLOR_LIGHT_GREEN         (0XFF8080F8U)   /* Light green.         */
#define LCD_COLOR_LIGHT_GRAY          (0XFFC0C0C0U)   /* Light gray.          */
#define LCD_COLOR_LIGHT_GRAY_BLUE     (0XFFA0C888U)   /* Light gray blue.     */
#define LCD_COLOR_LIGHT_BRIGHT_BLUE   (0xFF286090U)   /* Light bright blue.   */

#endif  /* LTDC_PIXEL_FORMAT */

typedef struct lcd_device
{
    uint16_t     width;              /* Logical width.                        */
    uint16_t    height;              /* Logical height.                       */
    uint16_t        id;              /* Panel ID.                             */
    uint8_t  direction;              /* Display orientation.                  */
} lcd_device_t;

/********************************** Defines ***********************************/

/********************************* Declaring **********************************/

extern lcd_device_t g_lcd_device;
extern uint32_t g_lcd_point_color;
extern uint32_t g_lcd_background_color;

/**
 * @brief Power on, identify, and initialize the RGB panel.
 */
void LCD_Init(void);

/**
 * @brief Enable the configured display output.
 */
void LCD_DisplayOn(void);

/**
 * @brief Disable the configured display output.
 */
void LCD_DisplayOff(void);

/**
 * @brief Provide the legacy scan-direction hook.
 * @param[in] direction : Orientation selector.
 * @note The RGB LTDC implementation performs no operation.
 */
void LCD_SetScanDirection(uint8_t direction);

/**
 * @brief Set the orientation and logical dimensions.
 * @param[in] direction : Orientation selector.
 * @note Use 0 for portrait and 1 for landscape.
 */
void LCD_SetDisplayDirection(uint8_t direction);

/**
 * @brief Provide the legacy GRAM write preparation hook.
 * @note The RGB LTDC implementation performs no operation.
 */
void LCD_PrepareGramWrite(void);

/**
 * @brief Provide the legacy cursor hook.
 * @param[in] x : Horizontal coordinate in pixels.
 * @param[in] y : Vertical coordinate in pixels.
 * @note The RGB LTDC implementation performs no cursor operation.
 */
void LCD_SetCursor(uint16_t x, uint16_t y);

/**
 * @brief Convert an RGB565 value to RGB888.
 * @param[in] rgb565 : Source RGB565 value.
 * @return RGB888 color value.
 */
uint32_t LCD_Rgb565ToRgb888(uint16_t rgb565);

/**
 * @brief Read a pixel inside the logical display bounds.
 * @param[in] x : Horizontal coordinate in pixels.
 * @param[in] y : Vertical coordinate in pixels.
 * @return Zero outside the display bounds, otherwise the backend result.
 */
uint32_t LCD_ReadPoint(uint16_t x, uint16_t y);

/**
 * @brief Forward a point draw request to the LTDC backend.
 * @param[in] x     : Horizontal coordinate in pixels.
 * @param[in] y     : Vertical coordinate in pixels.
 * @param[in] color : Color encoded in the current pixel format.
 */
void LCD_DrawPoint(uint16_t x, uint16_t y, uint32_t color);

/**
 * @brief Fill the configured display with a single color.
 * @param[in] color : Color encoded in the current pixel format.
 */
void LCD_Clear(uint32_t color);

/**
 * @brief Fill a circle with horizontal spans.
 * @param[in] x      : Horizontal coordinate in pixels.
 * @param[in] y      : Vertical coordinate in pixels.
 * @param[in] radius : Radius in pixels.
 * @param[in] color  : Color encoded in the current pixel format.
 */
void LCD_FillCircle(uint16_t x, uint16_t y, uint16_t radius, uint32_t color);

/**
 * @brief Draw the outline of a circle.
 * @param[in] center_x : Horizontal coordinate of the center.
 * @param[in] center_y : Vertical coordinate of the center.
 * @param[in] radius   : Radius in pixels.
 * @param[in] color    : Color encoded in the current pixel format.
 */
void LCD_DrawCircle(
    uint16_t                                                           center_x,
    uint16_t                                                           center_y,
    uint8_t                                                              radius,
    uint32_t                                                              color
                                                                              );

/**
 * @brief Draw a horizontal line using a rectangle fill.
 * @param[in] x      : Horizontal coordinate in pixels.
 * @param[in] y      : Vertical coordinate in pixels.
 * @param[in] length : Line length in pixels.
 * @param[in] color  : Color encoded in the current pixel format.
 */
void LCD_DrawHorizontalLine(
    uint16_t                                                                  x,
    uint16_t                                                                  y,
    uint16_t                                                             length,
    uint32_t                                                              color
                                                                              );

/**
 * @brief Provide the legacy window hook.
 * @param[in] start_x : Starting horizontal coordinate.
 * @param[in] start_y : Starting vertical coordinate.
 * @param[in] width   : Width in pixels.
 * @param[in] height  : Height in pixels.
 * @note The RGB LTDC implementation performs no window operation.
 */
void LCD_SetWindow(
    uint16_t                                                            start_x,
    uint16_t                                                            start_y,
    uint16_t                                                              width,
    uint16_t                                                             height
                                                                              );

/**
 * @brief Fill an inclusive rectangle with a single color.
 * @param[in] start_x : Starting horizontal coordinate.
 * @param[in] start_y : Starting vertical coordinate.
 * @param[in] end_x   : Inclusive ending horizontal coordinate.
 * @param[in] end_y   : Inclusive ending vertical coordinate.
 * @param[in] color   : Color encoded in the current pixel format.
 */
void LCD_Fill(
    uint16_t                                                            start_x,
    uint16_t                                                            start_y,
    uint16_t                                                              end_x,
    uint16_t                                                              end_y,
    uint32_t                                                              color
                                                                              );

/**
 * @brief Fill an inclusive rectangle from an RGB565 buffer.
 * @param[in] start_x  : Starting horizontal coordinate.
 * @param[in] start_y  : Starting vertical coordinate.
 * @param[in] end_x    : Inclusive ending horizontal coordinate.
 * @param[in] end_y    : Inclusive ending vertical coordinate.
 * @param[in] p_pixels : Source buffer with one RGB565 value per pixel.
 */
void LCD_FillPixels(
    uint16_t                                                            start_x,
    uint16_t                                                            start_y,
    uint16_t                                                              end_x,
    uint16_t                                                              end_y,
    const uint16_t                                                    *p_pixels
                                                                              );

/**
 * @brief Draw a line between two endpoints.
 * @param[in] x1    : Horizontal coordinate of the first point.
 * @param[in] y1    : Vertical coordinate of the first point.
 * @param[in] x2    : Horizontal coordinate of the second point.
 * @param[in] y2    : Vertical coordinate of the second point.
 * @param[in] color : Color encoded in the current pixel format.
 */
void LCD_DrawLine(
    uint16_t                                                                 x1,
    uint16_t                                                                 y1,
    uint16_t                                                                 x2,
    uint16_t                                                                 y2,
    uint32_t                                                              color
                                                                              );

/**
 * @brief Draw the four edges of a rectangle.
 * @param[in] x1    : Horizontal coordinate of the first point.
 * @param[in] y1    : Vertical coordinate of the first point.
 * @param[in] x2    : Horizontal coordinate of the second point.
 * @param[in] y2    : Vertical coordinate of the second point.
 * @param[in] color : Color encoded in the current pixel format.
 */
void LCD_DrawRectangle(
    uint16_t                                                                 x1,
    uint16_t                                                                 y1,
    uint16_t                                                                 x2,
    uint16_t                                                                 y2,
    uint32_t                                                              color
                                                                              );

/**
 * @brief Draw one printable ASCII character.
 * @param[in] x         : Horizontal coordinate in pixels.
 * @param[in] y         : Vertical coordinate in pixels.
 * @param[in] character : Printable ASCII character from space through tilde.
 * @param[in] size      : Glyph height in pixels (12, 16, 24, or 32).
 * @param[in] mode      : Rendering flags.
 * @param[in] color     : Color encoded in the current pixel format.
 * @note Mode zero draws the background. Other values overlay text.
 */
void LCD_ShowChar(
    uint16_t                                                                  x,
    uint16_t                                                                  y,
    char                                                              character,
    uint8_t                                                                size,
    uint8_t                                                                mode,
    uint32_t                                                              color
                                                                              );

/**
 * @brief Display a decimal number with blank leading positions.
 * @param[in] x      : Horizontal coordinate in pixels.
 * @param[in] y      : Vertical coordinate in pixels.
 * @param[in] number : Decimal value to draw.
 * @param[in] digits : Number of decimal positions to draw.
 * @param[in] size   : Glyph height in pixels (12, 16, 24, or 32).
 * @param[in] color  : Color encoded in the current pixel format.
 */
void LCD_ShowNumber(
    uint16_t                                                                  x,
    uint16_t                                                                  y,
    uint32_t                                                             number,
    uint8_t                                                              digits,
    uint8_t                                                                size,
    uint32_t                                                              color
                                                                              );

/**
 * @brief Display a decimal number with options.
 * @param[in] x      : Horizontal coordinate in pixels.
 * @param[in] y      : Vertical coordinate in pixels.
 * @param[in] number : Decimal value to draw.
 * @param[in] digits : Number of decimal positions to draw.
 * @param[in] size   : Glyph height in pixels (12, 16, 24, or 32).
 * @param[in] mode   : Rendering flags.
 * @param[in] color  : Color encoded in the current pixel format.
 * @note Mode bit 7 selects zero padding. Bit 0 selects overlay rendering.
 */
void LCD_ShowNumberWithOptions(
    uint16_t                                                                  x,
    uint16_t                                                                  y,
    uint32_t                                                             number,
    uint8_t                                                              digits,
    uint8_t                                                                size,
    uint8_t                                                                mode,
    uint32_t                                                              color
                                                                              );

/**
 * @brief Draw printable ASCII text inside a wrapping area.
 * @param[in] x      : Horizontal coordinate in pixels.
 * @param[in] y      : Vertical coordinate in pixels.
 * @param[in] width  : Width in pixels.
 * @param[in] height : Height in pixels.
 * @param[in] size   : Glyph height in pixels (12, 16, 24, or 32).
 * @param[in] p_text : Text ending with a non-printable ASCII byte.
 * @param[in] color  : Color encoded in the current pixel format.
 */
void LCD_ShowString(
    uint16_t                                                                  x,
    uint16_t                                                                  y,
    uint16_t                                                              width,
    uint16_t                                                             height,
    uint8_t                                                                size,
    const char                                                          *p_text,
    uint32_t                                                              color
                                                                              );

/********************************* Declaring **********************************/

#endif  /* __LCD_H__ */
