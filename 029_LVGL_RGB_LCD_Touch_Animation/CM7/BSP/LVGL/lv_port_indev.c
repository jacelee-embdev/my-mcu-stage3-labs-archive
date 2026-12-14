/*******************************************************************************
 * Project licensing is documented in the root LICENSE file.
 *
 * @file lv_port_indev.c
 *
 * @par dependencies
 * - lv_port_indev.h
 * - stddef.h
 * - stdint.h
 * - lvgl.h
 * - lcd.h
 * - touch.h
 *
 * @author Unknown
 *
 * @par Organized by
 * Jace | Development Dept. | JesMicro
 *
 * @brief Forward the primary touch contact to LVGL.
 *
 * Processing flow:
 *
 * Probe the controller and register a pointer on the default display.
 * Use the last in-bounds position for release events.
 *
 * @version v1.0 2026-12-14
 *
 * @note 1 tab == 4 spaces!
 *
 ******************************************************************************/

/********************************** Includes **********************************/

#include "lv_port_indev.h"         /* Module header                           */

#include <stddef.h>                /* C standard library                      */
#include <stdint.h>

#include "lvgl.h"                  /* Middleware                              */

#include "lcd.h"                   /* User modules                            */
#include "touch.h"

/********************************** Includes **********************************/

/**************************** Function Definitions ****************************/

/**
 * @brief Read the first contact in display coordinates.
 * @param[in]  p_input : LVGL pointer device.
 * @param[out] p_data  : Latest position and button state.
 */
static void LVGLPort_ReadTouch(
                                                lv_indev_t * const      p_input,
                                                lv_indev_data_t * const  p_data
                                                                               )
{
    static lv_point_t s_last_point = {0, 0};

    /************ 1. Validate the LVGL callback ***********/
    if (NULL == p_input || NULL == p_data)
    {
        return;
    }

    /************ 2. Sample the primary contact ***********/
    /* A skipped BSP poll returns zero even during a sustained press. */
    const uint8_t sample = Touch_Scan(0U);

    p_data->point =            s_last_point;
    p_data->state = LV_INDEV_STATE_RELEASED;

    if (sample > 1U)
    {
        return;
    }

    if (0U != (g_touch_device.status & TOUCH_STATUS_PRESSED) &&
        0U != (g_touch_device.status & 1U) &&
        g_touch_device.x[0U] < g_lcd_device.width &&
        g_touch_device.y[0U] < g_lcd_device.height)
    {
        s_last_point.x =   g_touch_device.x[0U];
        s_last_point.y =   g_touch_device.y[0U];
        p_data->point  =           s_last_point;
        p_data->state  = LV_INDEV_STATE_PRESSED;
    }
}

/**
 * @brief Attach the primary touch pointer to the default display.
 * @retval  0 The pointer is ready.
 * @retval -1 The default display is unavailable.
 * @retval -2 No supported controller responded.
 * @retval -3 LVGL could not allocate the pointer device.
 * @note Call once after setting the LCD orientation.
 */
int LVGLPort_InitInput(void)
{
    /*************** 1. Probe the controller **************/
    if (NULL == lv_display_get_default())
    {
        return -1;
    }

    if (0U != Touch_Init())
    {
        return -2;
    }

    /************ 2. Register the LVGL pointer ************/
    lv_indev_t * const p_input = lv_indev_create();

    if (NULL == p_input)
    {
        return -3;
    }

    lv_indev_set_type(p_input, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(p_input, LVGLPort_ReadTouch);
    return 0;
}

/**************************** Function Definitions ****************************/
