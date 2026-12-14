/*******************************************************************************
 * Project licensing is documented in the root LICENSE file.
 * Source reference: Lin's 03_teacher_RGB_Touch project.
 *
 * @file app_rgb_touch.c
 *
 * @par dependencies
 * - app_rgb_touch.h
 * - stdio.h
 * - stm32h7xx_hal.h
 * - lcd.h
 * - touch.h
 *
 * @author unknown
 *
 * @par Organized by
 * Jace | Development Dept. | JesMicro
 *
 * @brief Draws touch traces on the RGB LCD.
 *
 * Processing flow:
 *
 * Initialize the RGB display and detect the touch controller.
 * Clear the canvas and record the previous position for each active finger.
 * Poll contacts and draw successive positions as connected red strokes.
 *
 * @version v1.0 2026-12-14
 *
 * @note 1 tab == 4 spaces!
 *
 ******************************************************************************/

/********************************** Includes **********************************/

#include "app_rgb_touch.h"        /* Module header                            */

#include <stdio.h>                /* C standard library                       */

#include "stm32h7xx_hal.h"        /* MCU SDK / HAL                            */

#include "lcd.h"                  /* User modules                             */
#include "touch.h"

/********************************** Includes **********************************/

/*********************************** Defines **********************************/

#define APP_RGB_TOUCH_DEFAULT_POINTS      (5U)
#define APP_RGB_TOUCH_TEN_POINT_LCD_ID    (0x1018U)
#define APP_RGB_TOUCH_BRUSH_RADIUS        (2U)
#define APP_RGB_TOUCH_POLL_DELAY_MS       (5U)

static uint16_t sg_last_position[TOUCH_POINT_CAPACITY][2U];
static uint8_t  sg_max_points = APP_RGB_TOUCH_DEFAULT_POINTS;

/*********************************** Defines **********************************/

/**************************** Function Definitions ****************************/

/** @brief Clear the canvas and complete writes to the SDRAM framebuffer. */
static void AppRgbTouch_ClearCanvas(void)
{
    LCD_Clear(LCD_COLOR_WHITE);
    __DSB();
}

/**
 * @brief Draw a stroke between two positions using filled circles.
 * @param[in] start_x : First X coordinate.
 * @param[in] start_y : First Y coordinate.
 * @param[in] end_x   : Last X coordinate.
 * @param[in] end_y   : Last Y coordinate.
 * @param[in] radius  : Radius of each filled circle.
 * @param[in] color   : Stroke color in the configured LCD pixel format.
 */
static void AppRgbTouch_DrawStroke(
                              uint16_t                                  start_x,
                              uint16_t                                  start_y,
                              uint16_t                                    end_x,
                              uint16_t                                    end_y,
                              uint8_t                                    radius,
                              uint32_t                                    color
                                                                               )
{
    int x_error = 0;
    int y_error = 0;
    int delta_x = 0;
    int delta_y = 0;
    int x_step  = 0;
    int y_step  = 0;
    int x       = 0;
    int y       = 0;
    int length  = 0;

    if (start_x < radius || end_x < radius ||
        start_y < radius || end_y < radius)
    {
        return;
    }

    /****** 1. Determine stroke direction and length ******/
    delta_x = end_x - start_x;
    delta_y = end_y - start_y;
    x       = start_x;
    y       = start_y;

    if (delta_x > 0)
    {
        x_step = 1;
    }
    else if (0 == delta_x)
    {
        x_step = 0;
    }
    else
    {
        x_step  = -1;
        delta_x = -delta_x;
    }

    if (delta_y > 0)
    {
        y_step = 1;
    }
    else if (0 == delta_y)
    {
        y_step = 0;
    }
    else
    {
        y_step  = -1;
        delta_y = -delta_y;
    }

    if (delta_x > delta_y)
    {
        length = delta_x;
    }
    else
    {
        length = delta_y;
    }

    /********* 2. Stamp the brush along the stroke ********/
    for (uint16_t step = 0U; step <= length + 1; step++)
    {
        LCD_FillCircle((uint16_t)x, (uint16_t)y, radius, color);
        x_error += delta_x;
        y_error += delta_y;

        if (x_error > length)
        {
            x_error -= length;
            x       += x_step;
        }

        if (y_error > length)
        {
            y_error -= length;
            y       += y_step;
        }
    }
}

/**
 * @brief Prepare the white canvas and initialize the touch controller.
 * @note Call after the CM7 board startup has configured MPU, FMC, and LTDC.
 */
void AppRgbTouch_Init(void)
{
    /* CM7 startup configures MPU and initializes SDRAM through FMC. */
    LCD_Init();
    const uint8_t touch_result = g_touch_device.pf_init();

    sg_max_points = APP_RGB_TOUCH_DEFAULT_POINTS;
    if (APP_RGB_TOUCH_TEN_POINT_LCD_ID == g_lcd_device.id)
    {
        sg_max_points = TOUCH_POINT_CAPACITY;
    }

    for (uint8_t slot = 0U; slot < TOUCH_POINT_CAPACITY; slot++)
    {
        sg_last_position[slot][0U] = TOUCH_COORDINATE_INVALID;
        sg_last_position[slot][1U] = TOUCH_COORDINATE_INVALID;
    }

    AppRgbTouch_ClearCanvas();
    if (0U != touch_result)
    {
        LCD_ShowString(10U, 30U, 360U, 16U, 16U, "TOUCH INIT FAIL",
                       LCD_COLOR_RED);
    }
    else
    {
        printf("Touch OK, white canvas ready.\r\n");
    }
}

/**
 * @brief Poll touch points and draw new segments for active fingers.
 * @note Call AppRgbTouch_Init() before polling.
 */
void AppRgbTouch_Poll(void)
{

    /******** 1. Poll touch and draw active strokes *******/
    /* Scan results are carried in the shared status and coordinate fields. */
    (void)g_touch_device.pf_scan(0U);
    for (uint8_t slot = 0U; slot < sg_max_points; slot++)
    {
        if (0U != (g_touch_device.status & (1U << slot)))
        {
            const uint16_t x = g_touch_device.x[slot];
            const uint16_t y = g_touch_device.y[slot];

            if (x < g_lcd_device.width && y < g_lcd_device.height)
            {
                if (TOUCH_COORDINATE_INVALID == sg_last_position[slot][0U])
                {
                    sg_last_position[slot][0U] = x;
                    sg_last_position[slot][1U] = y;
                }

                AppRgbTouch_DrawStroke(sg_last_position[slot][0U],
                                        sg_last_position[slot][1U], x, y,
                                        APP_RGB_TOUCH_BRUSH_RADIUS,
                                        LCD_COLOR_RED);
                sg_last_position[slot][0U] = x;
                sg_last_position[slot][1U] = y;
            }
        }
        else
        {
            sg_last_position[slot][0U] = TOUCH_COORDINATE_INVALID;
        }
    }

    /*********** 2. Complete framebuffer writes ***********/
    __DSB();
    HAL_Delay(APP_RGB_TOUCH_POLL_DELAY_MS);
}

/**************************** Function Definitions ****************************/
