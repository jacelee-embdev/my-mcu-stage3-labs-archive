/*******************************************************************************
 * Project copyright (c) 2026 Li Zhiqiu. See the project LICENSE.
 *
 * @file rs485.h
 *
 * @par dependencies
 * - stdint.h
 *
 * @author Jace | Development Dept. | JesMicro
 *
 * @brief Declares the two-port RS-485 driver and its UART device adapter.
 *
 * Processing flow:
 *
 * Initialize both UART peripherals, then call RS485_Init().
 * Select a port for each send, receive, or direction control operation.
 *
 * @version v1.0 2026-12-13
 *
 * @note The adapter object uses the UART_Device type from uart_device.h.
 *
 ******************************************************************************/

#ifndef __RS485_H__
#define __RS485_H__

/********************************** Includes **********************************/

#include <stdint.h>               /* C standard library                       */

/********************************** Includes **********************************/

/*********************************** Defines **********************************/

typedef enum rs485_port
{
    RS485_PORT_USART6  = 0, /* USART6 with PG12 direction control.            */
    RS485_PORT_LPUART1 = 1, /* LPUART1 with PD4 direction control.            */
    RS485_PORT_COUNT   = 2  /* Total number of configured ports.              */
} rs485_port_t;  /* RS-485 port identifier */

/*********************************** Defines **********************************/

/********************************** Declaring *********************************/

struct UART_Device;

/** RS-485 UART device registered under the name "rs485". */
extern struct UART_Device g_rs485_dev;

/**
 * @brief Initialize both direction pins in receive mode.
 * @note Initialize USART6 and LPUART1 before calling this function.
 */
void RS485_Init(void);

/**
 * @brief Enable the receiver and release the bus on the selected port.
 * @param[in] port : Port to switch. An invalid identifier is ignored.
 */
void RS485_SetReceiveMode(const rs485_port_t port);

/**
 * @brief Enable the bus driver and disable the receiver on the selected port.
 * @param[in] port : Port to switch. An invalid identifier is ignored.
 */
void RS485_SetTransmitMode(const rs485_port_t port);

/**
 * @brief Reinitialize the UART with a new baud rate.
 *
 * @param[in] port      : Port to reinitialize.
 * @param[in] baud_rate : Baud rate in bits per second.
 * @retval HAL_OK    UART reinitialized and receive mode selected.
 * @retval HAL_ERROR Invalid port or rate, or UART reinitialization failed.
 */
int RS485_SetBaudRate(const rs485_port_t port, const uint32_t baud_rate);

/**
 * @brief Send bytes in blocking mode, then select receive mode.
 *
 * @param[in] port         : Port to transmit on.
 * @param[in] p_data       : Transmit buffer.
 * @param[in] length_bytes : Number of bytes to send.
 * @param[in] timeout_ms   : Timeout passed to the HAL transmit function.
 * @return HAL transmit status, or HAL_ERROR for invalid arguments.
 */
int RS485_Send(
                                    const rs485_port_t                     port,
                                    const uint8_t * const                p_data,
                                    const uint16_t                 length_bytes,
                                    const uint32_t                   timeout_ms
                                                                              );

/**
 * @brief Send a null-terminated string without its terminating null byte.
 *
 * @param[in] port     : Port to transmit on.
 * @param[in] p_string : Null-terminated string, up to UINT16_MAX bytes long.
 * @return Result from RS485_Send(), or HAL_ERROR for invalid arguments.
 */
int RS485_SendString(const rs485_port_t port, const char * const p_string);

/**
 * @brief Select receive mode and read a single byte in blocking mode.
 *
 * @param[in]  port       : Port to receive on.
 * @param[out] p_data     : Destination byte.
 * @param[in]  timeout_ms : Timeout passed to the HAL receive function.
 * @retval 0  A byte was received.
 * @retval -1 Invalid arguments, or reception timed out or failed.
 */
int RS485_ReceiveByte(
                                    const rs485_port_t                     port,
                                    uint8_t * const                      p_data,
                                    const uint32_t                   timeout_ms
                                                                              );

/**
 * @brief Drain received bytes until a read fails or times out.
 * @param[in] port : Port to drain.
 * @return Number of bytes drained, or -1 for an invalid port.
 */
int RS485_Flush(const rs485_port_t port);

/********************************** Declaring *********************************/

#endif  /* __RS485_H__ */
