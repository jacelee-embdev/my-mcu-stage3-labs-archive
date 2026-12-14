/*******************************************************************************
 * Project licensing is documented in the root LICENSE file.
 *
 * @file lcd_demo.c
 *
 * @par dependencies
 * - lcd_demo.h
 * - stdbool.h
 * - stdint.h
 * - stdio.h
 * - stm32h7xx_hal.h
 * - lcd.h
 *
 * @author Jace | Development Dept. | JesMicro
 *
 * @brief Exercises RGB LCD colors, geometry, orientation, and text.
 *
 * Processing flow:
 *
 * Display the solid colors from the reference example.
 * Display color bars and geometric patterns in both orientations.
 * Display several font sizes and the panel identifier before looping.
 *
 * @version v1.0 2026-12-14
 *
 * @note 1 tab == 4 spaces!
 *
 ******************************************************************************/

/********************************** Includes **********************************/

#include "lcd_demo.h"              /* Module header                           */

#include <stdbool.h>               /* C standard library                      */
#include <stdint.h>
#include <stdio.h>

#include "stm32h7xx_hal.h"          /* MCU SDK / HAL                          */

#include "lcd.h"                   /* User modules                            */

/********************************** Includes **********************************/

/********************************** Defines ***********************************/

#define LCD_DEMO_FRAME_TIME_MS  (1000U)  /* Color and geometry hold time.     */
#define LCD_DEMO_TEXT_TIME_MS   (3000U)  /* Text hold time.                   */
#define LCD_DEMO_LANDSCAPE         (1U)  /* Use the physical panel axes.      */
#define LCD_DEMO_PORTRAIT          (0U)  /* Swap the logical axes.            */
#define LCD_DEMO_MIN_WIDTH        (33U)  /* Width for the test markers.       */
#define LCD_DEMO_MIN_HEIGHT      (152U)  /* Height through the panel ID.      */

typedef enum lcd_demo_pattern
{
    LCD_DEMO_BARS,
    LCD_DEMO_LANDSCAPE_GRID,
    LCD_DEMO_PORTRAIT_GRID,
    LCD_DEMO_TEXT,
    LCD_DEMO_PATTERN_COUNT,
} lcd_demo_pattern_t;  /* Patterns after the solid colors */

static const uint32_t sg_solid_colors[] =
{
    LCD_COLOR_WHITE, LCD_COLOR_BLACK, LCD_COLOR_BLUE, LCD_COLOR_RED,
    LCD_COLOR_MAGENTA, LCD_COLOR_GREEN, LCD_COLOR_CYAN, LCD_COLOR_YELLOW,
    LCD_COLOR_BROWN_RED, LCD_COLOR_GRAY, LCD_COLOR_LIGHT_GRAY, LCD_COLOR_BROWN,
};

static const uint32_t sg_bar_colors[] =
{
    LCD_COLOR_WHITE, LCD_COLOR_YELLOW, LCD_COLOR_CYAN, LCD_COLOR_GREEN,
    LCD_COLOR_MAGENTA, LCD_COLOR_RED, LCD_COLOR_BLUE, LCD_COLOR_BLACK,
};

#define LCD_DEMO_SOLID_COUNT  (sizeof(sg_solid_colors) / sizeof(uint32_t))
#define LCD_DEMO_BAR_COUNT    (sizeof(sg_bar_colors) / sizeof(uint32_t))
#define LCD_DEMO_FRAME_COUNT  (LCD_DEMO_SOLID_COUNT + LCD_DEMO_PATTERN_COUNT)

static uint32_t sg_frame_index   = 0U;
static uint32_t sg_frame_tick_ms = 0U;
static uint32_t sg_frame_time_ms = LCD_DEMO_FRAME_TIME_MS;
static bool     sg_demo_active  = false;

/********************************** Defines ***********************************/

/**************************** Function Definitions ****************************/

/**
 * @brief Fill the panel with eight vertical color bars.
 */
static void LCDDemo_DrawBars(void)
{
    const uint16_t width  = g_lcd_device.width;
    const uint16_t bottom = (uint16_t)(g_lcd_device.height - 1U);

    for (uint32_t bar = 0U; bar < LCD_DEMO_BAR_COUNT; ++bar)
    {
        const uint16_t start_x = (uint16_t)(bar * width / LCD_DEMO_BAR_COUNT);
        const uint16_t limit_x =
            (uint16_t)((bar + 1U) * width / LCD_DEMO_BAR_COUNT);

        if (limit_x > start_x)
        {
            LCD_Fill(start_x, 0U, limit_x - 1U, bottom, sg_bar_colors[bar]);
        }
    }
}

/**
 * @brief Draw a border, center lines, diagonals, and four colored markers.
 */
static void LCDDemo_DrawGrid(void)
{
    const uint16_t right    = (uint16_t)(g_lcd_device.width - 1U);
    const uint16_t bottom   = (uint16_t)(g_lcd_device.height - 1U);
    const uint16_t center_x = (uint16_t)(right / 2U);
    const uint16_t center_y = (uint16_t)(bottom / 2U);
    const uint16_t marker   = 12U;

    LCD_Clear(LCD_COLOR_BLACK);
    LCD_DrawRectangle(0U, 0U, right, bottom, LCD_COLOR_WHITE);
    LCD_DrawLine(0U, 0U, right, bottom, LCD_COLOR_GRAY);
    LCD_DrawLine(right, 0U, 0U, bottom, LCD_COLOR_GRAY);
    LCD_Fill(center_x, 0U, center_x, bottom, LCD_COLOR_WHITE);
    LCD_Fill(0U, center_y, right, center_y, LCD_COLOR_WHITE);
    LCD_Fill(1U, 1U, marker, marker, LCD_COLOR_RED);
    LCD_Fill(right - marker, 1U, right - 1U, marker, LCD_COLOR_GREEN);
    LCD_Fill(1U, bottom - marker, marker, bottom - 1U, LCD_COLOR_BLUE);
    LCD_Fill(right - marker, bottom - marker, right - 1U, bottom - 1U,
             LCD_COLOR_YELLOW);
}

/**
 * @brief Draw multiple font sizes and the detected panel identifier.
 */
static void LCDDemo_DrawText(void)
{
    char panel_text[32] = {0};
    const uint16_t left  = 16U;
    const uint16_t width = (uint16_t)(g_lcd_device.width - left);
    const int length = snprintf(panel_text, sizeof(panel_text),
                                "LCD ID: %04X",
                                (unsigned int)g_lcd_device.id);

    LCD_Clear(LCD_COLOR_WHITE);
    g_lcd_background_color = LCD_COLOR_WHITE;
    LCD_ShowString(left,  16U, width, 32U, 32U, "LTDC RGB DISPLAY",
                   LCD_COLOR_BLACK);
    LCD_ShowString(left,  56U, width, 24U, 24U, "24 px: ABC xyz 012",
                   LCD_COLOR_BLUE);
    LCD_ShowString(left,  88U, width, 16U, 16U, "16 px: ABC xyz 012",
                   LCD_COLOR_RED);
    LCD_ShowString(left, 112U, width, 12U, 12U, "12 px: ABC xyz 012",
                   LCD_COLOR_GREEN);

    if ((0 < length) && ((size_t)length < sizeof(panel_text)))
    {
        LCD_ShowString(left, 136U, width, 16U, 16U, panel_text,
                       LCD_COLOR_BLACK);
    }
}

/**
 * @brief Render the current frame and restart its display timer.
 */
static void LCDDemo_DrawFrame(void)
{
    sg_frame_time_ms = LCD_DEMO_FRAME_TIME_MS;

    if (sg_frame_index < LCD_DEMO_SOLID_COUNT)
    {
        LCD_Clear(sg_solid_colors[sg_frame_index]);
    }
    else
    {
        switch ((lcd_demo_pattern_t)(sg_frame_index - LCD_DEMO_SOLID_COUNT))
        {
            case LCD_DEMO_BARS:
                LCDDemo_DrawBars();
                break;

            case LCD_DEMO_LANDSCAPE_GRID:
                LCDDemo_DrawGrid();
                break;

            case LCD_DEMO_PORTRAIT_GRID:
                LCD_SetDisplayDirection(LCD_DEMO_PORTRAIT);
                LCDDemo_DrawGrid();
                break;

            case LCD_DEMO_TEXT:
                LCD_SetDisplayDirection(LCD_DEMO_LANDSCAPE);
                LCDDemo_DrawText();
                sg_frame_time_ms = LCD_DEMO_TEXT_TIME_MS;
                break;

            default:
                break;
        }
    }

    sg_frame_tick_ms = HAL_GetTick();
}

/**
 * @brief Draw the first test frame after LCD initialization.
 */
void LCDDemo_Init(void)
{
    sg_demo_active = (LCD_DEMO_MIN_WIDTH <= g_lcd_device.width) &&
                     (LCD_DEMO_MIN_HEIGHT <= g_lcd_device.height);
    sg_frame_index = 0U;

    if (sg_demo_active)
    {
        LCD_SetDisplayDirection(LCD_DEMO_LANDSCAPE);
        LCDDemo_DrawFrame();
    }
}

/**
 * @brief Advance once per elapsed frame interval.
 */
void LCDDemo_Run(void)
{
    if (!sg_demo_active ||
        ((HAL_GetTick() - sg_frame_tick_ms) < sg_frame_time_ms))
    {
        return;
    }

    sg_frame_index = (sg_frame_index + 1U) % LCD_DEMO_FRAME_COUNT;
    LCDDemo_DrawFrame();
}

/**************************** Function Definitions ****************************/
