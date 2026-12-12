/******************************************************************************
 * Copyright (C) 2026 JesMicro.
 *
 * All Rights Reserved.
 *
 * @file usb_vcp.c
 *
 * @par dependencies
 * - usb_vcp.h
 * - usbd_cdc_if.h
 * - stdarg.h
 * - stdio.h
 * - string.h
 *
 * @author Jace | Development Dept. | JesMicro
 *
 * @brief Implements line reception and transmission for the USB virtual COM
 *        port.
 *
 * Processing flow:
 *
 * Feed incoming USB CDC packets to USBVCP_RxHandler(). Read complete lines
 * with USBVCP_GetLine() and send data with USBVCP_Transmit() or
 * USBVCP_Printf().
 *
 * @version V1.0 2026-12-12
 *
 * @note 1 tab == 4 spaces!
 *
 ******************************************************************************/

/****************************** Includes ******************************/
#include "usb_vcp.h"

#include "usbd_cdc_if.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>
/****************************** Includes ******************************/

/****************************** Defines ******************************/
#define USB_VCP_LINE_COMPLETE_FLAG 0x8000U /* Bit 15: line ready to read. */
#define USB_VCP_LINE_CR_FLAG       0x4000U /* Bit 14: CR received. */
#define USB_VCP_LINE_LENGTH_MASK   0x3FFFU /* Bits 13:0: payload length. */
/****************************** Defines ******************************/

/****************************** Variables ******************************/
static uint8_t g_usb_line_buffer[USB_VCP_RX_BUFFER_SIZE]; /* Line payload. */
static uint16_t g_usb_line_state;                        /* Flags and length. */
static uint8_t g_usb_printf_buffer[USB_VCP_RX_BUFFER_SIZE]; /* Format buffer. */
/****************************** Variables ******************************/

/************************ Function Definitions ************************/

/**
 * @brief Clears the receive flags and payload length.
 */
void USBVCP_Init(void)
{
    g_usb_line_state = 0U;
}

/**
 * @brief Feeds incoming bytes to the CRLF line parser.
 *
 * @param[in] p_data Pointer to the received bytes.
 * @param[in] byte_count Number of received bytes.
 */
void USBVCP_RxHandler(uint8_t *p_data, uint32_t byte_count)
{
    /* Variables */
    uint32_t byte_index   = 0U;
    uint8_t received_byte = 0U;
    /* Variables */

    for (byte_index = 0U; byte_index < byte_count; byte_index++)
    {
        received_byte = p_data[byte_index];

        // 1. Keep the completed line until the caller reads it.
        if (0U != (g_usb_line_state & USB_VCP_LINE_COMPLETE_FLAG))
        {
            continue;
        }

        // 2. Complete the line on LF after CR, or discard a malformed line.
        if (0U != (g_usb_line_state & USB_VCP_LINE_CR_FLAG))
        {
            if ('\n' == received_byte)
            {
                g_usb_line_state |= USB_VCP_LINE_COMPLETE_FLAG;
            }
            else
            {
                g_usb_line_state = 0U;
            }
        }
        else if ('\r' == received_byte)
        {
            g_usb_line_state |= USB_VCP_LINE_CR_FLAG;
        }
        else
        {
            // 3. Store payload bytes and discard the line at the buffer limit.
            g_usb_line_buffer[g_usb_line_state & USB_VCP_LINE_LENGTH_MASK] =
                received_byte;
            g_usb_line_state++;

            if ((g_usb_line_state & USB_VCP_LINE_LENGTH_MASK) >=
                (USB_VCP_RX_BUFFER_SIZE - 1U))
            {
                g_usb_line_state = 0U;
            }
        }
    }
}

/**
 * @brief Copies the pending line to the caller and resets the receive state.
 *
 * @param[out] p_line Pointer to the destination buffer.
 * @param[out] p_length Pointer to the received payload length.
 *
 * @return HAL_StatusTypeDef Status of the read.
 * @retval HAL_OK    The line was copied.
 * @retval HAL_BUSY  No complete line is available.
 * @retval HAL_ERROR An output pointer is NULL.
 */
HAL_StatusTypeDef USBVCP_GetLine(uint8_t *p_line, uint16_t *p_length)
{
    uint16_t copy_length = 0U;

    // 1. Validate both outputs and check that a complete line is pending.
    if ((NULL == p_line) || (NULL == p_length))
    {
        return HAL_ERROR;
    }

    if (0U == (g_usb_line_state & USB_VCP_LINE_COMPLETE_FLAG))
    {
        return HAL_BUSY;
    }

    // 2. Copy the payload and release the receive buffer for the next line.
    copy_length = g_usb_line_state & USB_VCP_LINE_LENGTH_MASK;
    (void)memcpy(p_line, g_usb_line_buffer, copy_length);
    *p_length = copy_length;
    g_usb_line_state = 0U;
    return HAL_OK;
}

/**
 * @brief Retries a USB CDC send until it is accepted or times out.
 *
 * @param[in] p_data Pointer to the payload bytes.
 * @param[in] byte_count Number of bytes to send.
 *
 * @return HAL_StatusTypeDef Status of the submission.
 * @retval HAL_OK      USB CDC accepted the transfer.
 * @retval HAL_ERROR   The data pointer is NULL or the length is zero.
 * @retval HAL_TIMEOUT USB CDC did not accept the transfer before the deadline.
 */
HAL_StatusTypeDef USBVCP_Transmit(const uint8_t *p_data, uint16_t byte_count)
{
    uint32_t start_tick = 0U;

    if ((NULL == p_data) || (0U == byte_count))
    {
        return HAL_ERROR;
    }

    // Retry unsuccessful submissions with a 1 ms delay between attempts.
    start_tick = HAL_GetTick();
    while ((HAL_GetTick() - start_tick) < USB_VCP_TX_RETRY_MS)
    {
        if (USBD_OK == CDC_Transmit_FS((uint8_t *)p_data, byte_count))
        {
            return HAL_OK;
        }
        HAL_Delay(1U);
    }

    return HAL_TIMEOUT;
}

/**
 * @brief Formats text in the module buffer and submits it to USB CDC.
 *
 * @param[in] p_format Pointer to a printf-style format string.
 * @param[in] ... Arguments for the format string.
 *
 * @return HAL_StatusTypeDef Status of formatting or submission.
 * @retval HAL_OK      USB CDC accepted the formatted text.
 * @retval HAL_ERROR   The format is NULL or produced no transferable text.
 * @retval HAL_TIMEOUT USB CDC did not accept the text before the deadline.
 */
HAL_StatusTypeDef USBVCP_Printf(const char *p_format, ...)
{
    /* Variables */
    va_list arguments; /* Initialized by va_start() before use. */
    int formatted_length = 0;
    /* Variables */

    if (NULL == p_format)
    {
        return HAL_ERROR;
    }

    // 1. Format the text into the shared buffer.
    va_start(arguments, p_format);
    formatted_length = vsnprintf((char *)g_usb_printf_buffer,
                                 sizeof(g_usb_printf_buffer),
                                 p_format,
                                 arguments);
    va_end(arguments);

    if (formatted_length <= 0)
    {
        return HAL_ERROR;
    }

    // 2. Send only the bytes stored in the buffer, excluding the null byte.
    if ((uint32_t)formatted_length >= sizeof(g_usb_printf_buffer))
    {
        formatted_length = (int)sizeof(g_usb_printf_buffer) - 1;
    }

    return USBVCP_Transmit(g_usb_printf_buffer, (uint16_t)formatted_length);
}
/************************ Function Definitions ************************/
