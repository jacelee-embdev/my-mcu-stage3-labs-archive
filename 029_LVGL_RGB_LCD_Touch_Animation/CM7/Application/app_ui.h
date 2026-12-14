/*******************************************************************************
 * Project licensing is documented in the root LICENSE file.
 *
 * @file app_ui.h
 *
 * @par dependencies
 * - stdbool.h
 * - lvgl.h
 *
 * @author Unknown
 *
 * @par Organized by
 * Jace | Development Dept. | JesMicro
 *
 * @brief Declare the motion panel entry point.
 *
 * Processing flow:
 *
 * Create the home page once after display and touch setup.
 *
 * @version v1.0 2026-12-14
 *
 * @note 1 tab == 4 spaces!
 *
 ******************************************************************************/

#ifndef __APP_UI_H__
#define __APP_UI_H__

/********************************** Includes **********************************/

#include <stdbool.h>               /* C standard library                      */

#include "lvgl.h"                  /* Middleware                              */

/********************************** Includes **********************************/

#ifdef __cplusplus
extern "C"
{
#endif  /* __cplusplus */

/********************************* Declaring **********************************/

/* The UI module owns these read-only fonts in app_ui_font.c. */
LV_FONT_DECLARE(g_ui_font_20)
LV_FONT_DECLARE(g_ui_font_24)
LV_FONT_DECLARE(g_ui_font_30)

/**
 * @brief Build the motion panel on the active LVGL screen.
 * @param[in] touch_ready : False displays the touch connection warning.
 * @retval  0 The panel and its frame timer are ready.
 * @retval -1 No active screen is available.
 * @retval -2 The panel is already active.
 * @retval -3 A widget, event binding or timer could not be created.
 * @note Deleting the panel releases its timer and all child widgets.
 */
int AppUI_Init(const bool touch_ready);

/********************************* Declaring **********************************/

#ifdef __cplusplus
}
#endif  /* __cplusplus */

#endif  /* __APP_UI_H__ */
