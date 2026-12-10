/******************************************************************************
 * Copyright (C) 2026 JesMicro.
 *
 * All Rights Reserved.
 *
 * @file qspi.h
 *
 * @par dependencies
 * - main.h
 * - quadspi.h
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

#ifndef __BSP_QSPI_H
#define __BSP_QSPI_H

/****************************** Includes ******************************/
#include "main.h"
#include "quadspi.h"
/****************************** Includes ******************************/

/****************************** Defines ******************************/
/* The fields encode instruction lines, address lines, address size,
 * and data lines from least to most significant bits. */
#define QSPI_MODE_INSTR_SHIFT     0U
#define QSPI_MODE_ADDR_SHIFT      2U
#define QSPI_MODE_ADDRSIZE_SHIFT  4U
#define QSPI_MODE_DATA_SHIFT      6U

#define QSPI_MAKE_MODE(instruction_lines, address_lines, address_size, \
                       data_lines) \
    (uint8_t)(((data_lines) << QSPI_MODE_DATA_SHIFT) | \
              ((address_size) << QSPI_MODE_ADDRSIZE_SHIFT) | \
              ((address_lines) << QSPI_MODE_ADDR_SHIFT) | \
              ((instruction_lines) << QSPI_MODE_INSTR_SHIFT))
/****************************** Defines ******************************/

/************************ Function Declarations ************************/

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
                       uint32_t poll_limit);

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
                       uint8_t dummy_cycles);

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
uint8_t qspi_receive(uint8_t *p_buffer, uint32_t data_length);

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
uint8_t qspi_transmit(uint8_t *p_buffer, uint32_t data_length);

/************************ Function Declarations ************************/

#endif /* End of __BSP_QSPI_H */
