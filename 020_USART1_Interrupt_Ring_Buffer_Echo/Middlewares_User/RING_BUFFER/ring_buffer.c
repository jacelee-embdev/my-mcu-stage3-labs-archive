/*******************************************************************************
 * Source: USART_ringbuffer_teacher reference project.
 * Copyright and license: Unspecified in the reference files.
 *
 * @file ring_buffer.c
 *
 * @par Dependencies
 * - ring_buffer.h
 * - stddef.h
 *
 * @author Jace | Development Dept. | JesMicro
 *
 * @brief Implements byte storage in a caller-provided ring buffer.
 *
 * Processing flow:
 * Validate inputs, bind the storage, and reset both indices.
 * Advance each index and wrap it to zero at the end of storage.
 * Discard the oldest byte when a write would fill the reserved slot.
 *
 * @version v1.0.0
 *
 * @note Serialize access when sharing an instance across execution contexts.
 *
 ******************************************************************************/

/********************************** Includes **********************************/

#include "ring_buffer.h"          /* Module header                            */

#include <stddef.h>               /* C standard library                       */

/********************************** Includes **********************************/

/*********************************** Defines **********************************/

#define RING_BUFFER_MIN_SIZE_BYTES (2U)  /* Minimum storage size.             */

/*********************************** Defines **********************************/

/**************************** Function Definitions ****************************/

/**
 * @brief Check the storage and indices of an initialized ring buffer.
 *
 * @param[in] p_ring_buffer : Ring buffer to validate.
 *
 * @retval 0  The buffer state is valid.
 * @retval -1 The pointer, storage, length, or indices are invalid.
 */
static int RingBuffer_Validate(const ring_buffer_t * const p_ring_buffer)
{
    if ((NULL == p_ring_buffer) || (NULL == p_ring_buffer->p_storage) ||
        (p_ring_buffer->size < RING_BUFFER_MIN_SIZE_BYTES) ||
        (p_ring_buffer->head >= p_ring_buffer->size) ||
        (p_ring_buffer->tail >= p_ring_buffer->size))
    {
        return -1;
    }

    return 0;
}

/**
 * @brief Advance an index and wrap it at the end of storage.
 *
 * @param[in] index : Current index within the storage array.
 * @param[in] size  : Storage array length in bytes.
 *
 * @return Next index, or -1 if the index or size is invalid.
 */
static int32_t RingBuffer_NextIndex(const uint16_t index, const uint16_t size)
{
    if ((size < RING_BUFFER_MIN_SIZE_BYTES) || (index >= size))
    {
        return -1;
    }

    const uint16_t next = (uint16_t)(index + 1U);
    if (next == size)
    {
        return 0;
    }

    return next;
}

/**
 * @brief Bind the storage and reset both indices to zero.
 *
 * @note The contents of the storage array are preserved.
 */
int RingBuffer_Init(
                                    ring_buffer_t * const         p_ring_buffer,
                                    uint8_t       * const             p_storage,
                                    const uint16_t                 storage_size
                                                                               )
{
    if ((NULL == p_ring_buffer) || (NULL == p_storage) ||
        (storage_size < RING_BUFFER_MIN_SIZE_BYTES))
    {
        return -1;
    }

    p_ring_buffer->p_storage =    p_storage;
    p_ring_buffer->size      = storage_size;
    p_ring_buffer->head      =           0U;
    p_ring_buffer->tail      =           0U;

    return 0;
}

/**
 * @brief Write one byte, discarding the oldest byte when full.
 */
int RingBuffer_PushByte(ring_buffer_t * const p_ring_buffer, const uint8_t data)
{
    const int result = RingBuffer_Validate(p_ring_buffer);
    if (0 != result)
    {
        return result;
    }

    const uint16_t head      =                             p_ring_buffer->head;
    const uint16_t tail      =                             p_ring_buffer->tail;
    const int32_t  next_head = RingBuffer_NextIndex(head, p_ring_buffer->size);

    if (next_head < 0)
    {
        return -1;
    }

    if (next_head == (int32_t)tail)
    {
        /* Free one slot by advancing the read index. */
        const int32_t next_tail =
            RingBuffer_NextIndex(tail, p_ring_buffer->size);
        if (next_tail < 0)
        {
            return -1;
        }

        p_ring_buffer->tail = (uint16_t)next_tail;
    }

    p_ring_buffer->p_storage[head] =                data;
    p_ring_buffer->head            = (uint16_t)next_head;

    return 0;
}

/**
 * @brief Read one byte and advance the read index.
 *
 * @retval 0  A byte was read.
 * @retval -1 A pointer or the ring buffer state is invalid.
 * @retval -2 The ring buffer is empty.
 */
int RingBuffer_PopByte(
                                    ring_buffer_t * const         p_ring_buffer,
                                    uint8_t       * const                p_data
                                                                               )
{
    if (NULL == p_data)
    {
        return -1;
    }

    const int result = RingBuffer_Validate(p_ring_buffer);
    if (0 != result)
    {
        return result;
    }

    const uint16_t tail = p_ring_buffer->tail;
    if (p_ring_buffer->head == tail)
    {
        return -2;
    }

    const int32_t next_tail = RingBuffer_NextIndex(tail, p_ring_buffer->size);
    if (next_tail < 0)
    {
        return -1;
    }

    *p_data             = p_ring_buffer->p_storage[tail];
    p_ring_buffer->tail =            (uint16_t)next_tail;

    return 0;
}

/**
 * @brief Calculate the distance from the read index to the write index.
 */
int32_t RingBuffer_Available(const ring_buffer_t * const p_ring_buffer)
{
    const int result = RingBuffer_Validate(p_ring_buffer);
    if (0 != result)
    {
        return result;
    }

    const int32_t head = p_ring_buffer->head;
    const int32_t tail = p_ring_buffer->tail;

    if (head >= tail)
    {
        return head - tail;
    }

    /* The readable range crosses the end of storage. */
    return (int32_t)p_ring_buffer->size - (tail - head);
}

/**************************** Function Definitions ****************************/
