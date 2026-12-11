/*******************************************************************************
 * Project copyright and license terms are in the root LICENSE file.
 *
 * @file sdnand.h
 *
 * @par dependencies
 * - stdint.h
 * - stm32h7xx_hal.h
 *
 * @author Jace | Development Dept. | JesMicro
 *
 * @brief Declares blocking SD NAND access and diagnostics on SDMMC2.
 *
 * Processing flow:
 *
 * Call SDNAND_Init() once after configuring the system clock.
 * Query card geometry and transfer logical blocks as needed.
 * Run SDNAND_Test() only on media suitable for a write test.
 *
 * @version v1.0.0
 *
 * @note 1 tab == 4 spaces. The test writes to the last logical block.
 *
 ******************************************************************************/

#ifndef __SDNAND_H__
#define __SDNAND_H__

/********************************** Includes **********************************/

#include <stdint.h>                /* C standard library                      */

#include "stm32h7xx_hal.h"         /* MCU SDK / HAL                           */

/********************************** Includes **********************************/

#ifdef __cplusplus
extern "C" {
#endif  /* __cplusplus */

/********************************* Declaring **********************************/

/**
 * @brief Initialize SDMMC2 and retrieve the cached card information.
 *
 * @retval HAL_OK    The HAL returned the card information.
 * @retval HAL_ERROR The card information query failed.
 *
 * @note CubeMX calls Error_Handler() if HAL_SD_Init() fails.
 *       The information query does not issue a new command to the card.
 */
HAL_StatusTypeDef SDNAND_Init(void);

/**
 * @brief Copy the card information stored in the SDMMC2 handle.
 *
 * @param[out] p_card_info : Destination for the card geometry and type.
 *
 * @retval HAL_OK    The card information was copied.
 * @retval HAL_ERROR The pointer is NULL or the HAL query failed.
 */
HAL_StatusTypeDef SDNAND_GetCardInfo(
                                    HAL_SD_CardInfoTypeDef * const  p_card_info
                                                                              );

/**
 * @brief Poll the card until it reaches the transfer state.
 *
 * @param[in] timeout_ms : Polling limit in milliseconds.
 *
 * @retval HAL_OK      The card entered the transfer state.
 * @retval HAL_TIMEOUT The elapsed tick count exceeded the limit.
 */
HAL_StatusTypeDef SDNAND_WaitReady(const uint32_t timeout_ms);

/**
 * @brief Read consecutive logical blocks and wait for the card.
 *
 * @param[out] p_buffer    : Destination for block_count * 512 bytes.
 * @param[in]  block_addr  : First logical block address.
 * @param[in]  block_count : Number of consecutive blocks.
 * @param[in]  timeout_ms  : Timeout in milliseconds for each phase.
 *
 * @retval HAL_OK      The transfer finished and the card is ready.
 * @retval HAL_ERROR   The HAL transfer failed or timed out.
 * @retval HAL_TIMEOUT The subsequent wait for the card timed out.
 */
HAL_StatusTypeDef SDNAND_ReadBlocks(
                                    uint8_t * const                    p_buffer,
                                    const uint32_t                   block_addr,
                                    const uint32_t                  block_count,
                                    const uint32_t                   timeout_ms
                                                                              );

/**
 * @brief Write consecutive logical blocks and wait for the card.
 *
 * @param[in]  p_buffer    : Source for block_count * 512 bytes.
 * @param[in]  block_addr  : First logical block address.
 * @param[in]  block_count : Number of consecutive blocks.
 * @param[in]  timeout_ms  : Timeout in milliseconds for each phase.
 *
 * @retval HAL_OK      The transfer finished and the card is ready.
 * @retval HAL_ERROR   The HAL transfer failed or timed out.
 * @retval HAL_TIMEOUT The subsequent wait for the card timed out.
 */
HAL_StatusTypeDef SDNAND_WriteBlocks(
                                    const uint8_t * const              p_buffer,
                                    const uint32_t                   block_addr,
                                    const uint32_t                  block_count,
                                    const uint32_t                   timeout_ms
                                                                              );

/**
 * @brief Print card information, inspect block zero and test the last block.
 *
 * @pre SDNAND_Init() succeeded and printf output is configured.
 * @warning The write test temporarily overwrites the last block. A write
 *          error, a readback error or a reset can leave test data on it.
 *          Use expendable media. Each diagnostic prints its own result.
 */
void SDNAND_Test(void);

/********************************* Declaring **********************************/

#ifdef __cplusplus
}
#endif  /* __cplusplus */

#endif  /* __SDNAND_H__ */
