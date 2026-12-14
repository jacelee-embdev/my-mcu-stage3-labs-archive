/*******************************************************************************
 * Project licensing is documented in the root LICENSE file.
 * Source reference: Lin's 03_teacher_RGB_Touch project.
 *
 * @file gt9xxx.h
 *
 * @par dependencies
 * - stdint.h
 *
 * @author unknown
 *
 * @par Organized by
 * Jace | Development Dept. | JesMicro
 *
 * @brief Declares the GT9xxx capacitive touch driver.
 *
 * Processing flow:
 *
 * Initialize a supported GT9xxx controller through software I2C.
 * Poll contact data and store positions in the shared touch state.
 *
 * @version v1.0 2026-12-14
 *
 * @note 1 tab == 4 spaces!
 *
 ******************************************************************************/

#ifndef __GT9XXX_H__
#define __GT9XXX_H__

/********************************** Includes **********************************/

#include <stdint.h>               /* C standard library                       */

/********************************** Includes **********************************/

/********************************** Declaring *********************************/

/**
 * @brief Reset and identify a supported GT9xxx controller.
 * @retval 0 The product ID is supported.
 * @retval 1 The product ID is unrecognized.
 */
uint8_t GT9xxx_Init(void);

/**
 * @brief Poll the controller and update the shared touch coordinates.
 * @param[in] mode : Reserved scan mode.
 * @retval 0 No press is reported by this poll.
 * @retval 1 A press is active after polling.
 */
uint8_t GT9xxx_Scan(uint8_t mode);

/********************************** Declaring *********************************/

#endif  /* __GT9XXX_H__ */
