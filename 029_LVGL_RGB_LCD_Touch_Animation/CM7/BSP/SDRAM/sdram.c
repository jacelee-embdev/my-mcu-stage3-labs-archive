/*******************************************************************************
 * Copyright (C) 2026 JesMicro.
 *
 * All Rights Reserved.
 *
 * @file sdram.c
 *
 * @par dependencies
 * - sdram.h
 * - stdint.h
 * - stdio.h
 * - fmc.h
 *
 * @author Jace | Development Dept. | JesMicro
 *
 * @brief Initializes and tests the board SDRAM connected to FMC Bank 2.
 *
 * Processing flow:
 *
 * Send the power-up commands and program the refresh counter after FMC setup.
 * Run the destructive bus and full-range test when requested.
 *
 * @version V1.0 2026-12-10
 *
 * @note 1 tab == 4 spaces!
 *
 ******************************************************************************/

/********************************** Includes **********************************/

#include "sdram.h"              /* Module header                              */

#include <stdint.h>             /* C standard library                         */
#include <stdio.h>

#include "fmc.h"                /* Generated FMC interface                    */

/********************************** Includes **********************************/

/********************************** Defines ***********************************/

#define SDRAM_BASE_ADDR      ((uint32_t)0xD0000000U)   /* FMC Bank 2 base.    */
#define SDRAM_REFRESH_COUNT  (1230U)                   /* 80 MHz refresh.     */

/* SDRAM mode register fields. */
#define SDRAM_MODEREG_BURST_LENGTH_1            ((uint16_t)0x0000U) /* BL 1.  */
#define SDRAM_MODEREG_BURST_LENGTH_2            ((uint16_t)0x0001U) /* BL 2.  */
#define SDRAM_MODEREG_BURST_LENGTH_4            ((uint16_t)0x0002U) /* BL 4.  */
#define SDRAM_MODEREG_BURST_LENGTH_8            ((uint16_t)0x0004U) /* BL 8.  */
#define SDRAM_MODEREG_BURST_TYPE_SEQUENTIAL     ((uint16_t)0x0000U) /* Seq.   */
#define SDRAM_MODEREG_BURST_TYPE_INTERLEAVED    ((uint16_t)0x0008U) /* Int.   */
#define SDRAM_MODEREG_CAS_LATENCY_2             ((uint16_t)0x0020U) /* CAS 2. */
#define SDRAM_MODEREG_CAS_LATENCY_3             ((uint16_t)0x0030U) /* CAS 3. */
#define SDRAM_MODEREG_OPERATING_MODE_STANDARD   ((uint16_t)0x0000U) /* Std.   */
#define SDRAM_MODEREG_WRITEBURST_MODE_PROGRAMMED ((uint16_t)0x0000U) /* Prog. */
#define SDRAM_MODEREG_WRITEBURST_MODE_SINGLE    ((uint16_t)0x0200U) /* Single */

/********************************** Defines ***********************************/

/********************************* Declaring **********************************/

static void SDRAM_RunInitSequence(void);
static uint8_t SDRAM_SendCommand(
                                    uint8_t                          bank_index,
                                    uint8_t                        command_mode,
                                    uint8_t                       refresh_count,
                                    uint16_t                mode_register_value
                                                                              );

/********************************* Declaring **********************************/

/**************************** Function Definitions ****************************/

/**
 * @brief Initialize the board SDRAM and program its refresh counter.
 *
 * @note Call after MX_FMC_Init() and before accessing the SDRAM.
 */
void SDRAM_Init(void)
{
    SDRAM_RunInitSequence();
    HAL_SDRAM_ProgramRefreshRate(&hsdram2, SDRAM_REFRESH_COUNT);
}

/**
 * @brief Send the SDRAM power-up commands to FMC Bank 2.
 *
 * Processing steps:
 * 1. Enable the clock and wait for it to stabilize.
 * 2. Precharge all banks and issue eight auto-refresh cycles.
 * 3. Load the SDRAM mode register.
 */
static void SDRAM_RunInitSequence(void)
{
    uint32_t mode_register = 0U;

    /**************** 1. Enable the clock *****************/
    SDRAM_SendCommand(1, FMC_SDRAM_CMD_CLK_ENABLE, 1, 0);
    HAL_Delay(1);

    /************** 2. Precharge and refresh **************/
    SDRAM_SendCommand(1, FMC_SDRAM_CMD_PALL, 1, 0);
    SDRAM_SendCommand(1, FMC_SDRAM_CMD_AUTOREFRESH_MODE, 8, 0);

    /************* 3. Load the mode register **************/
    mode_register = (uint32_t)SDRAM_MODEREG_BURST_LENGTH_1 |
                    SDRAM_MODEREG_BURST_TYPE_SEQUENTIAL |
                    SDRAM_MODEREG_CAS_LATENCY_2 |
                    SDRAM_MODEREG_OPERATING_MODE_STANDARD |
                    SDRAM_MODEREG_WRITEBURST_MODE_SINGLE;
    SDRAM_SendCommand(1, FMC_SDRAM_CMD_LOAD_MODE, 1, (uint16_t)mode_register);
}

/**
 * @brief Send a command to the selected FMC SDRAM bank.
 *
 * @param[in] bank_index          Zero for Bank 1, nonzero for Bank 2.
 * @param[in] command_mode        HAL SDRAM command mode.
 * @param[in] refresh_count       Auto-refresh cycle count.
 * @param[in] mode_register_value Mode register value for LOAD MODE.
 *
 * @retval 0 HAL reported success.
 * @retval 1 HAL did not report success.
 */
static uint8_t SDRAM_SendCommand(
                                    uint8_t                          bank_index,
                                    uint8_t                        command_mode,
                                    uint8_t                       refresh_count,
                                    uint16_t                mode_register_value
                                                                               )
{
    uint32_t                 target_bank =  0U;
    FMC_SDRAM_CommandTypeDef command     = {0};

    if (0U == bank_index)
    {
        target_bank = FMC_SDRAM_CMD_TARGET_BANK1;
    }
    else
    {
        target_bank = FMC_SDRAM_CMD_TARGET_BANK2;
    }

    command.CommandMode            =        command_mode;
    command.CommandTarget          =         target_bank;
    command.AutoRefreshNumber      =       refresh_count;
    command.ModeRegisterDefinition = mode_register_value;

    if (HAL_OK == HAL_SDRAM_SendCommand(&hsdram2, &command, 0x1000U))
    {
        return 0;
    }

    return 1;
}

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
void SDRAM_Test(void)
{
    volatile uint32_t *const p_sdram =
        (volatile uint32_t *)(uintptr_t)SDRAM_BASE_ADDR;
    const uint32_t word_count = (32U * 1024U * 1024U) / sizeof(*p_sdram);
    const uint32_t pattern    =                     UINT32_C(0xA5A5A5A5);

    uint32_t probe_offsets[32] = {0};
    uint32_t probe_count       =  1U;
    uint32_t word_index        =  0U;
    uint32_t expected          =  0U;
    uint32_t actual            =  0U;

    const char *p_test_phase = "data bus";

    /*************** 1. Check all data bits ***************/
    for (uint32_t bit_index = 0U; bit_index < 32U; ++bit_index)
    {
        expected   = UINT32_C(1) << bit_index;
        p_sdram[0] =                 expected;
        actual     =               p_sdram[0];
        if (actual != expected)
        {
            goto failed;
        }

        expected   =  ~expected;
        p_sdram[0] =   expected;
        actual     = p_sdram[0];
        if (actual != expected)
        {
            goto failed;
        }
    }

    /************* 2. Check address aliasing **************/
    p_test_phase = "address bus";
    for (uint32_t offset = 1U; offset < word_count; offset <<= 1U)
    {
        probe_offsets[probe_count++] = offset;
    }

    for (uint32_t probe_index = 0U; probe_index < probe_count; ++probe_index)
    {
        p_sdram[probe_offsets[probe_index]] = pattern;
    }

    for (uint32_t probe_index = 0U; probe_index < probe_count; ++probe_index)
    {
        p_sdram[probe_offsets[probe_index]] = ~pattern;
        for (uint32_t check_index = 0U; check_index < probe_count;
             ++check_index)
        {
            word_index =                        probe_offsets[check_index];
            expected = (check_index == probe_index) ? ~pattern : pattern;
            actual   =                               p_sdram[word_index];
            if (actual != expected)
            {
                goto failed;
            }
        }
        p_sdram[probe_offsets[probe_index]] = pattern;
    }

    /*********** 3. Verify the full SDRAM range ***********/
    for (uint32_t pass_index = 0U; pass_index < 2U; ++pass_index)
    {
        const uint32_t seed = (0U == pass_index) ? pattern : ~pattern;

        p_test_phase = (0U == pass_index) ? "full range" :
                                               "full range inverted";

        for (word_index = 0U; word_index < word_count; ++word_index)
        {
            p_sdram[word_index] = seed ^ word_index;
        }

        for (word_index = 0U; word_index < word_count; ++word_index)
        {
            expected =      seed ^ word_index;
            actual   =    p_sdram[word_index];
            if (actual != expected)
            {
                goto failed;
            }
        }
    }

    printf("SDRAM test PASS (32 MiB)\r\n");
    return;

failed:
    printf("SDRAM test FAIL (%s) at 0x%08lX: "
           "expected 0x%08lX, read 0x%08lX\r\n",
           p_test_phase,
           (unsigned long)(SDRAM_BASE_ADDR + word_index * sizeof(*p_sdram)),
           (unsigned long)expected,
           (unsigned long)actual);
}

/**************************** Function Definitions ****************************/
