/*******************************************************************************
 * Copyright and license: Not recorded in the reference source.
 *
 * @file w5500_demo.c
 *
 * @par dependencies
 * - w5500_demo.h
 * - stdio.h
 * - stm32h7xx_hal.h
 * - wizchip_conf.h
 * - w5500.h
 * - socket.h
 *
 * @author Jace | Development Dept. | JesMicro
 *
 * @brief Implements a W5500 TCP echo server.
 *
 * Processing flow:
 *
 * Initialize GPIO, USART1 and SPI1 before calling W5500Demo_Run().
 * Configure the W5500 with static IPv4 settings and open a TCP listener.
 * Poll socket state, echo received data and reopen a closed listener.
 * Board wiring: PA4 CS, PA5 SCK, PA6 MISO, PA7 MOSI and PB7 reset.
 *
 * @version v1.0 2026-12-13
 *
 * @note 1 tab == 4 spaces!
 *
 ******************************************************************************/

/********************************** Includes **********************************/

#include "w5500_demo.h"                 /* Module header                      */

#include <stdio.h>                      /* C standard library                 */

#include "stm32h7xx_hal.h"              /* MCU SDK / HAL                      */

#include "wizchip_conf.h"               /* Middleware                         */
#include "w5500_port.h"
#include "socket.h"

/********************************** Includes **********************************/

/********************************** Defines ***********************************/

#define W5500_DEMO_SOCKET          (0U)    /* TCP socket index.               */

/********************************** Defines ***********************************/

/**************************** Variable Definitions ****************************/

static const char *sg_p_startup_failure = "demo has not started";
static int         sg_startup_detail    =                      0;

/**************************** Variable Definitions ****************************/

/**************************** Function Definitions ****************************/

/**
 * @brief Read the socket state three times to reduce transient SPI misreads.
 * @param[in] socket_id : W5500 socket index.
 * @return The majority value, or the first reading when all three differ.
 */
static uint8_t W5500Demo_ReadSocketStatus(const uint8_t socket_id)
{
    const uint8_t first_status  = getSn_SR(socket_id);
    const uint8_t second_status = getSn_SR(socket_id);
    const uint8_t third_status  = getSn_SR(socket_id);

    if ((first_status == second_status) || (first_status == third_status))
    {
        return first_status;
    }

    if (second_status == third_status)
    {
        return second_status;
    }

    return first_status;
}

/**
 * @brief Confirm that the socket stays closed across three checks.
 * @param[in] socket_id : W5500 socket index.
 * @retval 1 All checks reported a closed socket.
 * @retval 0 A check reported a different state.
 */
static uint8_t W5500Demo_ConfirmSocketClosed(const uint8_t socket_id)
{
    uint8_t check_index = 0U;

    for (check_index = 0U; check_index < 3U; check_index++)
    {
        if (SOCK_CLOSED != W5500Demo_ReadSocketStatus(socket_id))
        {
            return 0U;
        }

        HAL_Delay(1);
    }

    return 1U;
}

/**
 * @brief Log a socket closure and clear its reported interrupt flags.
 * @param[in] socket_id   : W5500 socket index.
 * @param[in] prev_status : Socket state before closure.
 */
static void W5500Demo_PrintCloseReason(
                                        const uint8_t                 socket_id,
                                        const uint8_t               prev_status
                                                                               )
{
    const uint8_t ir          = getSn_IR(socket_id);
    const uint8_t sir         =            getSIR();
    const uint8_t chip_ir     =             getIR();
    uint8_t       phy_link    =        PHY_LINK_OFF;
    uint8_t       sr_reads[3] =                {0U};

    sr_reads[0] = getSn_SR(socket_id);
    sr_reads[1] = getSn_SR(socket_id);
    sr_reads[2] = getSn_SR(socket_id);

    /****** 1. Report interrupt and status registers ******/
    printf("  prev status: 0x%02X, Sn_IR: 0x%02X (",
           (unsigned)prev_status, (unsigned)ir);
    if (0U == ir)
    {
        printf("none");
    }
    else
    {
        if (ir & Sn_IR_SENDOK)
        {
            printf("SENDOK ");
        }

        if (ir & Sn_IR_TIMEOUT)
        {
            printf("TIMEOUT ");
        }

        if (ir & Sn_IR_RECV)
        {
            printf("RECV ");
        }

        if (ir & Sn_IR_DISCON)
        {
            printf("DISCON ");
        }

        if (ir & Sn_IR_CON)
        {
            printf("CON ");
        }
    }

    printf(")\r\n");
    printf("  Sn_SR reads: 0x%02X 0x%02X 0x%02X, "
           "SIR: 0x%02X, IR: 0x%02X\r\n",
           (unsigned)sr_reads[0], (unsigned)sr_reads[1],
           (unsigned)sr_reads[2], (unsigned)sir, (unsigned)chip_ir);

    /********** 2. Report physical link status ***********/
    if (0 == ctlwizchip(CW_GET_PHYLINK, (void *)&phy_link))
    {
        printf("  PHY link: %s\r\n",
               (PHY_LINK_ON == phy_link) ? "up" : "down");
    }

    /****** 3. Report likely causes and clear flags *******/
    if (ir & Sn_IR_TIMEOUT)
    {
        printf("  hint: TCP timeout, likely failed "
               "connect/handshake\r\n");
    }

    if (ir & Sn_IR_DISCON)
    {
        printf("  hint: peer sent FIN/RST or disconnect\r\n");
    }

    if ((0U == ir) && (SOCK_LISTEN == prev_status))
    {
        printf("  hint: no TCP event flag, likely SPI misread "
               "or very fast state miss\r\n");
    }

    if (0U != ir)
    {
        setSn_IR(socket_id, ir);
    }
}

/**
 * @brief Initialize the W5500 and poll the TCP echo server.
 * @note Returns on startup failure. A successful startup enters the loop.
 */
void W5500Demo_Run(void)
{
    uint8_t rx_buf[256];
    uint16_t listen_port = 0U;
    uint8_t phy_link    = PHY_LINK_OFF;
    uint8_t version     =           0U;
    uint8_t last_status =        0xFFU;
    int     result      =             0;

    /********* 1. Initialize and verify the chip **********/
    printf("\r\n========== W5500 Demo Start ==========\r\n");
    printf("Driver: Wiznet ioLibrary (SPI1 PA4~PA7, RST PB7)\r\n");

    /* Reset the chip and configure socket memory and network parameters. */
    sg_p_startup_failure = "chip initialization has not completed";
    result = W5500_ChipInit(&listen_port);
    if (result != 0)
    {
        sg_p_startup_failure = "W5500 initialization failed";
        sg_startup_detail = result;
        W5500Demo_ReportStartupFailure();
        return;
    }

    version = getVERSIONR();
    printf("W5500 version register: 0x%02X\r\n", (unsigned)version);

    if (0x04U != version)
    {
        sg_p_startup_failure = "VERSIONR check failed (expected 0x04)";
        sg_startup_detail    = (int)version;
        printf("Version check failed, expected 0x04\r\n");
        if (0x00U == version)
        {
            printf("Hint: read 0x00, SPI MISO may be stuck low "
                   "or chip not powered\r\n");
        }
        else if (0xFFU == version)
        {
            printf("Hint: read 0xFF, SPI MISO floating "
                   "or wiring wrong\r\n");
        }

        printf("Check SPI wiring: CS=PA4 SCK=PA5 MISO=PA6 MOSI=PA7 "
               "RST=PB7\r\n");
        return;
    }

    printf("[W5500 INIT] PASS: VERSIONR = 0x04\r\n");

    if ((0 == ctlwizchip(CW_GET_PHYLINK, (void *)&phy_link)) &&
        (PHY_LINK_ON == phy_link))
    {
        printf("[W5500 INIT] PASS: PHY link up\r\n");
    }
    else
    {
        printf("[W5500 INIT] WARN: PHY link down, check Ethernet cable\r\n");
    }

    /************** 2. Open the TCP listener **************/
    printf("[W5500 INIT] Open socket 0\r\n");
    result = socket(W5500_DEMO_SOCKET, Sn_MR_TCP, listen_port, 0);
    if (W5500_DEMO_SOCKET != result)
    {
        sg_p_startup_failure = "open socket 0 failed";
        sg_startup_detail    = result;
        W5500Demo_ReportStartupFailure();
        return;
    }

    printf("[W5500 INIT] PASS: socket open\r\n");
    printf("[W5500 INIT] Start TCP listen\r\n");
    result = listen(W5500_DEMO_SOCKET);
    if (SOCK_OK != result)
    {
        sg_p_startup_failure = "TCP listen failed";
        sg_startup_detail    = result;
        W5500Demo_ReportStartupFailure();
        return;
    }

    printf("TCP server listening\r\n");
    printf("======================================\r\n");

    /****************** 3. Poll and echo ******************/
    while (1)
    {
        uint8_t status = W5500Demo_ReadSocketStatus(W5500_DEMO_SOCKET);

        /** 3.1 Track state changes ***/
        if (status != last_status)
        {
            switch (status)
            {
                case SOCK_LISTEN:
                    printf("Socket status: LISTEN\r\n");
                    break;

                case SOCK_ESTABLISHED:
                    printf("Socket status: ESTABLISHED\r\n");
                    if (getSn_IR(W5500_DEMO_SOCKET) & Sn_IR_CON)
                    {
                        setSn_IR(W5500_DEMO_SOCKET, Sn_IR_CON);
                    }
                    break;

                case SOCK_SYNRECV:
                    printf("Socket status: SYN_RECV "
                           "(incoming connect)\r\n");
                    break;

                case SOCK_CLOSE_WAIT:
                    printf("Socket status: CLOSE_WAIT\r\n");
                    break;

                case SOCK_CLOSED:
                    /* Reopen only after confirming the closed state. */
                    if (!W5500Demo_ConfirmSocketClosed(W5500_DEMO_SOCKET))
                    {
                        status = W5500Demo_ReadSocketStatus(W5500_DEMO_SOCKET);
                        break;
                    }

                    printf("Socket status: CLOSED, reopening...\r\n");
                    W5500Demo_PrintCloseReason(W5500_DEMO_SOCKET, last_status);
                    socket(W5500_DEMO_SOCKET, Sn_MR_TCP,
                           listen_port, 0);
                    listen(W5500_DEMO_SOCKET);
                    break;

                default:
                    printf("Socket status: 0x%02X\r\n",
                           (unsigned)status);
                    break;
            }

            last_status = status;
        }

        /*** 3.2 Echo received data ***/
        if (SOCK_ESTABLISHED == status)
        {
            int32_t recv_len = getSn_RX_RSR(W5500_DEMO_SOCKET);

            if (recv_len > 0)
            {
                if ((uint32_t)recv_len > sizeof(rx_buf))
                {
                    recv_len = (int32_t)sizeof(rx_buf);
                }

                recv_len = recv(W5500_DEMO_SOCKET, rx_buf, (uint16_t)recv_len);
                if (recv_len > 0)
                {
                    const int32_t sent = send(W5500_DEMO_SOCKET, rx_buf,
                                              (uint16_t)recv_len);
                    if (sent < 0)
                    {
                        printf("Echo failed (%ld)\r\n", (long)sent);
                    }
                    else
                    {
                        printf("Received %ld bytes, sent %ld bytes\r\n",
                               (long)recv_len, (long)sent);
                    }
                }
            }
        }

        HAL_Delay(10);
    }
}

/**
 * @brief Repeat the last failure after startup returns to main.
 */
void W5500Demo_ReportStartupFailure(void)
{
    printf("[W5500 INIT] FAIL: %s, detail=%d (0x%02X)\r\n",
           sg_p_startup_failure, sg_startup_detail,
           (unsigned)(uint8_t)sg_startup_detail);
}

/**************************** Function Definitions ****************************/
