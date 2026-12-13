/*******************************************************************************
 * Copyright and license: Not recorded in the reference source.
 *
 * @file w5500_demo.h
 *
 * @par dependencies
 * - stdint.h
 *
 * @author Jace | Development Dept. | JesMicro
 *
 * @brief Declares the W5500 TCP echo application.
 *
 * Processing flow:
 *
 * Initialize the board peripherals before calling W5500Demo_Run().
 * Network settings are supplied locally.
 *
 * @version v1.0 2026-12-13
 *
 * @note 1 tab == 4 spaces!
 *
 ******************************************************************************/

#ifndef __W5500_DEMO_H__
#define __W5500_DEMO_H__

/********************************** Includes **********************************/

#include <stdint.h>                     /* C standard library                 */

/********************************** Includes **********************************/

#ifdef __cplusplus
extern "C"
{
#endif

/********************************* Declaring **********************************/

/**
 * @brief Initialize the W5500 and poll the TCP echo server.
 * @note Call after initializing GPIO, USART1 and SPI1.
 *       Returns on startup failure or polls indefinitely after startup.
 */
void W5500Demo_Run(void);

/**
 * @brief Log the latest startup failure from the caller's main loop.
 */
void W5500Demo_ReportStartupFailure(void);

/********************************* Declaring **********************************/

#ifdef __cplusplus
}
#endif  /* __cplusplus */

#endif  /* __W5500_DEMO_H__ */
