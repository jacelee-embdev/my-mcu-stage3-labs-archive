/*******************************************************************************
 * Source: USART_ringbuffer_teacher reference project.
 * Copyright and license: Unspecified in the reference files.
 *
 * @file ring_buffer.h
 *
 * @par Dependencies
 * - stdint.h
 *
 * @author Jace | Development Dept. | JesMicro
 *
 * @brief Declares a byte ring buffer with caller-provided storage.
 *
 * Processing flow:
 * Initialize an instance with a storage array that remains valid during use.
 * Push bytes into the ring and pop them in arrival order.
 * Use the available count to query how many bytes can be read.
 *
 * @version v1.0.0
 *
 * @note One slot is reserved to distinguish full from empty.
 *
 ******************************************************************************/

#ifndef __RING_BUFFER_H__
#define __RING_BUFFER_H__

/********************************** Includes **********************************/

#include <stdint.h>               /* C standard library                       */

/********************************** Includes **********************************/

#ifdef __cplusplus
extern "C"
{
#endif  /* __cplusplus */

/*********************************** Defines **********************************/

typedef struct ring_buffer
{
    uint8_t *        p_storage;  /* Caller-provided storage.                  */
    uint16_t              size;  /* Storage length in bytes.                  */
    volatile uint16_t     head;  /* Index of the next write.                  */
    volatile uint16_t     tail;  /* Index of the next read.                   */
} ring_buffer_t;  /* Byte ring buffer control block */

/*********************************** Defines **********************************/

/********************************** Declaring *********************************/

/**
 * @brief Initialize the ring buffer with external storage.
 *
 * @param[out] p_ring_buffer : Writable ring buffer control block.
 * @param[in]  p_storage     : Caller-provided writable byte array.
 * @param[in]  storage_size  : Array length in bytes, at least two.
 *
 * @retval 0  The buffer was initialized.
 * @retval -1 A pointer is NULL or the storage length is below two bytes.
 *
 * @note Usable capacity is storage_size - 1 bytes. Initialize before use.
 *       For a UART ISR producer on the same core, mask the producer interrupt
 *       across each main-loop PopByte or Available call and restore the
 *       previous interrupt state before transmitting.
 */
int RingBuffer_Init(
                                    ring_buffer_t * const         p_ring_buffer,
                                    uint8_t       * const             p_storage,
                                    const uint16_t                 storage_size
                                                                              );

/**
 * @brief Append one byte to the ring buffer.
 *
 * @param[in,out] p_ring_buffer : Initialized ring buffer.
 * @param[in]     data          : Byte to append.
 *
 * @retval 0  The byte was appended.
 * @retval -1 The buffer pointer, storage, length, or indices are invalid.
 *
 * @note A full ring buffer discards its oldest byte to make room.
 */
int RingBuffer_PushByte(
                                    ring_buffer_t * const         p_ring_buffer,
                                    const uint8_t                          data
                                                                              );

/**
 * @brief Read and remove the oldest byte.
 *
 * @param[in,out] p_ring_buffer : Initialized ring buffer.
 * @param[out]    p_data        : Destination for the byte on success.
 *
 * @retval 0  A byte was read.
 * @retval -1 A pointer or the ring buffer state is invalid.
 * @retval -2 The ring buffer is empty.
 */
int RingBuffer_PopByte(
                                    ring_buffer_t * const         p_ring_buffer,
                                    uint8_t       * const                p_data
                                                                              );

/**
 * @brief Count the bytes currently available to read.
 *
 * @param[in] p_ring_buffer : Initialized ring buffer.
 *
 * @return Readable byte count from zero to size - 1, or -1 if invalid.
 */
int32_t RingBuffer_Available(const ring_buffer_t * const p_ring_buffer);

/********************************** Declaring *********************************/

#ifdef __cplusplus
}
#endif  /* __cplusplus */

#endif  /* __RING_BUFFER_H__ */
