/*******************************************************************************
 * Copyright (C) 2026 Li Zhiqiu.
 * SPDX-License-Identifier: MIT
 *
 * @file debug.h
 *
 * @par dependencies
 * - No external headers required.
 *
 * @author Jace | Development Dept. | JesMicro
 *
 * @brief Declares the USART1 logging interface shared by CM7 and CM4.
 *
 * Processing flow:
 *
 * CM7 reserves HSEM1 before waking CM4 and releases it after USART1 setup.
 * Both cores call Debug_Printf once per record from their main loops.
 *
 * @version v1.0 2026-12-14
 *
 * @note 1 tab == 4 spaces! Direct printf calls bypass the inter-core lock.
 *
 ******************************************************************************/

#ifndef __COMMON_DEBUG_H__
#define __COMMON_DEBUG_H__

#ifdef __cplusplus
extern "C" {
#endif  /* __cplusplus */

/********************************** Defines ***********************************/

#define DEBUG_HSEM_ID     (1U)    /* USART1 startup and output lock.          */
#ifndef DEBUG_LOG_ENABLE
#define DEBUG_LOG_ENABLE  (1U)    /* Enable Debug_Printf on both cores.       */
#endif  /* DEBUG_LOG_ENABLE */

/********************************** Defines ***********************************/

/********************************* Declaring **********************************/

/**
 * @brief Print one complete record under the inter-core lock.
 *
 * @param[in] p_format : Valid printf format including any desired line ending.
 * @param[in] ...      : Arguments matching the format specifiers.
 *
 * @return Character count on success, zero if disabled, negative on failure.
 *
 * @note Call with the HAL tick running. A timeout may leave a partial record.
 *       The format string and its arguments must remain valid until return.
 */
#if defined(__GNUC__)
__attribute__((format(printf, 1, 2)))
#endif  /* __GNUC__ */
int Debug_Printf(const char *p_format, ...);

/**
 * @brief Supply the byte output hook used by the generated _write function.
 * @param[in] ch : Character to convert to an unsigned byte.
 * @return The transmitted byte or EOF if the transmitter is unavailable.
 * @note Applications should call Debug_Printf to serialize complete records.
 */
int __io_putchar(int ch);

/********************************* Declaring **********************************/

#ifdef __cplusplus
}
#endif  /* __cplusplus */

#endif  /* __COMMON_DEBUG_H__ */
