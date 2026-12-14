/*******************************************************************************
 * Copyright (C) 2026 Li Zhiqiu.
 * SPDX-License-Identifier: MIT
 *
 * @file debug.c
 *
 * @par dependencies
 * - debug.h
 * - stdarg.h
 * - stdint.h
 * - stdio.h
 * - stm32h7xx_hal.h
 *
 * @author Jace | Development Dept. | JesMicro
 *
 * @brief Retarget both cores' standard output to USART1.
 *
 * Processing flow:
 *
 * Acquire HSEM1 before formatting a record. Send bytes through the generated
 * _write hook, flush stdout and wait for the last stop bit before unlocking.
 *
 * @version v1.0 2026-12-14
 *
 * @note 1 tab == 4 spaces! Only CM7 configures the UART and its pins.
 *
 ******************************************************************************/

/********************************** Includes **********************************/

#include "debug.h"                /* Module header                            */

#include <stdarg.h>               /* C standard library                       */
#include <stdint.h>
#include <stdio.h>

#include "stm32h7xx_hal.h"        /* MCU SDK / HAL                            */

/********************************** Includes **********************************/

/********************************** Defines ***********************************/

#define DEBUG_LOCK_TIMEOUT_MS (100U)  /* Maximum wait for the other core.     */
#define DEBUG_TX_TIMEOUT_MS     (5U)  /* Maximum wait for one UART flag.      */

/********************************** Defines ***********************************/

/********************************* Variables **********************************/

/* CubeMX's weak _write ignores the return value of __io_putchar. */
static uint8_t sg_tx_failed = 0U;

/********************************* Variables **********************************/

/**************************** Function Definitions ****************************/

/**
 * @brief Poll a USART1 transmit flag with a wrap-safe tick timeout.
 * @param[in] flag : Transmit register empty or transmission complete flag.
 * @retval  0 The requested flag is set.
 * @retval -1 Invalid flag, unavailable transmitter or timeout.
 */
static int Debug_WaitForFlag(const uint32_t flag)
{
    if (((USART_ISR_TXE_TXFNF != flag) && (USART_ISR_TC != flag)) ||
        !__HAL_RCC_USART1_IS_CLK_ENABLED() ||
        (0U == (USART1->ISR & USART_ISR_TEACK)))
    {
        return -1;
    }

    const uint32_t start = HAL_GetTick();
    while (0U == (USART1->ISR & flag))
    {
        if ((HAL_GetTick() - start) >= DEBUG_TX_TIMEOUT_MS)
        {
            return -1;
        }
    }

    return 0;
}

/**
 * @brief Write one byte for the generated _write hook in each image.
 * @param[in] ch : Any int, converted to an unsigned byte as for putchar.
 * @return The byte written to TDR or EOF on failure.
 */
int __io_putchar(int ch)
{
    const int result = Debug_WaitForFlag(USART_ISR_TXE_TXFNF);
    if (0 != result)
    {
        sg_tx_failed = 1U;
        return EOF;
    }

    USART1->TDR = (uint8_t)ch;
    return (uint8_t)ch;
}

/**
 * @brief Serialize one formatted record, including all newlib writes.
 *
 * @param[in] p_format : Valid printf format string.
 * @param[in] ...      : Arguments matching the format specifiers.
 *
 * @return Character count on success, zero if disabled, negative on failure.
 *
 * @note Use only from the main loop with the HAL tick running. Never log
 *       from an interrupt that could preempt the current semaphore owner.
 */
int Debug_Printf(const char *p_format, ...)
{
#if DEBUG_LOG_ENABLE
    /************** 1. Check calling context **************/
    if ((NULL == p_format) || (0U != __get_IPSR()) ||
        (0U != __get_PRIMASK()) || (0U != __get_BASEPRI()) ||
        (0U != __get_FAULTMASK()) || !__HAL_RCC_HSEM_IS_CLK_ENABLED())
    {
        return -1;
    }

    /*************** 2. Acquire the TX lock ***************/
    const uint32_t start = HAL_GetTick();
    while (HAL_OK != HAL_HSEM_FastTake(DEBUG_HSEM_ID))
    {
        if ((HAL_GetTick() - start) >= DEBUG_LOCK_TIMEOUT_MS)
        {
            return -1;
        }
    }
    __DMB();

    /************** 3. Send the entire record *************/
    sg_tx_failed = 0U;

    va_list args;
    va_start(args, p_format);
    const int count = vprintf(p_format, args);
    va_end(args);

    const int flush_result = fflush(stdout);
    const int tx_result    = Debug_WaitForFlag(USART_ISR_TC);

    /*************** 4. Release the TX lock ***************/
    __DMB();
    HAL_HSEM_Release(DEBUG_HSEM_ID, 0U);

    if ((count < 0) || (0 != flush_result) || (0 != tx_result) ||
        (0U != sg_tx_failed))
    {
        return -1;
    }

    return count;
#else
    (void)p_format;
    return 0;
#endif  /* DEBUG_LOG_ENABLE */
}

/**************************** Function Definitions ****************************/
