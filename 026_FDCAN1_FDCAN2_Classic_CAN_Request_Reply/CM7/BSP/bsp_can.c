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
 * @brief Implement the CM7 FDCAN1 requester.
 *
 * Processing flow:
 *
 * Send one numbered request per second and compare all eight returned
 * bytes with the outstanding request before reporting success.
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

/********************************** Defines ***********************************/

#define CAN_REQUEST_PERIOD_MS   (1000U)  /* Interval between requests.        */
#define CAN_REPLY_TIMEOUT_MS     (500U)  /* Response window per request.      */

/********************************** Defines ***********************************/

/********************************* Variables **********************************/

static can_payload_t sg_request   = {0};
static uint32_t      sg_last_tick =  0U;
static uint8_t       sg_waiting   =  0U;

/********************************* Variables **********************************/

/**************************** Function Definitions ****************************/

/**
 * @brief Accept replies on FDCAN1 and allow time for CM4 to start.
 * @return Zero when ready or a negative link setup error.
 */
int BSP_CAN_Init(void)
{
    const int status = CANLink_Init(&hfdcan1, CAN_REPLY_ID);
    if (0 == status)
    {
        sg_last_tick = HAL_GetTick();
        Debug_Printf("[CM7] FDCAN1 ready, request every 1000 ms\r\n");
    }
    return status;
}

/**
 * @brief Send a fresh sequence and its complement under the request ID.
 * @note A FIFO enqueue alone does not establish successful delivery.
 */
static void BSP_CAN_Request(void)
{
    ++sg_request.sequence;
    sg_request.inverse = ~sg_request.sequence;

    const int status = CANLink_Send(CAN_REQUEST_ID, &sg_request);
    if (0 != status)
    {
        Debug_Printf("[CM7] TX failed (%d)\r\n", status);
        return;
    }

    sg_waiting = 1U;
    Debug_Printf("[CM7] TX 0x%03X seq=%lu queued\r\n",
                 (unsigned int)CAN_REQUEST_ID,
                 (unsigned long)sg_request.sequence);
}

/**
 * @brief Match both reply words to the current request.
 * @note A stale or corrupt frame leaves the valid reply window open.
 */
static void BSP_CAN_CheckReply(void)
{
    can_payload_t reply  = {0};
    const int     status = CANLink_Receive(&reply);

    if (status < 0)
    {
        Debug_Printf("[CM7] RX error (%d)\r\n", status);
    }
    else if (1 == status)
    {
        if ((0U == sg_waiting) || (sg_request.sequence != reply.sequence) ||
            (sg_request.inverse != reply.inverse))
        {
            Debug_Printf("[CM7] Unexpected reply seq=%lu\r\n",
                         (unsigned long)reply.sequence);
            return;
        }

        sg_waiting = 0U;
        Debug_Printf("[CM7] RX 0x%03X seq=%lu PASS\r\n",
                     (unsigned int)CAN_REPLY_ID, (unsigned long)reply.sequence);
    }
}

/**
 * @brief Expire old requests before checking replies and scheduling a send.
 * @note Unsigned elapsed times remain valid when the HAL tick wraps.
 */
void BSP_CAN_Process(void)
{
    /*** 1. Distinguish missing ACK from missing reply ****/
    const int      status  = CANLink_CheckTx();
    const uint32_t elapsed = HAL_GetTick() - sg_last_tick;

    if (0 != status)
    {
        sg_waiting = 0U;
        Debug_Printf("[CM7] TX timeout (%d) seq=%lu\r\n",
                     status, (unsigned long)sg_request.sequence);
    }
    else if ((0U != sg_waiting) && (elapsed >= CAN_REPLY_TIMEOUT_MS))
    {
        sg_waiting = 0U;
        Debug_Printf("[CM7] Reply timeout seq=%lu\r\n",
                     (unsigned long)sg_request.sequence);
    }

    /***** 2. Consume replies before the next request *****/
    BSP_CAN_CheckReply();
    if (elapsed >= CAN_REQUEST_PERIOD_MS)
    {
        sg_last_tick = HAL_GetTick();
        BSP_CAN_Request();
    }
}

/**************************** Function Definitions ****************************/
