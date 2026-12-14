/*******************************************************************************
 * Copyright (C) 2026 Li Zhiqiu.
 * SPDX-License-Identifier: MIT
 *
 * @file can_link.c
 *
 * @par dependencies
 * - can_link.h
 * - stddef.h
 * - stdint.h
 * - string.h
 * - stm32h7xx_hal.h
 *
 * @author Jace | Development Dept. | JesMicro
 *
 * @brief Drive one core-local classic CAN interface through the STM32 HAL.
 *
 * Processing flow:
 *
 * Route a single standard ID to FIFO0 and signal arrivals on IT0.
 * Leave frames in hardware until the main loop reads them. Track the
 * last transmit buffer to cancel retries if the peer is disconnected.
 *
 * @version v1.0 2026-12-14
 *
 * @note 1 tab == 4 spaces! The BSP owns all traffic on this controller.
 *
 ******************************************************************************/

/********************************** Includes **********************************/

#include "can_link.h"             /* Module header                            */

#include <stddef.h>               /* C standard library                       */
#include <stdint.h>
#include <string.h>

#include "stm32h7xx_hal.h"        /* MCU SDK / HAL                            */

/********************************** Includes **********************************/

/********************************** Defines ***********************************/

#define CAN_STD_MASK       (0x7FFU)   /* Compare all eleven ID bits.          */
#define CAN_TX_TIMEOUT_MS    (500U)   /* Limit automatic retries.             */
#define CAN_RX_MAX_BYTES      (64U)   /* HAL copies data before DLC checks.   */

/********************************** Defines ***********************************/

/********************************* Variables **********************************/

_Static_assert(sizeof(can_payload_t) == 8U, "CAN payload must be eight bytes");

static FDCAN_HandleTypeDef *sg_p_can = NULL;

static uint32_t sg_rx_id      = 0U;
static uint32_t sg_tx_mask    = 0U;
static uint32_t sg_tx_tick    = 0U;

/* IT0 signals arrivals. The foreground re-arms readiness for queued frames. */
static volatile uint32_t sg_rx_ready = 0U;
static volatile uint32_t sg_rx_lost  = 0U;

/********************************* Variables **********************************/

/**************************** Function Definitions ****************************/

/**
 * @brief Start reception on the one controller owned by this core.
 * @param[in,out] p_can : Initialized CubeMX handle with static lifetime.
 * @param[in]     rx_id : Standard ID accepted by filter zero.
 * @retval  0 Controller started.
 * @retval -1 Invalid argument or link already started.
 * @retval -2 Filter setup failed.
 * @retval -3 Interrupt setup or controller start failed.
 */
int CANLink_Init(FDCAN_HandleTypeDef *p_can, const uint32_t rx_id)
{
    if ((NULL == p_can) || (NULL != sg_p_can) || (rx_id > CAN_STD_MASK))
    {
        return -1;
    }

    /************ 1. Reject unrelated traffic *************/
    const FDCAN_FilterTypeDef filter =
    {
        .IdType       = FDCAN_STANDARD_ID,
        .FilterIndex  = 0U,
        .FilterType   = FDCAN_FILTER_MASK,
        .FilterConfig = FDCAN_FILTER_TO_RXFIFO0,
        .FilterID1    = rx_id,
        .FilterID2    = CAN_STD_MASK
    };

    if ((HAL_OK != HAL_FDCAN_ConfigFilter(p_can, &filter)) ||
        (HAL_OK != HAL_FDCAN_ConfigGlobalFilter(p_can, FDCAN_REJECT,
                                                FDCAN_REJECT,
                                                FDCAN_REJECT_REMOTE,
                                                FDCAN_REJECT_REMOTE)))
    {
        return -2;
    }

    /******** 2. Arm FIFO0 before starting the bus ********/
    const uint32_t events = FDCAN_IT_RX_FIFO0_NEW_MESSAGE |
                            FDCAN_IT_RX_FIFO0_MESSAGE_LOST;
    sg_rx_id = rx_id;
    sg_p_can = p_can;

    if ((HAL_OK != HAL_FDCAN_ActivateNotification(p_can, events, 0U)) ||
        (HAL_OK != HAL_FDCAN_Start(p_can)))
    {
        sg_p_can = NULL;
        return -3;
    }

    return 0;
}

/**
 * @brief Signal FIFO0 activity without blocking or logging in IT0.
 * @param[in] p_can : Controller that generated the interrupt.
 * @param[in] flags : Enabled FIFO0 events reported by HAL.
 */
void HAL_FDCAN_RxFifo0Callback(FDCAN_HandleTypeDef *p_can, uint32_t flags)
{
    if ((NULL == p_can) || (sg_p_can != p_can))
    {
        return;
    }

    if (0U != (flags & FDCAN_IT_RX_FIFO0_MESSAGE_LOST))
    {
        sg_rx_lost = 1U;
    }
    if (0U != (flags & FDCAN_IT_RX_FIFO0_NEW_MESSAGE))
    {
        sg_rx_ready = 1U;
    }
}

/**
 * @brief Consume one pending FIFO entry and verify the frame format.
 * @param[out] p_data : Destination for the eight verified data bytes.
 * @return Number of frames copied (zero or one), or a negative error.
 * @retval -1 Invalid destination or inactive link.
 * @retval -2 FIFO0 lost a frame.
 * @retval -3 FIFO0 read failed.
 * @retval -4 Unexpected ID, frame type or length.
 */
int CANLink_Receive(can_payload_t *p_data)
{
    if ((NULL == sg_p_can) || (NULL == p_data))
    {
        return -1;
    }
    if (0U != sg_rx_lost)
    {
        sg_rx_lost = 0U;
        return -2;
    }
    if (0U == sg_rx_ready)
    {
        return 0;
    }

    /************ 1. Drain one entry per call *************/
    /* Clear first so an interrupt during the read cannot be overwritten. */
    sg_rx_ready = 0U;
    if (0U == HAL_FDCAN_GetRxFifoFillLevel(sg_p_can, FDCAN_RX_FIFO0))
    {
        return 0;
    }

    FDCAN_RxHeaderTypeDef header                 = {0};
    uint8_t               data[CAN_RX_MAX_BYTES] = {0};

    if (HAL_OK != HAL_FDCAN_GetRxMessage(sg_p_can, FDCAN_RX_FIFO0,
                                         &header, data))
    {
        return -3;
    }
    if (0U != HAL_FDCAN_GetRxFifoFillLevel(sg_p_can, FDCAN_RX_FIFO0))
    {
        sg_rx_ready = 1U;
    }

    /********* 2. Check the header before copying *********/
    if ((FDCAN_STANDARD_ID != header.IdType) ||
        (sg_rx_id != header.Identifier) ||
        (FDCAN_DATA_FRAME != header.RxFrameType) ||
        (FDCAN_CLASSIC_CAN != header.FDFormat) ||
        (FDCAN_DLC_BYTES_8 != header.DataLength))
    {
        return -4;
    }

    (void)memcpy(p_data, data, sizeof(*p_data));
    return 1;
}

/**
 * @brief Enqueue one frame and remember its hardware buffer mask.
 * @param[in] tx_id  : Eleven-bit standard transmit identifier.
 * @param[in] p_data : Eight bytes to copy into message RAM.
 * @retval  0 Frame queued in message RAM.
 * @retval -1 Invalid argument, inactive link or pending transmission.
 * @retval -2 HAL could not enqueue the frame.
 */
int CANLink_Send(const uint32_t tx_id, const can_payload_t *p_data)
{
    if ((NULL == sg_p_can) || (NULL == p_data) ||
        (tx_id > CAN_STD_MASK) || (0U != sg_tx_mask))
    {
        return -1;
    }

    const FDCAN_TxHeaderTypeDef header =
    {
        .Identifier          = tx_id,
        .IdType              = FDCAN_STANDARD_ID,
        .TxFrameType         = FDCAN_DATA_FRAME,
        .DataLength          = FDCAN_DLC_BYTES_8,
        .ErrorStateIndicator = FDCAN_ESI_ACTIVE,
        .BitRateSwitch       = FDCAN_BRS_OFF,
        .FDFormat            = FDCAN_CLASSIC_CAN,
        .TxEventFifoControl  = FDCAN_NO_TX_EVENTS,
        .MessageMarker       = 0U
    };

    if (HAL_OK != HAL_FDCAN_AddMessageToTxFifoQ(sg_p_can, &header,
                                                (const uint8_t *)p_data))
    {
        return -2;
    }

    sg_tx_mask = HAL_FDCAN_GetLatestTxFifoQRequestBuffer(sg_p_can);
    sg_tx_tick = HAL_GetTick();
    return 0;
}

/**
 * @brief Cancel a pending frame if the peer has stopped acknowledging it.
 * @return Zero normally, -1 on timeout or -2 on cancellation failure.
 * @note Keep the slot reserved until hardware confirms it is no longer busy.
 */
int CANLink_CheckTx(void)
{
    if (0U == sg_tx_mask)
    {
        return 0;
    }
    if (0U == HAL_FDCAN_IsTxBufferMessagePending(sg_p_can, sg_tx_mask))
    {
        sg_tx_mask = 0U;
        return 0;
    }
    if ((HAL_GetTick() - sg_tx_tick) < CAN_TX_TIMEOUT_MS)
    {
        return 0;
    }

    sg_tx_tick = HAL_GetTick();
    if (HAL_OK != HAL_FDCAN_AbortTxRequest(sg_p_can, sg_tx_mask))
    {
        return -2;
    }
    return -1;
}

/**************************** Function Definitions ****************************/
