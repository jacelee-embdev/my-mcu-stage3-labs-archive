/*******************************************************************************
 * Project licensing is documented in the root LICENSE file.
 *
 * @file bsp_delay.h
 *
 * @par dependencies
 * - stdint.h
 *
 * @author Jace | Development Dept. | JesMicro
 *
 * @brief Declares blocking millisecond and microsecond delay helpers.
 *
 * Processing flow:
 *
 * Use the millisecond helper after initializing the HAL time base.
 * Use the microsecond helper with SystemCoreClock set to the core clock.
 *
 * @version v1.0 2026-12-14
 *
 * @note 1 tab == 4 spaces!
 *
 ******************************************************************************/

#ifndef __BSP_DELAY_H__
#define __BSP_DELAY_H__

/********************************** Includes **********************************/

#include <stdint.h>               /* C standard library                       */

/********************************** Includes **********************************/

/********************************** Defines ***********************************/

#define delay_ms Delay_Ms         /* Legacy BSP millisecond delay name.       */
#define delay_us Delay_Us         /* Legacy BSP microsecond delay name.       */

/********************************** Defines ***********************************/

/********************************* Declaring **********************************/

/**
 * @brief Block for a millisecond delay using the HAL time base.
 * @param[in] ms : Requested duration in milliseconds.
 * @note The HAL tick must be running for this function to complete.
 */
void Delay_Ms(const uint32_t ms);

/**
 * @brief Approximate a microsecond delay with a busy-wait loop.
 * @param[in] us : Requested duration in microseconds.
 * @note Loop timing depends on the core clock and generated instructions.
 */
void Delay_Us(const uint32_t us);

/********************************* Declaring **********************************/

#endif  /* __BSP_DELAY_H__ */
