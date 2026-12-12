/******************************************************************************
 * Copyright (C) 2026 JesMicro.
 *
 * All Rights Reserved.
 *
 * @file usb_vcp.h
 *
 * @par dependencies
 * - main.h
 * - stdint.h
 *
 * @author Jace | Development Dept. | JesMicro
 *
 * @brief Declares the USB virtual COM port API.
 *
 * Processing flow:
 *
 * Initialize the receive state, feed bytes from the USB CDC receive callback,
 * and read complete CRLF-terminated lines from the application.
 *
 * @version V1.0 2026-12-12
 *
 * @note 1 tab == 4 spaces!
 *
 ******************************************************************************/

#ifndef USB_VCP_H
#define USB_VCP_H

#ifdef __cplusplus
extern "C" {
#endif

/****************************** Includes ******************************/
#include "main.h"

#include <stdint.h>
/****************************** Includes ******************************/

/****************************** Defines ******************************/
#define USB_VCP_RX_BUFFER_SIZE 200U /* Receive buffer capacity in bytes. */
#define USB_VCP_TX_RETRY_MS    200U /* Time limit for CDC submission. */
/****************************** Defines ******************************/

/************************ Function Declarations ************************/

/**
 * @brief Resets the receive state and discards any pending line.
 */
void USBVCP_Init(void);

/**
 * @brief Processes bytes received by the USB CDC callback.
 *
 * The parser stores one complete CRLF-terminated line at a time.
 *
 * @param[in] p_data Pointer to byte_count readable bytes.
 * @param[in] byte_count Number of bytes in this USB CDC packet.
 */
void USBVCP_RxHandler(uint8_t *p_data, uint32_t byte_count);

/**
 * @brief Reads and consumes a complete line.
 *
 * The returned payload excludes CRLF and has no trailing null byte.
 *
 * @param[out] p_line Pointer to a buffer of USB_VCP_RX_BUFFER_SIZE bytes.
 * @param[out] p_length Pointer to the variable that receives the byte count.
 *
 * @return HAL_StatusTypeDef Status of the read.
 * @retval HAL_OK    The line was copied.
 * @retval HAL_BUSY  No complete line is available.
 * @retval HAL_ERROR An output pointer is NULL.
 */
HAL_StatusTypeDef USBVCP_GetLine(uint8_t *p_line, uint16_t *p_length);

/**
 * @brief Submits a byte buffer to USB CDC, retrying on failure.
 *
 * The caller must keep the buffer valid until the USB CDC transfer completes.
 *
 * @param[in] p_data Pointer to the payload to send.
 * @param[in] byte_count Number of payload bytes to send.
 *
 * @return HAL_StatusTypeDef Status of the submission.
 * @retval HAL_OK      USB CDC accepted the transfer.
 * @retval HAL_ERROR   The data pointer is NULL or the length is zero.
 * @retval HAL_TIMEOUT USB CDC did not accept the transfer in time.
 */
HAL_StatusTypeDef USBVCP_Transmit(const uint8_t *p_data, uint16_t byte_count);

/**
 * @brief Formats text and submits it to USB CDC.
 *
 * Text beyond the capacity of the internal buffer is truncated.
 *
 * @param[in] p_format Pointer to a printf-style format string.
 * @param[in] ... Arguments for the format string.
 *
 * @return HAL_StatusTypeDef Status of formatting or submission.
 * @retval HAL_OK      USB CDC accepted the formatted text.
 * @retval HAL_ERROR   The format is NULL or produced no transferable text.
 * @retval HAL_TIMEOUT USB CDC did not accept the transfer in time.
 */
HAL_StatusTypeDef USBVCP_Printf(const char *p_format, ...);

/************************ Function Declarations ************************/

#ifdef __cplusplus
}
#endif

#endif /* End of USB_VCP_H */
