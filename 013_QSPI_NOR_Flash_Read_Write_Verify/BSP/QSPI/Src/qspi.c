/******************************************************************************
 * Copyright (C) 2026 JesMicro.
 *
 * All Rights Reserved.
 *
 * @file qspi.c
 *
 * @par dependencies
 * - qspi.h
 *
 * @author Jace | Development Dept. | JesMicro
 *
 * @brief Provides blocking QSPI commands and data transfers.
 *
 * Processing flow:
 *
 * Initialize QUADSPI with MX_QUADSPI_Init(). Send a command,
 * then receive or transmit data if the command has a data phase.
 *
 * @version V1.0 2026-12-10
 *
 * @note 1 tab == 4 spaces!
 *
 *****************************************************************************/

#include "qspi.h"

/****************************** Defines ******************************/
#define QSPI_HANDLE  (&hqspi)  /* CubeMX-initialized QSPI handle. */

/**
 * @brief Aborts the current HAL QSPI operation.
 */
static void qspi_abort(void)
{
    (void)HAL_QSPI_Abort(QSPI_HANDLE);
}

/**
 * @brief Polls the QSPI status register for a flag state.
 *
 * @param[in] flag_mask Mask of the status bits to test.
 * @param[in] expected_state Expected state, 0 for clear or 1 for set.
 * @param[in] poll_limit Maximum number of register reads.
 * @return uint8_t Polling result.
 * @retval 0 The requested state was observed.
 * @retval 1 The polling limit was reached.
 */
uint8_t qspi_wait_flag(uint32_t flag_mask,
                       uint8_t expected_state,
                       uint32_t poll_limit)
{
    while (poll_limit--)
    {
        uint8_t flag_state = (QUADSPI->SR & flag_mask) ? 1U : 0U;

        if (flag_state == expected_state)
        {
            return 0;
        }
    }

    return 1;
}

/**
 * @brief Sends a QSPI command or sets up its data phase.
 *
 * Aborts the previous operation, configures the command phases, and submits
 * the command to HAL.
 *
 * @param[in] command Flash instruction opcode.
 * @param[in] address Address field, when the command includes one.
 * @param[in] mode Phase widths encoded with QSPI_MAKE_MODE.
 * @param[in] dummy_cycles Number of dummy clock cycles.
 */
void qspi_send_command(uint8_t command,
                       uint32_t address,
                       uint8_t mode,
                       uint8_t dummy_cycles)
{
    QSPI_CommandTypeDef command_config = {0};

    // 1. End the previous operation before configuring a new command.
    qspi_abort();

    command_config.Instruction        = command;
    command_config.Address            = address;
    command_config.DummyCycles        = dummy_cycles;
    command_config.SIOOMode           = QSPI_SIOO_INST_EVERY_CMD;
    command_config.AlternateByteMode  = QSPI_ALTERNATE_BYTES_NONE;
    command_config.DdrMode            = QSPI_DDR_MODE_DISABLE;
    command_config.DdrHoldHalfCycle   = QSPI_DDR_HHC_ANALOG_DELAY;

    // 2. Decode the instruction, address, and data phase fields.
    switch ((mode >> QSPI_MODE_INSTR_SHIFT) & 0x03U)
    {
        case 0:
            command_config.InstructionMode = QSPI_INSTRUCTION_NONE;
            break;
        case 1:
            command_config.InstructionMode = QSPI_INSTRUCTION_1_LINE;
            break;
        case 2:
            command_config.InstructionMode = QSPI_INSTRUCTION_2_LINES;
            break;
        default:
            command_config.InstructionMode = QSPI_INSTRUCTION_4_LINES;
            break;
    }

    switch ((mode >> QSPI_MODE_ADDR_SHIFT) & 0x03U)
    {
        case 0:
            command_config.AddressMode = QSPI_ADDRESS_NONE;
            break;
        case 1:
            command_config.AddressMode = QSPI_ADDRESS_1_LINE;
            break;
        case 2:
            command_config.AddressMode = QSPI_ADDRESS_2_LINES;
            break;
        default:
            command_config.AddressMode = QSPI_ADDRESS_4_LINES;
            break;
    }

    switch ((mode >> QSPI_MODE_ADDRSIZE_SHIFT) & 0x03U)
    {
        case 0:
            command_config.AddressSize = QSPI_ADDRESS_8_BITS;
            break;
        case 1:
            command_config.AddressSize = QSPI_ADDRESS_16_BITS;
            break;
        case 2:
            command_config.AddressSize = QSPI_ADDRESS_24_BITS;
            break;
        default:
            command_config.AddressSize = QSPI_ADDRESS_32_BITS;
            break;
    }

    switch ((mode >> QSPI_MODE_DATA_SHIFT) & 0x03U)
    {
        case 0:
            command_config.DataMode = QSPI_DATA_NONE;
            break;
        case 1:
            command_config.DataMode = QSPI_DATA_1_LINE;
            break;
        case 2:
            command_config.DataMode = QSPI_DATA_2_LINES;
            break;
        default:
            command_config.DataMode = QSPI_DATA_4_LINES;
            break;
    }

    (void)HAL_QSPI_Command(QSPI_HANDLE, &command_config, 5000);
}

/**
 * @brief Receives data for a configured QSPI read command.
 *
 * Call qspi_send_command() first. The byte count must be nonzero.
 *
 * @param[out] p_buffer Destination buffer for the received data.
 * @param[in] data_length Number of bytes to transfer.
 * @return uint8_t Transfer result.
 * @retval 0 Transfer succeeded.
 * @retval 1 Transfer failed.
 */
uint8_t qspi_receive(uint8_t *p_buffer, uint32_t data_length)
{
    QSPI_HANDLE->Instance->DLR = data_length - 1U;

    if (HAL_OK == HAL_QSPI_Receive(QSPI_HANDLE, p_buffer, 5000))
    {
        return 0;
    }

    return 1;
}

/**
 * @brief Transmits data for a configured QSPI write command.
 *
 * Call qspi_send_command() first. The byte count must be nonzero.
 *
 * @param[in] p_buffer Source buffer containing the data to write.
 * @param[in] data_length Number of bytes to transfer.
 * @return uint8_t Transfer result.
 * @retval 0 Transfer succeeded.
 * @retval 1 Transfer failed.
 */
uint8_t qspi_transmit(uint8_t *p_buffer, uint32_t data_length)
{
    QSPI_HANDLE->Instance->DLR = data_length - 1U;

    if (HAL_OK == HAL_QSPI_Transmit(QSPI_HANDLE, p_buffer, 5000))
    {
        return 0;
    }

    return 1;
}
