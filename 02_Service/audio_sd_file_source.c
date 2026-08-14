/**
 ******************************************************************************
 *@file               :   audio_sd_file_source.c
 *@brief              :   Adapt one SD FatFs file to an audio byte source.
 *@version            :   V1.0
 *@note               :   1 tab == 4 spaces!  2026
 ******************************************************************************
 */

/* Includes -----------------------------------------------------------------*/
#include <stddef.h>
#include "audio_sd_file_source.h"
#include "ff.h"
#include "sd_file_service.h"

/* variables ----------------------------------------------------------------*/
static FIL     audio_sd_file;
static uint8_t audio_sd_file_is_open;

/* Private  functions  ------------------------------------------------------*/
static audio_data_source_read_ret_t
audio_sd_file_source_read(void     *p_context,
                          uint8_t  *p_buffer,
                          uint32_t  buffer_size,
                          uint32_t *p_read_size)
{
    FIL    *p_file = (FIL *)p_context;
    FRESULT result;
    UINT    bytes_read;

    if((NULL == p_file) || (NULL == p_buffer) || (NULL == p_read_size) ||
       (0U == buffer_size) || (0U == audio_sd_file_is_open))
    {
        return AUDIO_DATA_SOURCE_READ_ERROR;
    }
    *p_read_size = 0U;
    result       = f_read(p_file, p_buffer, (UINT)buffer_size, &bytes_read);
    if(FR_OK != result)
    {
        return AUDIO_DATA_SOURCE_READ_ERROR;
    }
    *p_read_size = (uint32_t)bytes_read;
    return (bytes_read < (UINT)buffer_size) ? AUDIO_DATA_SOURCE_READ_EOF
                                            : AUDIO_DATA_SOURCE_READ_OK;
}

/* Exported functions -------------------------------------------------------*/
platform_err_t audio_sd_file_source_open(const char          *p_path,
                                         audio_data_source_t *p_source)
{
    platform_err_t ret;
    FRESULT        result;

    if((NULL == p_path) || (NULL == p_source))
    {
        return PLATFORM_ERR_PARAM;
    }
    if(0U != audio_sd_file_is_open)
    {
        return PLATFORM_ERR_BUSY;
    }
    ret = sd_file_service_init();
    if(PLATFORM_ERR_OK != ret)
    {
        return ret;
    }
    result = f_open(&audio_sd_file, p_path, FA_READ);
    if(FR_OK != result)
    {
        return PLATFORM_ERR_HW;
    }
    audio_sd_file_is_open = 1U;
    p_source->p_context   = &audio_sd_file;
    p_source->read        = audio_sd_file_source_read;
    return PLATFORM_ERR_OK;
}

platform_err_t audio_sd_file_source_close(void)
{
    FRESULT result;

    if(0U == audio_sd_file_is_open)
    {
        return PLATFORM_ERR_OK;
    }
    result                = f_close(&audio_sd_file);
    audio_sd_file_is_open = 0U;
    return (FR_OK == result) ? PLATFORM_ERR_OK : PLATFORM_ERR_HW;
}

/* end of file --------------------------------------------------------------*/
