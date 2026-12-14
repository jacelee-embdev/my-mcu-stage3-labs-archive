/*******************************************************************************
 * Project licensing is documented in the root LICENSE file.
 * Original board example attribution: Waiken-Smart.
 *
 * @file lcd.c
 *
 * @par dependencies
 * - lcd.h
 * - stdio.h
 * - bsp_delay.h
 * - lcd_ltdc.h
 * - lcdfont.h
 *
 * @author Unknown
 *
 * @par Organized by
 * Jace | Development Dept. | JesMicro
 *
 * @brief Implements RGB LCD drawing and text rendering.
 *
 * Processing flow:
 *
 * Initialize panel power, detect the panel, and initialize LTDC.
 * Forward fills to the LTDC backend and rasterize shapes and text.
 *
 * @version v1.0 2026-12-14
 *
 * @note 1 tab == 4 spaces!
 *
 ******************************************************************************/

/********************************** Includes **********************************/

#include "lcd.h"                          /* Module header                    */

#include <stdio.h>                        /* C standard library               */

#include "bsp_delay.h"                    /* User modules                     */
#include "lcd_ltdc.h"
#include "lcdfont.h"

/********************************** Includes **********************************/

/********************************* Declaring **********************************/

uint32_t g_lcd_point_color      = LCD_COLOR_RED;
uint32_t g_lcd_background_color =    0XFFFFFFFF;
lcd_device_t g_lcd_device;

/********************************* Declaring **********************************/

/**************************** Function Definitions ****************************/

/**
 * @brief Run the original empty countdown loop.
 * @note The compiler may optimize the empty loop away.
 */
static inline void LCD_OptDelay(uint32_t iterations)
{
    while (iterations--)
    {
    }
}

/**
 * @brief Provide the legacy GRAM write preparation hook.
 * @note The RGB LTDC implementation performs no operation.
 */
void LCD_PrepareGramWrite(void)
{
}

/**
 * @brief Convert an RGB565 value to RGB888.
 * @return RGB888 color value.
 */
uint32_t LCD_Rgb565ToRgb888(uint16_t rgb565)
{
    uint16_t red    = 0;
    uint16_t green  = 0;
    uint16_t blue   = 0;
    uint32_t rgb888 = 0;

    red = (rgb565 & 0XF800) >> 8;
    green = (rgb565 & 0X07E0) >> 3;
    blue = (rgb565 & 0X001F) << 3;

    rgb888 = (red << 16) | (green << 8) | blue;

    return rgb888;
}

/**
 * @brief Read a pixel inside the logical display bounds.
 * @return Zero outside the display bounds, otherwise the backend result.
 */
uint32_t LCD_ReadPoint(uint16_t x, uint16_t y)
{
    if (x >= g_lcd_device.width || y >= g_lcd_device.height)
    {
        return 0;
    }

    return LTDC_ReadPoint(x, y);
}

/**
 * @brief Enable the configured display output.
 */
void LCD_DisplayOn(void)
{
    if (0 != g_ltdc_device.panel_width)
    {
        LTDC_SetEnabled(1);
    }
}

/**
 * @brief Disable the configured display output.
 */
void LCD_DisplayOff(void)
{
    if (0 != g_ltdc_device.panel_width)
    {
        LTDC_SetEnabled(0);
    }
}

/**
 * @brief Provide the legacy cursor hook.
 * @note The RGB LTDC implementation performs no cursor operation.
 */
void LCD_SetCursor(uint16_t x, uint16_t y)
{
    (void)x;
    (void)y;
}

/**
 * @brief Provide the legacy scan-direction hook.
 * @note The RGB LTDC implementation performs no operation.
 */
void LCD_SetScanDirection(uint8_t direction)
{
    (void)direction;
}

/**
 * @brief Forward a point draw request to the LTDC backend.
 */
void LCD_DrawPoint(uint16_t x, uint16_t y, uint32_t color)
{
    if (0 != g_ltdc_device.panel_width)
    {
        LTDC_DrawPoint(x, y, color);
    }
}

/**
 * @brief Set the orientation and logical dimensions.
 * @note Use 0 for portrait and 1 for landscape.
 */
void LCD_SetDisplayDirection(uint8_t direction)
{
    g_lcd_device.direction = direction;

    if (0 != g_ltdc_device.panel_width)
    {
        LTDC_SetDisplayDirection(direction);
        g_lcd_device.width = g_ltdc_device.width;
        g_lcd_device.height = g_ltdc_device.height;
        return;
    }
}

/**
 * @brief Provide the legacy window hook.
 * @note The RGB LTDC implementation performs no window operation.
 */
void LCD_SetWindow(
    uint16_t                                                            start_x,
    uint16_t                                                            start_y,
    uint16_t                                                              width,
    uint16_t                                                             height
                                                                               )
{
    (void)start_x;
    (void)start_y;
    (void)width;
    (void)height;

    if (0 != g_ltdc_device.panel_width)
    {
        return;
    }
}

/**
 * @brief Power on, identify, and initialize the RGB panel.
 */
void LCD_Init(void)
{
#if !BSP_USE_CUBEMX_LTDC
    GPIO_InitTypeDef gpio_config = {0};

    /* Enable the panel power rail. */
    LCD_PWREN_GPIO_CLK_ENABLE();

    gpio_config.Pin = LCD_PWREN_GPIO_PIN;
    gpio_config.Mode = GPIO_MODE_OUTPUT_PP;
    gpio_config.Pull = GPIO_PULLUP;
    gpio_config.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    HAL_GPIO_Init(LCD_PWREN_GPIO_PORT, &gpio_config);

    LCD_PWREN(1);
    Delay_Ms(100);

    g_lcd_device.id = LTDC_ReadPanelId();

#if LCD_USE_800X1280_PANEL
    g_lcd_device.id = 0X8081;
#endif

    if (0U == g_lcd_device.id)
    {
        printf("LCD ID:0\r\n");
        return;
    }
#endif

    LTDC_Init();
    LCD_SetDisplayDirection(1U);
    printf("LCD ID:%04X\r\n", (unsigned int)g_lcd_device.id);
}

/**
 * @brief Fill the configured display with a single color.
 */
void LCD_Clear(uint32_t color)
{
    if (0 != g_ltdc_device.panel_width)
    {
        LTDC_Clear(color);
    }
}

/**
 * @brief Fill an inclusive rectangle with a single color.
 */
void LCD_Fill(
    uint16_t                                                            start_x,
    uint16_t                                                            start_y,
    uint16_t                                                              end_x,
    uint16_t                                                              end_y,
    uint32_t                                                              color
                                                                               )
{
    if (0 != g_ltdc_device.panel_width)
    {
        LTDC_Fill(start_x, start_y, end_x, end_y, color);
    }
}

/**
 * @brief Fill an inclusive rectangle from an RGB565 buffer.
 */
void LCD_FillPixels(
    uint16_t                                                            start_x,
    uint16_t                                                            start_y,
    uint16_t                                                              end_x,
    uint16_t                                                              end_y,
    const uint16_t                                                    *p_pixels
                                                                               )
{
    if (0 != g_ltdc_device.panel_width)
    {
        LTDC_FillPixels(start_x, start_y, end_x, end_y, p_pixels);
    }
}

/**
 * @brief Draw a line between two endpoints.
 */
void LCD_DrawLine(
    uint16_t                                                                 x1,
    uint16_t                                                                 y1,
    uint16_t                                                                 x2,
    uint16_t                                                                 y2,
    uint32_t                                                              color
                                                                               )
{
    uint16_t step      = 0;
    int      error_x   = 0;
    int      error_y   = 0;
    int      delta_x   = 0;
    int      delta_y   = 0;
    int      distance  = 0;
    int      step_x    = 0;
    int      step_y    = 0;
    int      current_x = 0;
    int      current_y = 0;
    delta_x = x2 - x1;
    delta_y = y2 - y1;
    current_x = x1;
    current_y = y1;

    if (delta_x > 0)
    {
        step_x = 1;
    }
    else if (0 == delta_x)
    {
        step_x = 0;
    }
    else
    {
        step_x = -1;
        delta_x = -delta_x;
    }

    if (delta_y > 0)
    {
        step_y = 1;
    }
    else if (0 == delta_y)
    {
        step_y = 0;
    }
    else
    {
        step_y = -1;
        delta_y = -delta_y;
    }

    if (delta_x > delta_y)
    {
        distance = delta_x;
    }
    else
    {
        distance = delta_y;
    }

    for (step = 0; step <= distance + 1; step++ )
    {
        LCD_DrawPoint(current_x, current_y, color);
        error_x += delta_x;
        error_y += delta_y;

        if (error_x > distance)
        {
            error_x -= distance;
            current_x += step_x;
        }

        if (error_y > distance)
        {
            error_y -= distance;
            current_y += step_y;
        }
    }
}

/**
 * @brief Draw a horizontal line using a rectangle fill.
 */
void LCD_DrawHorizontalLine(
    uint16_t                                                                  x,
    uint16_t                                                                  y,
    uint16_t                                                             length,
    uint32_t                                                              color
                                                                               )
{
    if ((0 == length) || (x > g_lcd_device.width) || (y > g_lcd_device.height))
    {
        return;
    }

    LCD_Fill(x, y, x + length - 1, y, color);
}

/**
 * @brief Draw the four edges of a rectangle.
 */
void LCD_DrawRectangle(
    uint16_t                                                                 x1,
    uint16_t                                                                 y1,
    uint16_t                                                                 x2,
    uint16_t                                                                 y2,
    uint32_t                                                              color
                                                                               )
{
    LCD_DrawLine(x1, y1, x2, y1, color);
    LCD_DrawLine(x1, y1, x1, y2, color);
    LCD_DrawLine(x1, y2, x2, y2, color);
    LCD_DrawLine(x2, y1, x2, y2, color);
}

/**
 * @brief Draw the outline of a circle.
 */
void LCD_DrawCircle(
    uint16_t                                                           center_x,
    uint16_t                                                           center_y,
    uint8_t                                                              radius,
    uint32_t                                                              color
                                                                               )
{
    int offset_x = 0;
    int offset_y = 0;
    int decision = 0;
    offset_x = 0;
    offset_y = radius;
    decision = 3 - (radius << 1);

    while (offset_x <= offset_y)
    {
        LCD_DrawPoint(center_x + offset_x, center_y - offset_y, color);
        LCD_DrawPoint(center_x + offset_y, center_y - offset_x, color);
        LCD_DrawPoint(center_x + offset_y, center_y + offset_x, color);
        LCD_DrawPoint(center_x + offset_x, center_y + offset_y, color);
        LCD_DrawPoint(center_x - offset_x, center_y + offset_y, color);
        LCD_DrawPoint(center_x - offset_y, center_y + offset_x, color);
        LCD_DrawPoint(center_x - offset_x, center_y - offset_y, color);
        LCD_DrawPoint(center_x - offset_y, center_y - offset_x, color);
        offset_x++;

        if (decision < 0)
        {
            decision += 4 * offset_x + 6;
        }
        else
        {
            decision += 10 + 4 * (offset_x - offset_y);
            offset_y--;
        }
    }
}

/**
 * @brief Fill a circle with horizontal spans.
 */
void LCD_FillCircle(uint16_t x, uint16_t y, uint16_t radius, uint32_t color)
{
    uint32_t offset_y       =                                   0;
    uint32_t diagonal_limit = ((uint32_t)radius * 707) / 1000 + 1;
    uint32_t radius_squared = (uint32_t)radius * (uint32_t)radius +
        (uint32_t)radius / 2;
    uint32_t half_width = radius;

    LCD_DrawHorizontalLine(x - radius, y, 2 * radius, color);

    for (offset_y = 1; offset_y <= diagonal_limit; offset_y++)
    {
        if ((offset_y * offset_y + half_width * half_width) > radius_squared)
        {
            if (half_width > diagonal_limit)
            {
                LCD_DrawHorizontalLine(
                    x - offset_y + 1,
                    y + half_width,
                    2 * (offset_y - 1),
                    color);
                LCD_DrawHorizontalLine(
                    x - offset_y + 1,
                    y - half_width,
                    2 * (offset_y - 1),
                    color);
            }

            half_width--;
        }

        LCD_DrawHorizontalLine(
            x - half_width,
            y + offset_y,
            2 * half_width,
            color);
        LCD_DrawHorizontalLine(
            x - half_width,
            y - offset_y,
            2 * half_width,
            color);
    }
}

/**
 * @brief Draw one printable ASCII character.
 * @note Mode zero draws the background. Other values overlay text.
 */
void LCD_ShowChar(
    uint16_t                                                                  x,
    uint16_t                                                                  y,
    char                                                              character,
    uint8_t                                                                size,
    uint8_t                                                                mode,
    uint32_t                                                              color
                                                                               )
{
    uint8_t  glyph_bits  = 0;
    uint8_t  bit_index   = 0;
    uint8_t  byte_index  = 0;
    uint16_t origin_y    = y;
    uint8_t  glyph_bytes = 0;
    const uint8_t *p_font = 0;

    glyph_bytes = (size / 8 + ((size % 8) ? 1 : 0)) * (size / 2);
    character = character - ' ';

    switch (size)
    {
        case 12:
            p_font = sg_font_12x6[(int)character];
            break;

        case 16:
            p_font = sg_font_16x8[(int)character];
            break;

        case 24:
            p_font = sg_font_24x12[(int)character];
            break;

        case 32:
            p_font = sg_font_32x16[(int)character];
            break;

        default:
            return;
    }

    for (byte_index = 0; byte_index < glyph_bytes; byte_index++)
    {
        glyph_bits = p_font[byte_index];

        for (bit_index = 0; bit_index < 8; bit_index++)
        {
            if (glyph_bits & 0x80)
            {
                LCD_DrawPoint(x, y, color);
            }
            else if (0 == mode)
            {
                LCD_DrawPoint(x, y, g_lcd_background_color);
            }

            glyph_bits <<= 1;
            y++;

            if (y >= g_lcd_device.height)
            {
                return;
            }

            if ((y - origin_y) == size)
            {
                y = origin_y;
                x++;

                if (x >= g_lcd_device.width)
                {
                    return;
                }

                break;
            }
        }
    }
}

/**
 * @brief Raise an unsigned integer base to an integer exponent.
 * @return Power computed with unsigned 32-bit arithmetic.
 */
static uint32_t LCD_Pow(uint8_t base, uint8_t exponent)
{
    uint32_t result = 1;

    while (exponent--)
    {
        result *= base;
    }

    return result;
}

/**
 * @brief Display a decimal number with blank leading positions.
 */
void LCD_ShowNumber(
    uint16_t                                                                  x,
    uint16_t                                                                  y,
    uint32_t                                                             number,
    uint8_t                                                              digits,
    uint8_t                                                                size,
    uint32_t                                                              color
                                                                               )
{
    uint8_t digit_index = 0;
    uint8_t digit       = 0;
    uint8_t show_digit  = 0;

    for (digit_index = 0; digit_index < digits; digit_index++)
    {
        digit = (number / LCD_Pow(10, digits - digit_index - 1)) % 10;

        if (0 == show_digit && digit_index < (digits - 1))
        {
            if (0 == digit)
            {
                LCD_ShowChar(
                    x + (size / 2) * digit_index,
                    y,
                    ' ',
                    size,
                    0,
                    color);
                continue;
            }
            else
            {
                show_digit = 1;
            }
        }

        LCD_ShowChar(
            x + (size / 2) * digit_index,
            y,
            digit + '0',
            size,
            0,
            color);
    }
}

/**
 * @brief Display a decimal number with options.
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
                                                                               )
{
    uint8_t digit_index = 0;
    uint8_t digit       = 0;
    uint8_t show_digit  = 0;

    for (digit_index = 0; digit_index < digits; digit_index++)
    {
        digit = (number / LCD_Pow(10, digits - digit_index - 1)) % 10;

        if (0 == show_digit && digit_index < (digits - 1))
        {
            if (0 == digit)
            {
                if (mode & 0X80)
                {
                    LCD_ShowChar(
                        x + (size / 2) * digit_index,
                        y,
                        '0',
                        size,
                        mode & 0X01,
                        color);
                }
                else
                {
                    LCD_ShowChar(
                        x + (size / 2) * digit_index,
                        y,
                        ' ',
                        size,
                        mode & 0X01,
                        color);
                }

                continue;
            }
            else
            {
                show_digit = 1;
            }
        }

        LCD_ShowChar(
            x + (size / 2) * digit_index,
            y,
            digit + '0',
            size,
            mode & 0X01,
            color);
    }
}

/**
 * @brief Draw printable ASCII text inside a wrapping area.
 */
void LCD_ShowString(
    uint16_t                                                                  x,
    uint16_t                                                                  y,
    uint16_t                                                              width,
    uint16_t                                                             height,
    uint8_t                                                                size,
    const char                                                          *p_text,
    uint32_t                                                              color
                                                                               )
{
    uint8_t origin_x = x;

    width += x;
    height += y;

    while ((*p_text <= '~') && (*p_text >= ' '))
    {
        if (x >= width)
        {
            x = origin_x;
            y += size;
        }

        if (y >= height)
        {
            break;
        }

        LCD_ShowChar(x, y, *p_text, size, 0, color);
        x += size / 2;
        p_text++;
    }
}

/**************************** Function Definitions ****************************/
