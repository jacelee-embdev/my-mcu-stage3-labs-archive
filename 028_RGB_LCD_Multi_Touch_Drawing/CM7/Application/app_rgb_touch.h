/*******************************************************************************
 * Project licensing is documented in the root LICENSE file.
 * Source reference: Lin's 03_teacher_RGB_Touch project.
 *
 * @file app_rgb_touch.h
 *
 * @par dependencies
 * - None.
 *
 * @author unknown
 *
 * @par Organized by
 * Jace | Development Dept. | JesMicro
 *
 * @brief Declares the RGB touch drawing application.
 *
 * Processing flow:
 *
 * Initialize the application after the board peripherals are ready.
 * Call the polling entry point from the CM7 application loop.
 *
 * @version v1.0 2026-12-14
 *
 * @note 1 tab == 4 spaces!
 *
 ******************************************************************************/

#ifndef __APP_RGB_TOUCH_H__
#define __APP_RGB_TOUCH_H__

/********************************** Declaring *********************************/

/**
 * @brief Prepare the white canvas and initialize the touch controller.
 * @note Call after the CM7 board startup has configured MPU, FMC, and LTDC.
 */
void AppRgbTouch_Init(void);

/**
 * @brief Poll touch points and draw new segments for active fingers.
 * @note Call AppRgbTouch_Init() before polling.
 */
void AppRgbTouch_Poll(void);

/********************************** Declaring *********************************/

#endif  /* __APP_RGB_TOUCH_H__ */
