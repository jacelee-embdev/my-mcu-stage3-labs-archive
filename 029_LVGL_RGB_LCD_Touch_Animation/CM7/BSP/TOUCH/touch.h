/*******************************************************************************
 * Project licensing is documented in the root LICENSE file.
 * Source reference: Lin's 03_teacher_RGB_Touch project.
 *
 * @file touch.h
 *
 * @par dependencies
 * - stdint.h
 *
 * @author unknown
 *
 * @par Organized by
 * Jace | Development Dept. | JesMicro
 *
 * @brief Declares the common touch controller interface.
 *
 * Processing flow:
 *
 * Initialize touch after the display orientation is available.
 * Poll the selected controller and read the shared coordinates and status.
 *
 * @version v1.0 2026-12-14
 *
 * @note 1 tab == 4 spaces!
 *
 ******************************************************************************/

#ifndef __TOUCH_H__
#define __TOUCH_H__

/********************************** Includes **********************************/

#include <stdint.h>               /* C standard library                       */

/********************************** Includes **********************************/

/*********************************** Defines **********************************/

#define TOUCH_POINT_CAPACITY          (10U)     /* Coordinate array capacity. */
#define TOUCH_STATUS_PRESSED          (0x8000U) /* At least one point is down.*/
#define TOUCH_STATUS_VALID            (0x4000U) /* A valid point was captured.*/
#define TOUCH_TYPE_LANDSCAPE          (0x01U)   /* Landscape coordinates.     */
#define TOUCH_TYPE_CAPACITIVE         (0x80U)   /* Capacitive controller.     */
#define TOUCH_COORDINATE_INVALID      (0xFFFFU) /* No position available.     */

typedef struct touch_device
{
    uint8_t   (*pf_init) (void);          /* Controller selection.            */
    uint8_t   (*pf_scan) (uint8_t mode);  /* Poll selected controller.        */
    void    (*pf_adjust) (void);          /* Calibration placeholder.         */

    uint16_t x[TOUCH_POINT_CAPACITY];     /* Display X coordinates.           */
    uint16_t y[TOUCH_POINT_CAPACITY];     /* Display Y coordinates.           */
    uint16_t status;                      /* Status flags and active slots.   */
    uint8_t  touch_type;                  /* Orientation and controller type. */
} touch_device_t;  /* Shared touch state */

/*********************************** Defines **********************************/

/********************************** Declaring *********************************/

extern touch_device_t g_touch_device;

/**
 * @brief Initialize touch and select the first supported controller.
 * @retval 0 A controller was initialized.
 * @retval 1 Neither supported controller initialized.
 * @note Initialize the LCD before calling this function.
 */
uint8_t Touch_Init(void);

/**
 * @brief Poll the selected controller and update the shared touch state.
 * @param[in] mode : Scan mode forwarded to the controller.
 * @return Controller scan result, or zero when no scanner is installed.
 */
uint8_t Touch_Scan(uint8_t mode);

/********************************** Declaring *********************************/

#endif  /* __TOUCH_H__ */
