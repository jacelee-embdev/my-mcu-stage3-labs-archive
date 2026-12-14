/*******************************************************************************
 * Copyright (C) 2026 Li Zhiqiu.
 * SPDX-License-Identifier: MIT
 *
 * @file can_link.h
 *
 * @par dependencies
 * - stdint.h
 * - stm32h7xx_hal.h
 *
 * @author Jace | Development Dept. | JesMicro
 *
 * @brief Declare the classic CAN link used by both firmware images.
 *
 * Processing flow:
 *
 * Start one local controller, service its transmit deadline and read
 * complete frames from FIFO0 in the foreground.
 *
 * @version v1.0 2026-12-14
 *
 * @note 1 tab == 4 spaces! Each core owns a separate instance.
 *
 ******************************************************************************/

#ifndef __COMMON_CAN_LINK_H__
#define __COMMON_CAN_LINK_H__

/********************************** Includes **********************************/

#include <stdint.h>               /* C standard library                       */

#include "stm32h7xx_hal.h"        /* MCU SDK / HAL                            */

/********************************** Includes **********************************/

#ifdef __cplusplus
extern "C" {
#endif  /* __cplusplus */

/********************************** Defines ***********************************/

#define CAN_REQUEST_ID   (0x101U)    /* Standard ID sent by CM7.              */
#define CAN_REPLY_ID     (0x102U)    /* Standard ID sent by CM4.              */

/********************************** Defines ***********************************/

/****************************** Type Definitions ******************************/

/* Both cores exchange two little-endian words in one classic CAN frame. */
typedef struct can_payload
{
    uint32_t sequence;
    uint32_t  inverse;
} can_payload_t;  /* Sequence number and its bitwise complement. */

/****************************** Type Definitions ******************************/

/********************************* Declaring **********************************/

/**
 * @brief Enable an exact standard ID filter and start the local controller.
 * @param[in,out] p_can : CubeMX handle with static lifetime.
 * @param[in]     rx_id : Standard identifier to route to FIFO0.
 * @retval  0 Controller started.
 * @retval -1 Invalid argument or link already started.
 * @retval -2 Filter setup failed.
 * @retval -3 Interrupt setup or controller start failed.
 * @note Call once after MX_FDCANx_Init and before any other link function.
 */
int CANLink_Init(FDCAN_HandleTypeDef *p_can, uint32_t rx_id);

/**
 * @brief Queue one eight-byte standard data frame.
 * @param[in] tx_id  : Standard identifier to transmit.
 * @param[in] p_data : Payload copied to message RAM before return.
 * @retval  0 Frame queued in message RAM.
 * @retval -1 Invalid argument, inactive link or pending transmission.
 * @retval -2 HAL could not enqueue the frame.
 */
int CANLink_Send(uint32_t tx_id, const can_payload_t *p_data);

/**
 * @brief Bound the time spent on automatic retransmission.
 * @return Zero normally, -1 on timeout or -2 if cancellation failed.
 * @note Service from the main loop even when the bus is idle.
 */
int CANLink_CheckTx(void);

/**
 * @brief Read one frame from FIFO0 after an interrupt.
 * @param[out] p_data : Destination updated only for a complete valid frame.
 * @return Number of frames copied (zero or one), or a negative error.
 * @retval -1 Invalid destination or inactive link.
 * @retval -2 FIFO0 lost a frame.
 * @retval -3 FIFO0 read failed.
 * @retval -4 Unexpected ID, frame type or length.
 * @note Call from the main loop. The interrupt only signals pending work.
 */
int CANLink_Receive(can_payload_t *p_data);

/********************************* Declaring **********************************/

#ifdef __cplusplus
}
#endif  /* __cplusplus */

#endif  /* __COMMON_CAN_LINK_H__ */
