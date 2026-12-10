/*******************************************************************************
 * Copyright (C) 2026 JesMicro.
 *
 * All Rights Reserved.
 *
 * @file mpu.c
 *
 * @par dependencies
 * - mpu.h
 * - stdint.h
 * - stm32h7xx_hal.h
 *
 * @author Jace | Development Dept. | JesMicro
 *
 * @brief Defines the BSP MPU configuration for internal and external RAM.
 *
 * Processing flow:
 *
 * Configure each memory region and restore the privileged background map.
 *
 * @version V1.0 2026-12-10
 *
 * @note 1 tab == 4 spaces!
 *
 ******************************************************************************/

/********************************** Includes **********************************/

#include "mpu.h"                /* Module header                              */

#include <stdint.h>             /* C standard library                         */

#include "stm32h7xx_hal.h"      /* MCU SDK / HAL                              */

/********************************** Includes **********************************/

/**************************** Function Definitions ****************************/

/**
 * @brief Configure one MPU region and reenable the privileged background map.
 *
 * @param[in] base_address      Base address of the MPU region.
 * @param[in] region_size       HAL encoding for the MPU region size.
 * @param[in] region_number     MPU region number.
 * @param[in] disable_exec      HAL instruction access setting.
 * @param[in] access_permission HAL data access permission.
 * @param[in] is_shareable      HAL shareability setting.
 * @param[in] is_cacheable      HAL cacheability setting.
 * @param[in] is_bufferable     HAL bufferability setting.
 *
 * @retval 0 The MPU configuration sequence completed.
 */
static uint8_t MPU_ConfigureRegion(
                                    uint32_t                       base_address,
                                    uint32_t                        region_size,
                                    uint32_t                      region_number,
                                    uint8_t                        disable_exec,
                                    uint8_t                   access_permission,
                                    uint8_t                        is_shareable,
                                    uint8_t                        is_cacheable,
                                    uint8_t                       is_bufferable
                                                                               )
{
    MPU_Region_InitTypeDef region_config = {0};

    HAL_MPU_Disable();

    region_config.Enable           = MPU_REGION_ENABLE;
    region_config.Number           =     region_number;
    region_config.BaseAddress      =      base_address;
    region_config.Size             =       region_size;
    region_config.SubRegionDisable =             0x00U;
    region_config.TypeExtField     =    MPU_TEX_LEVEL0;
    region_config.AccessPermission = access_permission;
    region_config.DisableExec      =      disable_exec;
    region_config.IsShareable      =      is_shareable;
    region_config.IsCacheable      =      is_cacheable;
    region_config.IsBufferable     =     is_bufferable;

    HAL_MPU_ConfigRegion(&region_config);
    HAL_MPU_Enable(MPU_PRIVILEGED_DEFAULT);

    return 0;
}

/**
 * @brief Apply the BSP memory map to the Cortex-M7 MPU.
 *
 * Configures the internal RAM and the external memory regions in table order.
 * @note Use this entry when the BSP owns the MPU configuration.
 */
void MPU_ConfigureRegions(void)
{
    /************* 1. Configure internal RAM **************/
    MPU_ConfigureRegion(0x20000000U, MPU_REGION_SIZE_128KB, MPU_REGION_NUMBER1,
                        0, MPU_REGION_FULL_ACCESS, MPU_ACCESS_NOT_SHAREABLE,
                        MPU_ACCESS_CACHEABLE, MPU_ACCESS_BUFFERABLE);

    MPU_ConfigureRegion(0x24000000U, MPU_REGION_SIZE_512KB, MPU_REGION_NUMBER2,
                        0, MPU_REGION_FULL_ACCESS, MPU_ACCESS_NOT_SHAREABLE,
                        MPU_ACCESS_CACHEABLE, MPU_ACCESS_BUFFERABLE);

    MPU_ConfigureRegion(0x30000000U, MPU_REGION_SIZE_512KB, MPU_REGION_NUMBER3,
                        0, MPU_REGION_FULL_ACCESS, MPU_ACCESS_NOT_SHAREABLE,
                        MPU_ACCESS_CACHEABLE, MPU_ACCESS_BUFFERABLE);

    MPU_ConfigureRegion(0x38000000U, MPU_REGION_SIZE_64KB, MPU_REGION_NUMBER4,
                        0, MPU_REGION_FULL_ACCESS, MPU_ACCESS_NOT_SHAREABLE,
                        MPU_ACCESS_CACHEABLE, MPU_ACCESS_BUFFERABLE);

    /************ 2. Configure external memory ************/
    MPU_ConfigureRegion(0x60000000U, MPU_REGION_SIZE_64MB, MPU_REGION_NUMBER5,
                        0, MPU_REGION_FULL_ACCESS, MPU_ACCESS_NOT_SHAREABLE,
                        MPU_ACCESS_NOT_CACHEABLE, MPU_ACCESS_NOT_BUFFERABLE);

    MPU_ConfigureRegion(0xD0000000U, MPU_REGION_SIZE_32MB, MPU_REGION_NUMBER6,
                        0, MPU_REGION_FULL_ACCESS, MPU_ACCESS_NOT_SHAREABLE,
                        MPU_ACCESS_CACHEABLE, MPU_ACCESS_BUFFERABLE);

    MPU_ConfigureRegion(0x80000000U, MPU_REGION_SIZE_256MB, MPU_REGION_NUMBER7,
                        1, MPU_REGION_FULL_ACCESS, MPU_ACCESS_NOT_SHAREABLE,
                        MPU_ACCESS_NOT_CACHEABLE, MPU_ACCESS_NOT_BUFFERABLE);
}

/**************************** Function Definitions ****************************/
