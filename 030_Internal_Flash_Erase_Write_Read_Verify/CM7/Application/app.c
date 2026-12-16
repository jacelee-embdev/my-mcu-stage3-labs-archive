/*******************************************************************************
 * Copyright (C) 2026 JesMicro.
 *
 * All Rights Reserved.
 *
 * @file app.c
 *
 * @par dependencies
 * - app.h
 * - stdint.h
 * - stdio.h
 * - stm32h7xx_hal.h
 *
 * @author Jace | Development Dept. | JesMicro
 *
 * @brief Implements the STM32H757 CM7 internal Flash write and read test.
 *
 * Processing flow:
 *
 * Check the CM7 image boundary and Flash bank mapping before unlocking Flash.
 * Erase Bank 1 sector 7 and check that the first 32 bytes read as 0xFF.
 * Program one 256-bit Flash word and lock Flash again.
 * Compare all eight 32-bit values with the test pattern and report each
 * result over USART1.
 *
 * @version v1.0 2026-12-16
 *
 * @note 1 tab == 4 spaces!
 *
 ******************************************************************************/

/********************************** Includes **********************************/

#include "app.h"                   /* Module header                           */

#include <stdint.h>                /* C standard library                      */
#include <stdio.h>

#include "stm32h7xx_hal.h"         /* MCU SDK / HAL                           */

/********************************** Includes **********************************/

/********************************** Defines ***********************************/

#define APP_FLASH_SECTOR (FLASH_SECTOR_7)  /* Last sector of Bank 1.          */
#define APP_FLASH_WORDS  (FLASH_NB_32BITWORD_IN_FLASHWORD)
#define APP_FLASH_ADDR                                                        \
    (FLASH_BANK1_BASE + (APP_FLASH_SECTOR * FLASH_SECTOR_SIZE))

/********************************** Defines ***********************************/

/********************************* Declaring **********************************/

/* End of the CM7 Flash load image, provided by stm32h757xx_flash_CM7.ld. */
extern const uint8_t __data_source_end[];

/********************************* Declaring **********************************/

/**************************** Function Definitions ****************************/

/**
 * @brief Discard cached data for the 32-byte Flash word before reading it.
 */
static void App_InvalidateFlashCache(void)
{
    if (0U != (SCB->CCR & SCB_CCR_DC_Msk))
    {
        SCB_InvalidateDCache_by_Addr((void *)APP_FLASH_ADDR,
                                    APP_FLASH_WORDS * sizeof(uint32_t));
    }
}

/**
 * @brief Run a single destructive write/read test and report it over USART1.
 */
void App_FlashWriteReadTest(void)
{
    const uint32_t write_data[APP_FLASH_WORDS] =
    {
        0x12345678U, 0x11223344U, 0x55667788U, 0xAABBCCDDU,
        0x87654321U, 0xABCDEF01U, 0x13572468U, 0x24681357U
    };
    const volatile uint32_t * const p_flash =
        (const volatile uint32_t *)APP_FLASH_ADDR;

    FLASH_EraseInitTypeDef erase        =        {0};
    HAL_StatusTypeDef      status       =  HAL_ERROR;
    uint32_t               sector_error = UINT32_MAX;
    uint32_t               mismatches   =         0U;

    /************** 1. Check the test region **************/
    printf("\r\nFlash test | Bank 1 | Sector %lu | 0x%08lX\r\n",
           (unsigned long)APP_FLASH_SECTOR, (unsigned long)APP_FLASH_ADDR);
    if ((uintptr_t)__data_source_end > APP_FLASH_ADDR ||
        0U != (FLASH->OPTCR & FLASH_OPTCR_SWAP_BANK))
    {
        printf("FAIL: CM7 image overlaps test sector or banks swapped.\r\n");
        return;
    }

    /****************** 2. Unlock Flash *******************/
    status = HAL_FLASH_Unlock();
    if (HAL_OK != status)
    {
        printf("FAIL: Flash unlock, status=%d\r\n", (int)status);
        goto lock_flash;
    }
    printf("Flash unlock OK\r\n");

    /**************** 3. Erase one sector *****************/
    erase.TypeErase    = FLASH_TYPEERASE_SECTORS;
    erase.Banks        =            FLASH_BANK_1;
    erase.Sector       =        APP_FLASH_SECTOR;
    erase.NbSectors    =                      1U;
    erase.VoltageRange =   FLASH_VOLTAGE_RANGE_3;

    status = HAL_FLASHEx_Erase(&erase, &sector_error);
    if (HAL_OK != status)
    {
        printf("FAIL: erase, sector=0x%08lX, error=0x%08lX\r\n",
               (unsigned long)sector_error,
               (unsigned long)HAL_FLASH_GetError());
        goto lock_flash;
    }

    App_InvalidateFlashCache();
    for (uint32_t i = 0U; i < APP_FLASH_WORDS; i++)
    {
        const uint32_t erased = p_flash[i];

        if (UINT32_MAX != erased)
        {
            printf("FAIL: erase check at 0x%08lX, read=0x%08lX\r\n",
                   (unsigned long)&p_flash[i], (unsigned long)erased);
            status = HAL_ERROR;
            goto lock_flash;
        }
    }
    printf("Flash erase OK, read=0x%08lX\r\n", (unsigned long)p_flash[0]);

    /************* 4. Program one Flash word **************/
    /* The H757 HAL takes the address of eight consecutive 32-bit words. */
    status = HAL_FLASH_Program(FLASH_TYPEPROGRAM_FLASHWORD, APP_FLASH_ADDR,
                               (uint32_t)write_data);
    if (HAL_OK != status)
    {
        printf("FAIL: program, error=0x%08lX\r\n",
               (unsigned long)HAL_FLASH_GetError());
    }
    else
    {
        printf("Flash program OK\r\n");
    }

    /************* 5. Lock on every exit path *************/
lock_flash:
    if (HAL_OK != HAL_FLASH_Lock())
    {
        printf("FAIL: Flash lock\r\n");
        return;
    }
    printf("Flash lock OK\r\n");
    if (HAL_OK != status)
    {
        return;
    }

    /*************** 6. Verify all 32 bytes ***************/
    App_InvalidateFlashCache();
    printf("Address      Write       Read        Result\r\n");
    for (uint32_t i = 0U; i < APP_FLASH_WORDS; i++)
    {
        const uint32_t read_data = p_flash[i];

        if (write_data[i] != read_data)
        {
            mismatches++;
        }
        printf("0x%08lX   %08lX    %08lX    %s\r\n",
               (unsigned long)&p_flash[i], (unsigned long)write_data[i],
               (unsigned long)read_data,
               (write_data[i] == read_data) ? "PASS" : "FAIL");
    }
    printf("Flash Write Read Test %s\r\n\r\n",
           (0U == mismatches) ? "PASS" : "FAIL");
}

/**************************** Function Definitions ****************************/
