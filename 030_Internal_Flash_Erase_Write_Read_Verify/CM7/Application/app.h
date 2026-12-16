/*******************************************************************************
 * Copyright (C) 2026 JesMicro.
 *
 * All Rights Reserved.
 *
 * @file app.h
 *
 * @par dependencies
 * - None
 *
 * @author Jace | Development Dept. | JesMicro
 *
 * @brief Declares the STM32H757 CM7 internal Flash write and read test.
 *
 * Processing flow:
 *
 * Reserve Bank 1 sector 7 for the test. The test erases all 128 KiB.
 * Call App_FlashWriteReadTest() once after USART1 initialization.
 * Check the serial output for the erase result and the comparison of all
 * eight 32-bit values.
 *
 * @version v1.0 2026-12-16
 *
 * @note 1 tab == 4 spaces!
 *
 ******************************************************************************/

#ifndef __APP_H__
#define __APP_H__

/********************************* Declaring **********************************/

/**
 * @brief Erase one sector, program one Flash word and verify all eight words.
 *
 * @warning Erases all 128 KiB of Bank 1 sector 7 (0x080E0000 to 0x080FFFFF).
 * @note Call once after USART1 initialization. Results are printed via printf.
 */
void App_FlashWriteReadTest(void);

/********************************* Declaring **********************************/

#endif  /* __APP_H__ */
