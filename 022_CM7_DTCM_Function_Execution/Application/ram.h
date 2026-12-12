/*******************************************************************************
 * @file ram.h
 *
 * @par dependencies
 * - None.
 *
 * @author Jace | Development Dept. | JesMicro
 *
 * @brief Declares the Cortex-M7 DTCM execution demonstration.
 *
 * Call the address report after USART1 initialization and call the loop task
 * at the desired LED toggle interval. The linked image and startup code must
 * place and initialize .RamFunc in DTCM.
 *
 * @version v1.0 2026-12-12
 *
 * @note Adapted from the teacher's RAM execution example.
 *
 ******************************************************************************/

#ifndef __RAM_H__
#define __RAM_H__

/********************************** Declaring *********************************/

/**
 * @brief Print the sample function addresses and check DTCM placement.
 * @note Call after USART1 initialization.
 */
void RAM_RunDemo(void);

/**
 * @brief Toggle the board LED once through the function in .RamFunc.
 * @note Initialize the LED GPIO first. The caller sets the toggle interval.
 */
void RAM_RunLoopTask(void);

/********************************** Declaring *********************************/

#endif  /* __RAM_H__ */
