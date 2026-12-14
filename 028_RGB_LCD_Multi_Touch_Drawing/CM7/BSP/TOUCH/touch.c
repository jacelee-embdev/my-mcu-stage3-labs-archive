/*******************************************************************************
 * Project licensing is documented in the root LICENSE file.
 * Source reference: Lin's 03_teacher_RGB_Touch project.
 *
 * @file touch.c
 *
 * @par dependencies
 * - touch.h
 * - stddef.h
 * - ft5206.h
 * - gt9xxx.h
 * - lcd.h
 *
 * @author unknown
 *
 * @par Organized by
 * Jace | Development Dept. | JesMicro
 *
 * @brief Selects a touch controller and provides a common polling interface.
 *
 * Processing flow:
 *
 * Set the coordinate orientation from the current LCD configuration.
 * Try GT9xxx first, then FT5206 or FT5426.
 * Bind the detected controller's scan function to the shared state.
 *
 * @version v1.0 2026-12-14
 *
 * @note 1 tab == 4 spaces!
 *
 ******************************************************************************/

/********************************** Includes **********************************/

#include "touch.h"                /* Module header                            */

#include <stddef.h>               /* C standard library                       */

#include "ft5206.h"               /* User modules                             */
#include "gt9xxx.h"
#include "lcd.h"

/********************************** Includes **********************************/

/*********************************** Defines **********************************/

touch_device_t g_touch_device =
{
    .pf_init    = Touch_Init,
    .pf_scan    = NULL,
    .pf_adjust  = NULL,
    .x          = {0U},
    .y          = {0U},
    .status     = 0U,
    .touch_type = 0U
};

/*********************************** Defines **********************************/

/**************************** Function Definitions ****************************/

/**
 * @brief Report no active touch when a controller is unavailable.
 * @param[in] mode : Scan mode reserved for the controller.
 * @return Zero, since no controller is available.
 */
static uint8_t Touch_ScanUnavailable(uint8_t mode)
{
    (void)mode;
    return 0U;
}

/** @brief Provide a placeholder for capacitive touch calibration. */
static void Touch_AdjustUnavailable(void)
{
    /* This polling implementation has no calibration routine. */
}

/**
 * @brief Initialize touch and select the first supported controller.
 * @retval 0 A controller was initialized.
 * @retval 1 Neither supported controller initialized.
 * @note Initialize the LCD before calling this function.
 */
uint8_t Touch_Init(void)
{

    /********** 1. Initialize shared touch state **********/
    g_touch_device.touch_type = g_lcd_device.direction & TOUCH_TYPE_LANDSCAPE;
    g_touch_device.pf_scan    = Touch_ScanUnavailable;
    g_touch_device.pf_adjust  = Touch_AdjustUnavailable;
    g_touch_device.status     = 0U;

    for (uint8_t slot = 0U; slot < TOUCH_POINT_CAPACITY; slot++)
    {
        g_touch_device.x[slot] = TOUCH_COORDINATE_INVALID;
        g_touch_device.y[slot] = TOUCH_COORDINATE_INVALID;
    }

    /********* 2. Probe the supported controllers *********/
    if (0U == GT9xxx_Init())
    {
        g_touch_device.pf_scan     = GT9xxx_Scan;
        g_touch_device.touch_type |= TOUCH_TYPE_CAPACITIVE;
        return 0U;
    }

    if (0U == FT5206_Init())
    {
        g_touch_device.pf_scan     = FT5206_Scan;
        g_touch_device.touch_type |= TOUCH_TYPE_CAPACITIVE;
        return 0U;
    }

    return 1U;
}

/**
 * @brief Poll the selected controller and update the shared touch state.
 * @param[in] mode : Scan mode forwarded to the controller.
 * @return Controller scan result, or zero when no scanner is installed.
 */
uint8_t Touch_Scan(uint8_t mode)
{
    if (NULL != g_touch_device.pf_scan)
    {
        return g_touch_device.pf_scan(mode);
    }

    return 0U;
}

/**************************** Function Definitions ****************************/
