/*******************************************************************************
 * Copyright (C) 2026 JesMicro.
 *
 * All Rights Reserved.
 *
 * @file sdram.h
 *
 * @par dependencies
 * - None.
 *
 * @author Jace | Development Dept. | JesMicro
 *
 * @brief Declares the board SDRAM initialization and test entry points.
 *
 * Processing flow:
 *
 * Initialize FMC, call SDRAM_Init(), then run SDRAM_Test() when needed.
 *
 * @version V1.0 2026-12-10
 *
 * @note 1 tab == 4 spaces!
 *
 ******************************************************************************/

#ifndef __SDRAM_H__
#define __SDRAM_H__

/********************************* Declaring **********************************/

/**
 * @brief Initialize the board SDRAM and program its refresh counter.
 *
 * @note Call after MX_FMC_Init() and before accessing the SDRAM.
 */
void SDRAM_Init(void);

/**
 * @brief Destructively test the board SDRAM data bus and address range.
 *
 * Processing steps:
 * 1. Check each data bit at the base address.
 * 2. Check for address aliasing at power-of-two word offsets.
 * 3. Verify all 32 MiB with two complementary address-based patterns.
 *
 * @note Call after SDRAM_Init(). The test overwrites the entire range.
 *       The function prints PASS or reports and stops at the first failure.
 */
void SDRAM_Test(void);

/********************************* Declaring **********************************/

#endif  /* __SDRAM_H__ */
