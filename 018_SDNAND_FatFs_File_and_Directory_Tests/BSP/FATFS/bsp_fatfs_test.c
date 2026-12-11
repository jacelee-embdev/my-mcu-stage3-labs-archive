/******************************************************************************
 * Copyright (C) 2026 JesMicro.
 *
 * All Rights Reserved.
 *
 * @file bsp_fatfs_test.c
 *
 * @par dependencies
 * - bsp_fatfs_test.h
 * - fatfs.h
 * - ff.h
 * - stdio.h
 * - string.h
 *
 * @author Jace | Development Dept. | JesMicro
 *
 * @brief Implements the FatFs file and directory tests for SD NAND.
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

/********************************** Includes **********************************/

#include "bsp_fatfs_test.h"

#include "fatfs.h"
#include "ff.h"

#include <stdio.h>
#include <string.h>

/********************************** Includes **********************************/

/********************************** Defines ***********************************/

/* Use short names for the current 8.3 file name configuration. */
#define FATFS_TEST_DIRECTORY      "TSTDIR"
#define FATFS_TEST_DATA_FILE      "TST01.TXT"
#define FATFS_TEST_SECONDARY_FILE "TST02.TXT"
#define FATFS_TEST_RENAMED_FILE   "TST01.BAK"

#define FATFS_TEST_IO_CHUNK_SIZE  256U

/********************************** Defines ***********************************/

/********************************* Variables **********************************/

static FATFS *g_p_file_system = &SDFatFS;  /* Volume to mount. */
static int    g_test_failure_count;        /* Failures in the current run. */

/********************************* Variables **********************************/

/***************************** Private Functions ******************************/

/**
 * @brief Print the test result and count a failure for any non-OK result.
 *
 * @param[in] p_name          Test label for the serial log.
 * @param[in] result          FatFs result returned by the test.
 */
static void FATFS_PrintTestResult(const char *p_name, FRESULT result)
{
    if (result == FR_OK)
    {
        printf("[PASS] %s\r\n", p_name);
    }
    else
    {
        printf("[FAIL] %s (FR=%d)\r\n", p_name, (int)result);
        g_test_failure_count++;
    }
}

/**
 * @brief Prefix a test name with the registered drive path.
 *
 * @param[out] p_path         Destination for the null-terminated path.
 * @param[in]  path_capacity  Capacity of the destination in bytes.
 * @param[in]  p_name         File or directory name relative to the drive.
 */
static void FATFS_BuildTestPath(char *p_path,
                                size_t path_capacity,
                                const char *p_name)
{
    (void)snprintf(p_path, path_capacity, "%s%s", SDPath, p_name);
}

/**
 * @brief Mount the volume and optionally format it before retrying.
 *
 * @return FRESULT Result of the mount or the failed format operation.
 */
static FRESULT FATFS_MountVolume(void)
{
    FRESULT result;
#if BSP_FATFS_FORMAT_IF_NO_FS
    BYTE    format_buffer[_MAX_SS];
#endif

    /* 1. Try the existing volume before considering a format. */
    result = f_mount(g_p_file_system, SDPath, 1);
    if (result == FR_OK)
    {
        printf("FatFS: mount %s OK\r\n", SDPath);
        return FR_OK;
    }

    printf("FatFS: mount failed FR=%d\r\n", (int)result);

#if BSP_FATFS_FORMAT_IF_NO_FS
    if (result == FR_NO_FILESYSTEM)
    {
        printf("FatFS: no filesystem, f_mkfs on %s ...\r\n", SDPath);
        /* 2. Format only when FatFs cannot recognize a file system. */
        result = f_mkfs(SDPath, FM_FAT32, 0, format_buffer,
                        sizeof(format_buffer));
        if (result != FR_OK)
        {
            printf("FatFS: f_mkfs failed FR=%d\r\n", (int)result);
            return result;
        }
        /* 3. Mount the newly formatted volume. */
        result = f_mount(g_p_file_system, SDPath, 1);
        if (result == FR_OK)
        {
            printf("FatFS: mount after mkfs OK\r\n");
        }
    }
#endif

    return result;
}

/**
 * @brief Print total and free space using 512-byte sectors.
 *
 * @return FRESULT Result of the free-space query.
 */
static FRESULT FATFS_TestVolumeInfo(void)
{
    FRESULT result;
    FATFS   *p_file_system;
    DWORD   free_clusters, free_sectors, total_sectors;

    result = f_getfree(SDPath, &free_clusters, &p_file_system);
    if (result != FR_OK)
    {
        return result;
    }

    /* Exclude the two reserved cluster entries from the data area. */
    total_sectors = (p_file_system->n_fatent - 2U) * p_file_system->csize;
    free_sectors  = free_clusters * p_file_system->csize;
    printf("FatFS: total=%lu KB, free=%lu KB, csize=%u sectors\r\n",
           (unsigned long)(total_sectors / 2U),
           (unsigned long)(free_sectors / 2U),
           (unsigned)p_file_system->csize);

    return FR_OK;
}

/**
 * @brief Create a file and compare the data read back with the test line.
 *
 * @return FRESULT FR_DISK_ERR on a short write, FR_INT_ERR on a mismatch,
 *                 or the FatFs operation result.
 */
static FRESULT FATFS_TestWriteRead(void)
{
    FRESULT result;
    FIL     file;
    UINT    bytes_written, bytes_read;
    char    path[16];
    static const char write_line[] = "FatFS write/read test line 1\r\n";
    char    read_buffer[64];

    FATFS_BuildTestPath(path, sizeof(path), FATFS_TEST_DATA_FILE);

    /* 1. Replace the test file and write the reference line. */
    result = f_open(&file, path, FA_CREATE_ALWAYS | FA_WRITE);
    if (result != FR_OK)
    {
        return result;
    }

    result = f_write(&file, write_line, (UINT)strlen(write_line),
                     &bytes_written);
    if (result == FR_OK && bytes_written != strlen(write_line))
    {
        result = FR_DISK_ERR;
    }
    f_close(&file);
    if (result != FR_OK)
    {
        return result;
    }

    /* 2. Reopen the file with room for a trailing null byte. */
    memset(read_buffer, 0, sizeof(read_buffer));
    result = f_open(&file, path, FA_READ);
    if (result != FR_OK)
    {
        return result;
    }

    result = f_read(&file, read_buffer, sizeof(read_buffer) - 1U, &bytes_read);
    f_close(&file);
    if (result != FR_OK)
    {
        return result;
    }

    /* 3. Compare the complete line, including the line ending. */
    if (strcmp(read_buffer, write_line) != 0)
    {
        printf("FatFS: data mismatch\r\n  wr: %s  rd: %s\r\n",
               write_line, read_buffer);
        return FR_INT_ERR;
    }

    printf("FatFS: read back %u bytes OK\r\n", (unsigned)bytes_read);
    return FR_OK;
}

/**
 * @brief Append one line and flush the file after a successful write.
 *
 * @return FRESULT Result of the open, write, or sync operation.
 */
static FRESULT FATFS_TestAppendSync(void)
{
    FRESULT result;
    FIL     file;
    UINT    bytes_written;
    char    path[16];
    static const char append_line[] = "append line\r\n";

    FATFS_BuildTestPath(path, sizeof(path), FATFS_TEST_DATA_FILE);

    result = f_open(&file, path, FA_OPEN_APPEND | FA_WRITE);
    if (result != FR_OK)
    {
        return result;
    }

    result = f_write(&file, append_line, (UINT)strlen(append_line),
                     &bytes_written);
    if (result == FR_OK)
    {
        result = f_sync(&file);
    }
    f_close(&file);

    return result;
}

/**
 * @brief Append formatted text when FatFs string functions are enabled.
 *
 * @return FRESULT FR_OK if disabled, FR_INT_ERR on a print failure,
 *                 or the open or sync result.
 */
static FRESULT FATFS_TestFormattedWrite(void)
{
#if _USE_STRFUNC
    FRESULT result;
    FIL     file;
    char    path[16];

    FATFS_BuildTestPath(path, sizeof(path), FATFS_TEST_DATA_FILE);

    result = f_open(&file, path, FA_OPEN_APPEND | FA_WRITE);
    if (result != FR_OK)
    {
        return result;
    }

    if (f_printf(&file, "f_printf: cnt=%d\r\n", 42) < 0)
    {
        f_close(&file);
        return FR_INT_ERR;
    }
    result = f_sync(&file);
    f_close(&file);
    return result;
#else
    return FR_OK;
#endif
}

/**
 * @brief Verify reads at offset 10 and the contents after truncation.
 *
 * @return FRESULT FR_INT_ERR on a mismatch or the FatFs operation result.
 */
static FRESULT FATFS_TestSeekTruncate(void)
{
    FRESULT result;
    FIL     file;
    UINT    bytes_written, bytes_read;
    char    path[16];
    char    seek_buffer[32];
    static const char test_data[] = "0123456789ABCDEF";

    FATFS_BuildTestPath(path, sizeof(path), FATFS_TEST_SECONDARY_FILE);

    /* 1. Create a file with a known byte sequence. */
    result = f_open(&file, path, FA_CREATE_ALWAYS | FA_WRITE);
    if (result != FR_OK)
    {
        return result;
    }
    result = f_write(&file, test_data, (UINT)strlen(test_data),
                     &bytes_written);
    f_close(&file);
    if (result != FR_OK)
    {
        return result;
    }

    result = f_open(&file, path, FA_WRITE | FA_READ);
    if (result != FR_OK)
    {
        return result;
    }

    /* 2. Check the four bytes starting at offset 10. */
    result = f_lseek(&file, 10);
    if (result != FR_OK)
    {
        f_close(&file);
        return result;
    }

    memset(seek_buffer, 0, sizeof(seek_buffer));
    result = f_read(&file, seek_buffer, 4, &bytes_read);
    if (result != FR_OK || bytes_read != 4U ||
        memcmp(seek_buffer, "ABCD", 4) != 0)
    {
        f_close(&file);
        return (result != FR_OK) ? result : FR_INT_ERR;
    }

    /* 3. Seek back to offset 10 because truncation uses the current offset. */
    result = f_lseek(&file, 10);
    if (result != FR_OK)
    {
        f_close(&file);
        return result;
    }

    result = f_truncate(&file);
    f_close(&file);
    if (result != FR_OK)
    {
        return result;
    }

    /* 4. Verify the length and contents of the remaining prefix. */
    result = f_open(&file, path, FA_READ);
    if (result != FR_OK)
    {
        return result;
    }
    memset(seek_buffer, 0, sizeof(seek_buffer));
    result = f_read(&file, seek_buffer, sizeof(seek_buffer) - 1U, &bytes_read);
    f_close(&file);
    if (result != FR_OK || bytes_read != 10U ||
        memcmp(seek_buffer, "0123456789", 10) != 0)
    {
        return (result != FR_OK) ? result : FR_INT_ERR;
    }

    printf("FatFS: seek/truncate size=%u\r\n", (unsigned)bytes_read);
    return FR_OK;
}

/**
 * @brief Create a test directory and file, then list the directory entries.
 *
 * @return FRESULT Result of the directory or file operation.
 */
static FRESULT FATFS_TestCreateAndListDirectory(void)
{
    FRESULT result;
    DIR     directory;
    FILINFO file_info;
    char    directory_path[20];
    char    file_path[sizeof(directory_path) + sizeof(FATFS_TEST_SECONDARY_FILE)];

    /* 1. Create the directory or reuse it if it already exists. */
    FATFS_BuildTestPath(directory_path, sizeof(directory_path),
                        FATFS_TEST_DIRECTORY);
    result = f_mkdir(directory_path);
    if (result != FR_OK && result != FR_EXIST)
    {
        return result;
    }

    /* 2. Create a file inside the directory. */
    snprintf(file_path, sizeof(file_path), "%s/%s",
             directory_path, FATFS_TEST_SECONDARY_FILE);
    {
        FIL  file;
        UINT bytes_written;
        result = f_open(&file, file_path, FA_CREATE_ALWAYS | FA_WRITE);
        if (result != FR_OK)
        {
            return result;
        }
        result = f_write(&file, "dir file\r\n", 10, &bytes_written);
        f_close(&file);
        if (result != FR_OK)
        {
            return result;
        }
    }

    /* 3. List entries and skip names that start with a dot. */
    result = f_opendir(&directory, directory_path);
    if (result != FR_OK)
    {
        return result;
    }

    printf("FatFS: list %s\r\n", directory_path);
    while (1)
    {
        result = f_readdir(&directory, &file_info);
        if (result != FR_OK || file_info.fname[0] == 0)
        {
            break;
        }
        if (file_info.fname[0] == '.')
        {
            continue;
        }
        printf("  - %s (%s%u bytes)\r\n",
               file_info.fname,
               (file_info.fattrib & AM_DIR) ? "dir, " : "",
               (unsigned)file_info.fsize);
    }
    f_closedir(&directory);

    return result;
}

/**
 * @brief Print the test file size and rename the file.
 *
 * @return FRESULT Result of the metadata query or rename operation.
 */
static FRESULT FATFS_TestStatRename(void)
{
    FRESULT result;
    FILINFO file_info;
    char    old_path[16];
    char    new_path[16];

    FATFS_BuildTestPath(old_path, sizeof(old_path), FATFS_TEST_DATA_FILE);
    FATFS_BuildTestPath(new_path, sizeof(new_path), FATFS_TEST_RENAMED_FILE);

    result = f_stat(old_path, &file_info);
    if (result != FR_OK)
    {
        return result;
    }
    printf("FatFS: stat %s size=%lu\r\n", FATFS_TEST_DATA_FILE,
           (unsigned long)file_info.fsize);

    result = f_rename(old_path, new_path);
    return result;
}

/**
 * @brief Remove the renamed file and attempt to remove other test paths.
 *
 * @return FRESULT Error deleting the renamed file, otherwise FR_OK.
 */
static FRESULT FATFS_TestCleanup(void)
{
    FRESULT result;
    char    path[28];

    /* 1. Report a deletion error if the renamed file was found. */
    FATFS_BuildTestPath(path, sizeof(path), FATFS_TEST_RENAMED_FILE);
    if (f_stat(path, NULL) == FR_OK)
    {
        result = f_unlink(path);
        if (result != FR_OK)
        {
            return result;
        }
    }

    /* 2. Attempt the remaining deletions without checking their results. */
    snprintf(path, sizeof(path), "%s%s/%s", SDPath,
             FATFS_TEST_DIRECTORY, FATFS_TEST_SECONDARY_FILE);
    (void)f_unlink(path);

    FATFS_BuildTestPath(path, sizeof(path), FATFS_TEST_DIRECTORY);
    (void)f_unlink(path);

    FATFS_BuildTestPath(path, sizeof(path), FATFS_TEST_SECONDARY_FILE);
    (void)f_unlink(path);

    return FR_OK;
}

/**
 * @brief Run one test and report its result.
 *
 * @param[in] p_name          Test label for the serial log.
 * @param[in] pf_run_test     Test function that returns a FatFs result.
 */
static void FATFS_RunSingleTest(const char *p_name,
                                FRESULT (*pf_run_test)(void))
{
    FATFS_PrintTestResult(p_name, pf_run_test());
}

/**
 * @brief Run the volume mount test for the test runner.
 *
 * @return FRESULT Result returned by the underlying test.
 */
static FRESULT FATFS_MountCallback(void)
{
    return FATFS_MountVolume();
}

/**
 * @brief Run the volume information test for the test runner.
 *
 * @return FRESULT Result returned by the underlying test.
 */
static FRESULT FATFS_VolumeInfoCallback(void)
{
    return FATFS_TestVolumeInfo();
}

/**
 * @brief Run the write and read test for the test runner.
 *
 * @return FRESULT Result returned by the underlying test.
 */
static FRESULT FATFS_WriteReadCallback(void)
{
    return FATFS_TestWriteRead();
}

/**
 * @brief Run the append and sync test for the test runner.
 *
 * @return FRESULT Result returned by the underlying test.
 */
static FRESULT FATFS_AppendSyncCallback(void)
{
    return FATFS_TestAppendSync();
}

/**
 * @brief Run the formatted output test for the test runner.
 *
 * @return FRESULT Result returned by the underlying test.
 */
static FRESULT FATFS_FormattedWriteCallback(void)
{
    return FATFS_TestFormattedWrite();
}

/**
 * @brief Run the seek and truncate test for the test runner.
 *
 * @return FRESULT Result returned by the underlying test.
 */
static FRESULT FATFS_SeekTruncateCallback(void)
{
    return FATFS_TestSeekTruncate();
}

/**
 * @brief Run the directory listing test for the test runner.
 *
 * @return FRESULT Result returned by the underlying test.
 */
static FRESULT FATFS_DirectoryCallback(void)
{
    return FATFS_TestCreateAndListDirectory();
}

/**
 * @brief Run the metadata and rename test for the test runner.
 *
 * @return FRESULT Result returned by the underlying test.
 */
static FRESULT FATFS_StatRenameCallback(void)
{
    return FATFS_TestStatRename();
}

/**
 * @brief Run the cleanup test for the test runner.
 *
 * @return FRESULT Result returned by the underlying test.
 */
static FRESULT FATFS_CleanupCallback(void)
{
    return FATFS_TestCleanup();
}

/***************************** Private Functions ******************************/

/**************************** Function Definitions ****************************/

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
int FATFS_RunAllTests(void)
{
    g_test_failure_count = 0;

    printf("\r\n======== FatFS Test Start ========\r\n");
    printf("Drive path: %s (8.3 names only)\r\n", SDPath);

    /* 1. Stop if the volume cannot be mounted. */
    FATFS_RunSingleTest("mount", FATFS_MountCallback);
    if (g_test_failure_count != 0)
    {
        printf("======== FatFS Test Abort ========\r\n\r\n");
        return -1;
    }

    /* 2. Run all remaining tests, even after an individual failure. */
    FATFS_RunSingleTest("f_getfree", FATFS_VolumeInfoCallback);
    FATFS_RunSingleTest("write/read", FATFS_WriteReadCallback);
    FATFS_RunSingleTest("append/sync", FATFS_AppendSyncCallback);
    FATFS_RunSingleTest("f_printf", FATFS_FormattedWriteCallback);
    FATFS_RunSingleTest("seek/truncate", FATFS_SeekTruncateCallback);
    FATFS_RunSingleTest("mkdir/readdir", FATFS_DirectoryCallback);
    FATFS_RunSingleTest("stat/rename", FATFS_StatRenameCallback);
    FATFS_RunSingleTest("unlink/cleanup", FATFS_CleanupCallback);

    if (g_test_failure_count == 0)
    {
        printf("======== FatFS Test ALL PASS ========\r\n\r\n");
        return 0;
    }

    printf("======== FatFS Test DONE: %d FAIL ========\r\n\r\n",
           g_test_failure_count);
    return -1;
}

/**************************** Function Definitions ****************************/
