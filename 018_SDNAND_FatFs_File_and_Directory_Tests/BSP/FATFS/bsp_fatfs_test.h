/******************************************************************************
 * Copyright (C) 2026 JesMicro.
 *
 * All Rights Reserved.
 *
 * @file bsp_fatfs_test.h
 *
 * @par dependencies
 * - stdint.h
 *
 * @author Jace | Development Dept. | JesMicro
 *
 * @brief Declares the FatFs file and directory tests for SD NAND.
 *
 * Processing flow:
 *
 * Register the FatFs driver and initialize SD NAND before calling
 * FATFS_RunAllTests(). The suite mounts the volume, tests file and
 * directory operations, and reports the results over the serial port.
 *
 * @version V1.0 2026-12-11
 *
 * @note 1 tab == 4 spaces!
 *
 ******************************************************************************/

#ifndef BSP_FATFS_TEST_H
#define BSP_FATFS_TEST_H

#ifdef __cplusplus
extern "C" {
#endif

/********************************** Includes **********************************/

#include <stdint.h>

/********************************** Includes **********************************/

/********************************** Defines ***********************************/

/**
 * @brief Allow a FAT32 format when mounting returns FR_NO_FILESYSTEM.
 * @warning Formatting can destroy existing data on the volume.
 */
#ifndef BSP_FATFS_FORMAT_IF_NO_FS
#define BSP_FATFS_FORMAT_IF_NO_FS  1
#endif

/********************************** Defines ***********************************/

/*************************** Function Declarations ****************************/

/**
 * @brief Run the FatFs tests on the registered SD NAND volume.
 *
 * A failed mount stops the suite. After a successful mount, the suite
 * runs the remaining tests in order and counts failures.
 *
 * @pre Register the driver and initialize SD NAND before running the tests.
 * @note Test paths use 8.3 names because long file names are disabled.
 * @warning Use test media only. The suite overwrites and deletes test files.
 *          It can also format the volume if no file system is recognized.
 *
 * @return int Test suite status.
 * @retval  0 All tests passed.
 * @retval -1 The mount or at least one subsequent test failed.
 */
int FATFS_RunAllTests(void);

/*************************** Function Declarations ****************************/

#ifdef __cplusplus
}
#endif

#endif /* BSP_FATFS_TEST_H */
