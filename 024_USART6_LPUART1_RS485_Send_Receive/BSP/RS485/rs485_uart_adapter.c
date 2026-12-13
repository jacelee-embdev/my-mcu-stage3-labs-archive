/*******************************************************************************
 * Project copyright (c) 2026 Li Zhiqiu. See the project LICENSE.
 *
 * @file rs485_uart_adapter.c
 *
 * @par dependencies
 * - rs485.h
 * - stdint.h
 * - uart_device.h
 *
 * @author Jace | Development Dept. | JesMicro
 *
 * @brief Adapts the RS-485 driver to the UART device interface.
 *
 * Processing flow:
 *
 * Expose initialization, send, receive, and flush callbacks under "rs485".
 *
 * @version v1.0 2026-12-13
 *
 * @note The adapter uses USART6. Initialization changes only its baud rate.
 *
 ******************************************************************************/

/********************************** Includes **********************************/

#include "rs485.h"                /* Module header                            */

#include <stdint.h>               /* C standard library                       */

#include "uart_device.h"          /* User modules                             */

/********************************** Includes **********************************/

/**************************** Function Definitions ****************************/

/**
 * @brief Apply the requested baud rate for the UART device.
 *
 * @param[in] p_device  : UART device context, unused.
 * @param[in] baud_rate : Requested baud rate in bits per second.
 * @param[in] parity    : Unused, parity comes from the peripheral setup.
 * @param[in] data_bits : Unused, data bits come from the peripheral setup.
 * @param[in] stop_bits : Unused, stop bits come from the peripheral setup.
 * @return Result from RS485_SetBaudRate().
 */
static int RS485_UartInit(
                                    struct UART_Device * const         p_device,
                                    const int                         baud_rate,
                                    const char                           parity,
                                    const int                         data_bits,
                                    const int                         stop_bits
                                                                               )
{
    (void)p_device;
    (void)parity;
    (void)data_bits;
    (void)stop_bits;

    return RS485_SetBaudRate(RS485_PORT_USART6, (uint32_t)baud_rate);
}

/**
 * @brief Send bytes through the RS-485 driver.
 *
 * @param[in] p_device     : UART device context, unused.
 * @param[in] p_data       : Transmit buffer.
 * @param[in] length_bytes : Byte count, converted to the driver's 16-bit size.
 * @param[in] timeout_ms   : Timeout in milliseconds.
 * @retval 0  All bytes were sent.
 * @retval -1 The driver reported an error or timeout.
 */
static int RS485_UartSend(
                                    struct UART_Device * const         p_device,
                                    uint8_t * const                      p_data,
                                    const uint32_t                 length_bytes,
                                    const int                        timeout_ms
                                                                               )
{
    (void)p_device;

    const int result = RS485_Send(RS485_PORT_USART6, p_data,
                                  (uint16_t)length_bytes,
                                  (uint32_t)timeout_ms);
    return (0 == result) ? 0 : -1;
}

/**
 * @brief Read one byte through the RS-485 driver.
 *
 * @param[in]  p_device   : UART device context, unused.
 * @param[out] p_data     : Destination byte.
 * @param[in]  timeout_ms : Timeout in milliseconds.
 * @return Result from RS485_ReceiveByte().
 */
static int RS485_UartReceiveByte(
                                    struct UART_Device * const         p_device,
                                    uint8_t * const                      p_data,
                                    const int                        timeout_ms
                                                                               )
{
    (void)p_device;

    return RS485_ReceiveByte(RS485_PORT_USART6, p_data, (uint32_t)timeout_ms);
}

/**
 * @brief Drain the RS-485 receive buffer.
 *
 * @param[in] p_device : UART device context, unused.
 * @return Number of bytes drained.
 */
static int RS485_UartFlush(struct UART_Device * const p_device)
{
    (void)p_device;

    return RS485_Flush(RS485_PORT_USART6);
}

/**************************** Function Definitions ****************************/

/*********************************** Defines **********************************/

struct UART_Device g_rs485_dev =
{
    "rs485",
    RS485_UartInit,
    RS485_UartSend,
    RS485_UartReceiveByte,
    RS485_UartFlush,
};

/*********************************** Defines **********************************/
