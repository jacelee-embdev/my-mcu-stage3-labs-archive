/*******************************************************************************
 * Copyright (C) 2026 JesMicro.
 *
 * All Rights Reserved.
 *
 * @file bootloader.h
 *
 * @par dependencies
 * - None.
 *
 * @author Jace | Development Dept. | JesMicro
 *
 * @brief Defines the CM7 APP memory layout and boot interface.
 *
 * Processing flow:
 *
 * Keep the Flash and DTCM limits in sync with the CM7 APP linker script.
 * Call Bootloader_JumpToApp() from the CM7 Bootloader after UART setup.
 * Handle an invalid vector table while USART1 is still available.
 * Avoid using USART1 if peripheral shutdown fails.
 * On success, execution continues in the CM7 APP reset handler.
 *
 * @version v1.0 2026-12-17
 *
 * @note 1 tab == 4 spaces!
 *
 ******************************************************************************/

#ifndef __BOOTLOADER_H__
#define __BOOTLOADER_H__

/********************************** Defines ***********************************/

#define BOOTLOADER_APP_BASE        (0x08020000U)     /* CM7 APP vector table. */
#define BOOTLOADER_APP_SIZE_BYTES  (0x000E0000U)     /* CM7 APP Flash size.   */
#define BOOTLOADER_DTCM_BASE       (0x20000000U)     /* DTCM start address.   */
#define BOOTLOADER_DTCM_SIZE_BYTES (0x00020000U)     /* DTCM size in bytes.   */

typedef enum bootloader_status
{
    BOOTLOADER_ERROR_VECTOR = -1,      /* Invalid MSP or reset vector.        */
    BOOTLOADER_ERROR_DEINIT = -2       /* UART or RCC shutdown failed.        */
} bootloader_status_t;  /* CM7 boot failure codes */

/********************************** Defines ***********************************/

/********************************* Declaring **********************************/

/**
 * @brief Validate the CM7 APP and branch to its reset handler.
 *
 * Processing steps:
 * 1. Read the initial MSP and reset vector from the APP vector table.
 * 2. Check both values before releasing any Bootloader resources.
 * 3. Shut down USART1, reset the clocks, and mask interrupts.
 * 4. Set VTOR and MSP, enable interrupts, and branch to the APP.
 *
 * @return bootloader_status_t : Failure reason. Success never returns.
 * @retval BOOTLOADER_ERROR_VECTOR The APP vectors failed validation.
 * @retval BOOTLOADER_ERROR_DEINIT USART1 or clock shutdown failed.
 *
 * @note Call from CM7 main with the HAL tick running and interrupts enabled.
 *       USART1 may already be disabled if shutdown fails.
 *       The CM7 APP is responsible for waking CM4.
 */
bootloader_status_t Bootloader_JumpToApp(void);

/********************************* Declaring **********************************/

#endif  /* __BOOTLOADER_H__ */
