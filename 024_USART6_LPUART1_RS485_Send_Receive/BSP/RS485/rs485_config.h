/*******************************************************************************
 * Project copyright (c) 2026 Li Zhiqiu. See the project LICENSE.
 *
 * @file rs485_config.h
 *
 * @par dependencies
 * - usart.h
 *
 * @author Jace | Development Dept. | JesMicro
 *
 * @brief Maps the two RS-485 ports to their UARTs and direction pins.
 *
 * Processing flow:
 *
 * Bind USART6 to PG12 and LPUART1 to PD4 for software direction control.
 *
 * @version v1.0 2026-12-13
 *
 * @note Each module connects DE and active-low RE to the same GPIO.
 *
 ******************************************************************************/

#ifndef __RS485_CONFIG_H__
#define __RS485_CONFIG_H__

/********************************** Includes **********************************/

#include "usart.h"                /* CubeMX peripheral declarations           */

/********************************** Includes **********************************/

/*********************************** Defines **********************************/

#define RS485_USART6_UART_HANDLE      huart6      /* USART6 UART handle.      */
#define RS485_USART6_DIR_GPIO_PORT    GPIOG       /* USART6 direction port.   */
#define RS485_USART6_DIR_GPIO_PIN     GPIO_PIN_12 /* USART6 direction pin.    */
#define RS485_USART6_DIR_CLK_ENABLE() __HAL_RCC_GPIOG_CLK_ENABLE()

#define RS485_LPUART1_UART_HANDLE     hlpuart1    /* LPUART1 UART handle.     */
#define RS485_LPUART1_DIR_GPIO_PORT   GPIOD       /* LPUART1 direction port.  */
#define RS485_LPUART1_DIR_GPIO_PIN    GPIO_PIN_4  /* LPUART1 direction pin.   */
#define RS485_LPUART1_DIR_CLK_ENABLE() __HAL_RCC_GPIOD_CLK_ENABLE()

/*********************************** Defines **********************************/

#endif  /* __RS485_CONFIG_H__ */
