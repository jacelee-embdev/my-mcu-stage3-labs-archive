/*******************************************************************************
 * Project licensing is documented in the root LICENSE file.
 *
 * @file lv_port_disp.h
 *
 * @par dependencies
 * - None.
 *
 * @author Unknown
 *
 * @par Organized by
 * Jace | Development Dept. | JesMicro
 *
 * @brief Declare the LVGL display port for the RGB LCD.
 *
 * Processing flow:
 *
 * Initialize the LCD and LVGL, then call LVGLPort_InitDisplay().
 * LVGL sends rendered areas to the registered flush callback.
 *
 * @version v1.0 2026-12-14
 *
 * @note 1 tab == 4 spaces!
 *
 ******************************************************************************/

#ifndef __LV_PORT_DISP_H__
#define __LV_PORT_DISP_H__

#ifdef __cplusplus
extern "C"
{
#endif  /* __cplusplus */

/********************************* Declaring **********************************/

/**
 * @brief Register the LCD with LVGL for partial rendering.
 *
 * @note Initialize the LCD and LVGL before calling this function.
 *       The display uses a single static draw buffer.
 */
void LVGLPort_InitDisplay(void);

/********************************* Declaring **********************************/

#ifdef __cplusplus
}
#endif  /* __cplusplus */

#endif  /* __LV_PORT_DISP_H__ */
