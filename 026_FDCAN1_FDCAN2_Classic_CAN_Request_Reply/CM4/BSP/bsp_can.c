/*******************************************************************************
 * Copyright (C) 2026 Li Zhiqiu.
 * SPDX-License-Identifier: MIT
 *
 * @file bsp_can.c
 *
 * @par dependencies
 * - bsp_can.h
 * - stdint.h
 * - fdcan.h
 * - can_link.h
 * - debug.h
 *
 * @author Jace | Development Dept. | JesMicro
 *
 * @brief Implement the CM4 FDCAN2 responder.
 *
 * Processing flow:
 *
 * Check each request and echo its eight bytes under the reply ID.
 * Leave all logging and transmission in the main loop.
 *
 * @version v1.0 2026-12-14
 *
 * @note 1 tab == 4 spaces! Use the shared USART1 logger outside IT0.
 *
 ******************************************************************************/

/********************************** Includes **********************************/

#include "bsp_can.h"              /* Module header                            */

#include <stdint.h>               /* C standard library                       */

#include "fdcan.h"                /* MCU SDK / HAL                            */

#include "can_link.h"             /* User modules                             */
#include "debug.h"

/********************************** Includes **********************************/

/**************************** Function Definitions ****************************/

/**
 * @brief Accept request frames on FDCAN2.
 * @return Zero when ready or a negative link setup error.
 */
int BSP_CAN_Init(void)
{
    const int status = CANLink_Init(&hfdcan2, CAN_REQUEST_ID);
    if (0 == status)
    {
        Debug_Printf("[CM4] FDCAN2 ready, waiting for requests\r\n");
    }
    return status;
}

/**
 * @brief Validate a request, echo its payload once and report both IDs.
 * @note Queue the reply before printing to avoid adding UART latency.
 */
void BSP_CAN_Process(void)
{
    /***** 1. Check the previous reply and read FIFO0 *****/
    const int tx_status = CANLink_CheckTx();
    if (0 != tx_status)
    {
        Debug_Printf("[CM4] TX timeout (%d)\r\n", tx_status);
    }

    can_payload_t request   = {0};
    const int     rx_status = CANLink_Receive(&request);

    if (0 == rx_status)
    {
        return;
    }
    if (rx_status < 0)
    {
        Debug_Printf("[CM4] RX error (%d)\r\n", rx_status);
        return;
    }

    /********* 2. Reply only to an intact request *********/
    if (request.inverse != ~request.sequence)
    {
        Debug_Printf("[CM4] Invalid request seq=%lu\r\n",
                     (unsigned long)request.sequence);
        return;
    }

    const int status = CANLink_Send(CAN_REPLY_ID, &request);
    if (0 != status)
    {
        Debug_Printf("[CM4] Reply failed (%d) seq=%lu\r\n",
                     status, (unsigned long)request.sequence);
        return;
    }

    Debug_Printf("[CM4] RX 0x%03X seq=%lu -> TX 0x%03X queued\r\n",
                 (unsigned int)CAN_REQUEST_ID, (unsigned long)request.sequence,
                 (unsigned int)CAN_REPLY_ID);
}

/**************************** Function Definitions ****************************/
