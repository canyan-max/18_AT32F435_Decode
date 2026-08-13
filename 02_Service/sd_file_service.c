/**
 ******************************************************************************
 *@file               :   sd_file_service.c
 *@brief              :   Provide SD card file service implementation.
 *@version            :   V1.0
 *@note               :   1 tab == 4 spaces!  2026
 ******************************************************************************
 */

/* Includes -----------------------------------------------------------------*/
#include <stddef.h>
#include "ff.h"
#include "plat_log.h"
#include "sd_file_service.h"

/* define   -----------------------------------------------------------------*/
#define SD_FILE_VOLUME_PATH       "0:"
#define SD_FILE_READ_BUFFER_SIZE  128U

/* typedef ------------------------------------------------------------------*/

/* variables ----------------------------------------------------------------*/
static FATFS sd_file_system;
static uint8_t sd_file_read_buffer[SD_FILE_READ_BUFFER_SIZE];
static uint8_t is_mounted;

/* Private  functions  ------------------------------------------------------*/

/* Exported functions -------------------------------------------------------*/
platform_err_t sd_file_service_init(void)
{
    FRESULT result;

    if(0U != is_mounted)
    {
        return PLATFORM_ERR_OK;
    }

    result = f_mount(&sd_file_system, SD_FILE_VOLUME_PATH, 1U);
    if(FR_OK != result)
    {
        plat_log_e("SD mount failed, FatFs error=%u", (unsigned int)result);
        return PLATFORM_ERR_HW;
    }

    is_mounted = 1U;
    plat_log_i("SD mount succeeded");
    return PLATFORM_ERR_OK;
}

platform_err_t sd_file_service_dump(const char *p_path, uint32_t max_bytes)
{
    FIL file;
    FRESULT result;
    UINT bytes_read;
    UINT request_size;
    uint32_t remaining;
    uint32_t total_read = 0U;

    if((NULL == p_path) || (0U == max_bytes) || (0U == is_mounted))
    {
        return PLATFORM_ERR_PARAM;
    }

    result = f_open(&file, p_path, FA_READ);
    if(FR_OK != result)
    {
        plat_log_e("SD open %s failed, FatFs error=%u",
                   p_path,
                   (unsigned int)result);
        return PLATFORM_ERR_HW;
    }

    plat_log_i("SD file=%s, size=%lu bytes, dump_limit=%lu bytes",
               p_path,
               (unsigned long)f_size(&file),
               (unsigned long)max_bytes);

    while(total_read < max_bytes)
    {
        remaining = max_bytes - total_read;
        request_size = (remaining < SD_FILE_READ_BUFFER_SIZE)
                           ? (UINT)remaining
                           : (UINT)SD_FILE_READ_BUFFER_SIZE;

        result = f_read(&file,
                        sd_file_read_buffer,
                        request_size,
                        &bytes_read);
        if(FR_OK != result)
        {
            plat_log_e("SD read failed, FatFs error=%u",
                       (unsigned int)result);
            (void)f_close(&file);
            return PLATFORM_ERR_HW;
        }

        if(0U == bytes_read)
        {
            break;
        }

        plat_log_hexdump("MP3",
                         16U,
                         sd_file_read_buffer,
                         (uint16_t)bytes_read);
        total_read += bytes_read;

        if(bytes_read < request_size)
        {
            break;
        }
    }

    result = f_close(&file);
    if(FR_OK != result)
    {
        plat_log_e("SD close failed, FatFs error=%u", (unsigned int)result);
        return PLATFORM_ERR_HW;
    }

    plat_log_i("SD dump complete, bytes=%lu", (unsigned long)total_read);
    return PLATFORM_ERR_OK;
}

/* end of file --------------------------------------------------------------*/
