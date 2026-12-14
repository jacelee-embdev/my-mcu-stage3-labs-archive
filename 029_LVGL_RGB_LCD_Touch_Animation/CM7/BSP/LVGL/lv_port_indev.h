/*******************************************************************************
 * Project licensing is documented in the root LICENSE file.
 *
 * @file lv_port_indev.h
 *
 * @par dependencies
 * - None.
 *
 * @author Unknown
 *
 * @par Organized by
 * Jace | Development Dept. | JesMicro
 *
 * @brief Declare the LVGL touch input port.
 *
 * Processing flow:
 *
 * Register one pointer after the display orientation is known.
 *
 * @version v1.0 2026-12-14
 *
 * @note 1 tab == 4 spaces!
 *
 ******************************************************************************/

#ifndef __LV_PORT_INDEV_H__
#define __LV_PORT_INDEV_H__

#ifdef __cplusplus
extern "C"
{
#endif  /* __cplusplus */

/********************************* Declaring **********************************/

/**
 * @brief Attach the primary touch pointer to the default display.
 * @retval  0 The pointer is ready.
 * @retval -1 The default display is unavailable.
 * @retval -2 No supported controller responded.
 * @retval -3 LVGL could not allocate the pointer device.
 * @note Call once after setting the LCD orientation.
 */
int LVGLPort_InitInput(void);

/********************************* Declaring **********************************/

#ifdef __cplusplus
}
#endif  /* __cplusplus */

#endif  /* __LV_PORT_INDEV_H__ */
