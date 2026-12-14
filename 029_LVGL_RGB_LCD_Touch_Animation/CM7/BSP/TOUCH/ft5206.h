/*******************************************************************************
 * Project licensing is documented in the root LICENSE file.
 * Source reference: Lin's 03_teacher_RGB_Touch project.
 *
 * @file ft5206.h
 *
 * @par dependencies
 * - stdint.h
 *
 * @author unknown
 *
 * @par Organized by
 * Jace | Development Dept. | JesMicro
 *
 * @brief Declares the FT5206 and FT5426 capacitive touch driver.
 *
 * Processing flow:
 *
 * Initialize the controller through the software I2C bus.
 * Poll contact data and store positions in the shared touch state.
 *
 * @version v1.0 2026-12-14
 *
 * @note 1 tab == 4 spaces!
 *
 ******************************************************************************/

#ifndef __FT5206_H__
#define __FT5206_H__

/********************************** Includes **********************************/

#include <stdint.h>               /* C standard library                       */

/********************************** Includes **********************************/

/********************************** Declaring *********************************/

/**
 * @brief Reset, configure, and identify the FT5206 or FT5426.
 * @retval 0 The version bytes match an accepted controller pattern.
 * @retval 1 The version bytes do not match an accepted pattern.
 */
uint8_t FT5206_Init(void);

/**
 * @brief Poll the controller and update the shared touch coordinates.
 * @param[in] mode : Reserved scan mode.
 * @retval 0 No valid point was reported by this call.
 * @retval 1 The first contact position is valid.
 */
uint8_t FT5206_Scan(uint8_t mode);

/********************************** Declaring *********************************/

#endif  /* __FT5206_H__ */
