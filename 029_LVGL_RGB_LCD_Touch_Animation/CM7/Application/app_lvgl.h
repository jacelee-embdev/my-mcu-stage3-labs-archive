/*******************************************************************************
 * Project licensing is documented in the root LICENSE file.
 *
 * @file app_lvgl.h
 *
 * @par dependencies
 * - None.
 *
 * @author Unknown
 *
 * @par Organized by
 * Jace | Development Dept. | JesMicro
 *
 * @brief Declare the CM7 LVGL initialization and polling functions.
 *
 * Processing flow:
 *
 * Initialize once after peripheral setup, then poll from the main loop.
 *
 * @version v1.0 2026-12-14
 *
 * @note 1 tab == 4 spaces!
 *
 ******************************************************************************/

#ifndef __APP_LVGL_H__
#define __APP_LVGL_H__

/********************************* Declaring **********************************/

/**
 * @brief Initialize the LCD and register the LVGL display.
 * @note Call once after FMC, LTDC and DMA2D initialization.
 */
void AppLVGL_Init(void);

/**
 * @brief Process LVGL timers and display updates from the CM7 main loop.
 * @note Call repeatedly after AppLVGL_Init().
 */
void AppLVGL_Poll(void);

/********************************* Declaring **********************************/

#endif  /* __APP_LVGL_H__ */
