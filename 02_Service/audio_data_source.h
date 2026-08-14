/**
 ******************************************************************************
 *@file               :   audio_data_source.h
 *@brief              :   Define the compressed audio byte-source contract.
 *@version            :   V1.0
 *@note               :   1 tab == 4 spaces!  2026
 ******************************************************************************
 */
#ifndef AUDIO_DATA_SOURCE_H
#define AUDIO_DATA_SOURCE_H

#ifdef __cplusplus
extern "C"
{
#endif

/* Includes -----------------------------------------------------------------*/
#include <stdint.h>

/* typedef ------------------------------------------------------------------*/
typedef enum AUDIO_DATA_SOURCE_READ_RET_T
{
    AUDIO_DATA_SOURCE_READ_OK = 0U,
    AUDIO_DATA_SOURCE_READ_EOF,
    AUDIO_DATA_SOURCE_READ_ERROR
} audio_data_source_read_ret_t;

/**
  * @brief            : Read compressed audio bytes synchronously.
  * @retval           : AUDIO_DATA_SOURCE_READ_OK when at least one byte was
  *                     read and more data may follow.
  * @retval           : AUDIO_DATA_SOURCE_READ_EOF when the returned bytes are
  *                     the final bytes; p_read_size may be zero.
  * @retval           : AUDIO_DATA_SOURCE_READ_ERROR on a source failure.
  * @param[in]        : p_context Source-owned context.
  * @param[out]       : p_buffer Caller-owned destination buffer.
  * @param[in]        : buffer_size Writable destination capacity in bytes.
  * @param[out]       : p_read_size Number of bytes written, never greater
  *                     than buffer_size.
  * @note             : Called only from the playback task context. The source
  *                     must not retain p_buffer after the call returns.
  */
typedef audio_data_source_read_ret_t (*audio_data_source_read_fn_t)(
    void     *p_context,
    uint8_t  *p_buffer,
    uint32_t  buffer_size,
    uint32_t *p_read_size);

typedef struct AUDIO_DATA_SOURCE_T
{
    void                        *p_context;
    audio_data_source_read_fn_t  read;
} audio_data_source_t;

#ifdef __cplusplus
}
#endif

#endif /* AUDIO_DATA_SOURCE_H */
