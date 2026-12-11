/*******************************************************************************
 * Project copyright and license terms are in the root LICENSE file.
 *
 * @file sdnand.c
 *
 * @par dependencies
 * - sdnand.h
 * - stddef.h
 * - stdio.h
 * - string.h
 * - sdmmc.h
 * - bsp_driver_sd.h
 *
 * @author Jace | Development Dept. | JesMicro
 *
 * @brief Implements blocking SD NAND access and diagnostics on SDMMC2.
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

/********************************** Includes **********************************/

#include "sdnand.h"                /* Module header                           */

#include <stddef.h>                /* C standard library                      */
#include <stdio.h>
#include <string.h>

#include "sdmmc.h"                 /* CubeMX peripheral interface             */
#include "bsp_driver_sd.h"         /* FatFs SD driver interface               */

/********************************** Includes **********************************/

/***************************** Private Functions ******************************/

/**
 * @brief Print the logical block count, block size and capacity in MiB.
 */
static void SDNAND_PrintInfo(void)
{
    HAL_SD_CardInfoTypeDef card_info = {0};

    /*************** 1. Read card geometry ****************/
    if (HAL_OK != SDNAND_GetCardInfo(&card_info))
    {
        printf("SD NAND: get card info failed\r\n");
        return;
    }

    /************ 2. Calculate capacity in MiB ************/
    const unsigned long card_capacity_mib =
        (unsigned long)(((uint64_t)card_info.LogBlockNbr *
                         (uint64_t)card_info.LogBlockSize) >> 20U);

    /* Keep the original serial log format. */
    printf("SD NAND: LogBlockNbr=%lu, LogBlockSize=%lu, Capacity=%luMB\r\n",
           (unsigned long)card_info.LogBlockNbr,
           (unsigned long)card_info.LogBlockSize,
           card_capacity_mib);
}

/**
 * @brief Print the first 16 bytes of logical block zero in hexadecimal.
 */
static void SDNAND_ReadSector0Demo(void)
{
    uint8_t sector0[512U] = {0};

    /***************** 1. Read block zero *****************/
    if (HAL_OK != SDNAND_ReadBlocks(sector0, 0U, 1U, 1000U))
    {
        printf("SD NAND: read sector0 failed\r\n");
        return;
    }

    /************ 2. Print the first 16 bytes *************/
    printf("SD NAND sector0[0..15]: ");
    for (uint32_t i = 0U; i < 16U; i++)
    {
        printf("%02X ", (unsigned int)sector0[i]);
    }
    printf("\r\n");
}

/**
 * @brief Compare a test pattern with data read back from the last block.
 *
 * @note Both comparison outcomes lead to a restore attempt. A failed write
 *       or readback returns before the original data can be restored.
 */
static void SDNAND_ReadWriteVerify(void)
{
    HAL_SD_CardInfoTypeDef card_info           = {0};
    uint8_t                backup_data[512U]   = {0};
    uint8_t                write_data[512U]    = {0};
    uint8_t                readback_data[512U] = {0};

    /********** 1. Select the last logical block **********/
    if ((HAL_OK != SDNAND_GetCardInfo(&card_info)) ||
        (card_info.LogBlockNbr < 2U))
    {
        printf("SD NAND verify: invalid card info\r\n");
        return;
    }

    const uint32_t test_sector = card_info.LogBlockNbr - 1U;

    printf("SD NAND verify: test sector=%lu\r\n", (unsigned long)test_sector);

    /*********** 2. Back up the original block ************/
    if (HAL_OK != SDNAND_ReadBlocks(backup_data, test_sector, 1U, 1000U))
    {
        printf("SD NAND verify: backup read failed\r\n");
        return;
    }

    /*********** 3. Write a repeatable pattern ************/
    for (uint32_t i = 0U; i < sizeof(write_data); i++)
    {
        write_data[i] = (uint8_t)((i * 37U + 0x5AU) & 0xFFU);
    }

    if (HAL_OK != SDNAND_WriteBlocks(write_data, test_sector, 1U, 1000U))
    {
        printf("SD NAND verify: write failed\r\n");
        return;
    }

    /************** 4. Read back and compare **************/
    if (HAL_OK != SDNAND_ReadBlocks(readback_data, test_sector, 1U, 1000U))
    {
        printf("SD NAND verify: readback failed\r\n");
        return;
    }

    if (0 == memcmp(write_data, readback_data, sizeof(write_data)))
    {
        printf("SD NAND verify: write/read PASS\r\n");
    }
    else
    {
        printf("SD NAND verify: write/read FAIL\r\n");
    }

    /************ 5. Restore the original data ************/
    if (HAL_OK != SDNAND_WriteBlocks(backup_data, test_sector, 1U, 1000U))
    {
        printf("SD NAND verify: restore failed\r\n");
        return;
    }

    printf("SD NAND verify: restore done\r\n");
}

/***************************** Private Functions ******************************/

/**************************** Function Definitions ****************************/

/** @brief Override the weak FatFs SD read hook and wait for card readiness. */
uint8_t BSP_SD_ReadBlocks(uint32_t *p_data, uint32_t read_addr,
                          uint32_t block_count, uint32_t timeout_ms)
{
    return (HAL_OK == SDNAND_ReadBlocks((uint8_t *)p_data, read_addr,
                                        block_count, timeout_ms))
           ? MSD_OK : MSD_ERROR;
}

/** @brief Override the weak FatFs SD write hook and wait for card readiness. */
uint8_t BSP_SD_WriteBlocks(uint32_t *p_data, uint32_t write_addr,
                           uint32_t block_count, uint32_t timeout_ms)
{
    return (HAL_OK == SDNAND_WriteBlocks((const uint8_t *)p_data, write_addr,
                                         block_count, timeout_ms))
           ? MSD_OK : MSD_ERROR;
}

/**
 * @brief Initialize SDMMC2 and retrieve the cached card information.
 *
 * @retval HAL_OK    The HAL returned the card information.
 * @retval HAL_ERROR The card information query failed.
 *
 * @note CubeMX calls Error_Handler() if HAL_SD_Init() fails.
 *       The information query does not issue a new command to the card.
 */
HAL_StatusTypeDef SDNAND_Init(void)
{
    HAL_SD_CardInfoTypeDef card_info = {0};

    /**************** 1. Initialize SDMMC2 ****************/
    MX_SDMMC2_SD_Init();

    /************* 2. Query card information **************/
    if (HAL_OK != HAL_SD_GetCardInfo(&hsd2, &card_info))
    {
        return HAL_ERROR;
    }

    return HAL_OK;
}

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
                                                                               )
{
    if (NULL == p_card_info)
    {
        return HAL_ERROR;
    }

    return HAL_SD_GetCardInfo(&hsd2, p_card_info);
}

/**
 * @brief Poll the card until it reaches the transfer state.
 *
 * @param[in] timeout_ms : Polling limit in milliseconds.
 *
 * @retval HAL_OK      The card entered the transfer state.
 * @retval HAL_TIMEOUT The elapsed tick count exceeded the limit.
 */
HAL_StatusTypeDef SDNAND_WaitReady(const uint32_t timeout_ms)
{
    const uint32_t tick_start = HAL_GetTick();

    while (HAL_SD_CARD_TRANSFER != HAL_SD_GetCardState(&hsd2))
    {
        if ((HAL_GetTick() - tick_start) > timeout_ms)
        {
            return HAL_TIMEOUT;
        }
    }

    return HAL_OK;
}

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
                                                                               )
{
    /*************** 1. Read logical blocks ***************/
    if (HAL_OK != HAL_SD_ReadBlocks(&hsd2, p_buffer, block_addr,
                                    block_count, timeout_ms))
    {
        return HAL_ERROR;
    }

    /*********** 2. Wait for the transfer state ***********/
    return SDNAND_WaitReady(timeout_ms);
}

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
                                                                               )
{
    /************** 1. Write logical blocks ***************/
    if (HAL_OK != HAL_SD_WriteBlocks(&hsd2, p_buffer, block_addr,
                                     block_count, timeout_ms))
    {
        return HAL_ERROR;
    }

    /*********** 2. Wait for the transfer state ***********/
    return SDNAND_WaitReady(timeout_ms);
}

/**
 * @brief Print card information, inspect block zero and test the last block.
 *
 * @pre SDNAND_Init() succeeded and printf output is configured.
 * @warning The write test temporarily overwrites the last block. A write
 *          error, a readback error or a reset can leave test data on it.
 *          Use expendable media. Each diagnostic prints its own result.
 */
void SDNAND_Test(void)
{
    SDNAND_PrintInfo();
    SDNAND_ReadSector0Demo();
    SDNAND_ReadWriteVerify();
}

/**************************** Function Definitions ****************************/
