/*******************************************************************************
 * Project licensing is documented in the root LICENSE file.
 * Adapted from the LVGL task in 04_teacher_RGB_LVGL.
 *
 * @file app_lvgl.c
 *
 * @par dependencies
 * - app_lvgl.h
 * - stddef.h
 * - stdint.h
 * - stm32h7xx_hal.h
 * - lvgl.h
 * - main.h
 * - lcd.h
 * - lv_port_disp.h
 * - lv_port_indev.h
 * - app_ui.h
 *
 * @author Unknown
 *
 * @par Organized by
 * Jace | Development Dept. | JesMicro
 *
 * @brief Initialize LVGL and service it from the CM7 main loop.
 *
 * Processing flow:
 *
 * Initialize the panel and bind LVGL to the HAL millisecond clock.
 * Register the display and check that it is available.
 * Probe the touch controller and create the motion controls.
 * Service LVGL timers and refresh the display from the main loop.
 *
 * @version v1.0 2026-12-14
 *
 * @note 1 tab == 4 spaces!
 *
 ******************************************************************************/

/********************************** Includes **********************************/

#include "app_lvgl.h"              /* Module header                           */

#include <stddef.h>                /* C standard library                      */
#include <stdint.h>

#include "stm32h7xx_hal.h"         /* MCU SDK / HAL                           */

#include "lvgl.h"                  /* Middleware                              */

#include "main.h"                  /* User modules                            */
#include "lcd.h"
#include "lv_port_disp.h"
#include "lv_port_indev.h"
#include "app_ui.h"

/********************************** Includes **********************************/

/**************************** Function Definitions ****************************/

/**
 * @brief Initialize the panel, LVGL clock, ports and motion controls.
 * @note A missing touch controller leaves the display available.
 *       Display or panel initialization failure invokes Error_Handler().
 */
void AppLVGL_Init(void)
{
    /********* 1. Start the display and LVGL clock ********/
    LCD_Init();
    lv_init();
    lv_tick_set_cb(HAL_GetTick);
    LVGLPort_InitDisplay();

    if (NULL == lv_display_get_default())
    {
        Error_Handler();
        return;
    }

    /******* 2. Create the panel with optional touch ******/
    const int input_status = LVGLPort_InitInput();

    if (0 != AppUI_Init(0 == input_status))
    {
        Error_Handler();
    }
}

/**
 * @brief Service pending timers and yield briefly when no work is due.
 */
void AppLVGL_Poll(void)
{
    const uint32_t wait_ms = lv_timer_handler();

    if (0U != wait_ms)
    {
        HAL_Delay(1U);
    }
}

/**************************** Function Definitions ****************************/
