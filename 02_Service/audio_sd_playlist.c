/**
 ******************************************************************************
 *@file               :   audio_sd_playlist.c
 *@brief              :   Enumerate MP3 files from one SD card directory.
 *@version            :   V1.0
 *@note               :   1 tab == 4 spaces!  2026
 ******************************************************************************
 */

/* Includes -----------------------------------------------------------------*/
#include <string.h>
#include "audio_sd_playlist.h"
#include "ff.h"
#include "sd_file_service.h"

/* variables ----------------------------------------------------------------*/
static DIR audio_playlist_directory_handle;
static char audio_playlist_directory[AUDIO_SD_PLAYLIST_PATH_SIZE];
static uint8_t audio_playlist_is_open;

/* Private functions --------------------------------------------------------*/
static uint8_t audio_sd_playlist_is_mp3(const char *p_name)
{
    size_t name_length;
    const char *p_extension;

    if(NULL == p_name)
    {
        return 0U;
    }

    name_length = strlen(p_name);
    if(name_length < 4U)
    {
        return 0U;
    }

    p_extension = &p_name[name_length - 4U];
    if(p_extension[0] != '.')
    {
        return 0U;
    }
    if((p_extension[1] != 'm') && (p_extension[1] != 'M'))
    {
        return 0U;
    }
    if((p_extension[2] != 'p') && (p_extension[2] != 'P'))
    {
        return 0U;
    }
    if(p_extension[3] != '3')
    {
        return 0U;
    }

    return 1U;
}

static platform_err_t audio_sd_playlist_build_path(const char *p_name,
                                                    char       *p_path,
                                                    uint16_t    path_size)
{
    size_t directory_length;
    size_t name_length;
    size_t separator_length;
    size_t required_size;

    directory_length = strlen(audio_playlist_directory);
    name_length = strlen(p_name);
    separator_length = 0U;
    if((directory_length > 0U) &&
       (audio_playlist_directory[directory_length - 1U] != '/'))
    {
        separator_length = 1U;
    }

    required_size = directory_length + separator_length + name_length + 1U;
    if(required_size > (size_t)path_size)
    {
        return PLATFORM_ERR_PARAM;
    }

    (void)memcpy(p_path, audio_playlist_directory, directory_length);
    if(separator_length != 0U)
    {
        p_path[directory_length] = '/';
    }
    (void)memcpy(&p_path[directory_length + separator_length],
                 p_name,
                 name_length + 1U);

    return PLATFORM_ERR_OK;
}

/* Exported functions -------------------------------------------------------*/
platform_err_t audio_sd_playlist_open(const char *p_directory)
{
    FRESULT result;
    size_t directory_length;
    platform_err_t ret;

    if((NULL == p_directory) || ('\0' == p_directory[0]))
    {
        return PLATFORM_ERR_PARAM;
    }
    if(0U != audio_playlist_is_open)
    {
        return PLATFORM_ERR_BUSY;
    }

    directory_length = strlen(p_directory);
    if(directory_length >= sizeof(audio_playlist_directory))
    {
        return PLATFORM_ERR_PARAM;
    }

    ret = sd_file_service_init();
    if(PLATFORM_ERR_OK != ret)
    {
        return ret;
    }

    result = f_opendir(&audio_playlist_directory_handle, p_directory);
    if(FR_OK != result)
    {
        return PLATFORM_ERR_HW;
    }

    (void)memcpy(audio_playlist_directory, p_directory, directory_length + 1U);
    audio_playlist_is_open = 1U;
    return PLATFORM_ERR_OK;
}

platform_err_t audio_sd_playlist_next(char     *p_path,
                                      uint16_t  path_size,
                                      uint8_t  *p_has_file)
{
    FILINFO file_info;
    FRESULT result;
    platform_err_t ret;

    if((NULL == p_path) || (0U == path_size) || (NULL == p_has_file))
    {
        return PLATFORM_ERR_PARAM;
    }
    if(0U == audio_playlist_is_open)
    {
        return PLATFORM_ERR_PARAM;
    }

    p_path[0] = '\0';
    *p_has_file = 0U;

    for(;;)
    {
        result = f_readdir(&audio_playlist_directory_handle, &file_info);
        if(FR_OK != result)
        {
            return PLATFORM_ERR_HW;
        }
        if('\0' == file_info.fname[0])
        {
            return PLATFORM_ERR_OK;
        }
        if(0U != (file_info.fattrib & AM_DIR))
        {
            continue;
        }
        if(0U == audio_sd_playlist_is_mp3(file_info.fname))
        {
            continue;
        }

        ret = audio_sd_playlist_build_path(file_info.fname, p_path, path_size);
        if(PLATFORM_ERR_OK != ret)
        {
            return ret;
        }

        *p_has_file = 1U;
        return PLATFORM_ERR_OK;
    }
}

platform_err_t audio_sd_playlist_close(void)
{
    FRESULT result;

    if(0U == audio_playlist_is_open)
    {
        return PLATFORM_ERR_OK;
    }

    result = f_closedir(&audio_playlist_directory_handle);
    audio_playlist_is_open = 0U;
    audio_playlist_directory[0] = '\0';
    if(FR_OK != result)
    {
        return PLATFORM_ERR_HW;
    }

    return PLATFORM_ERR_OK;
}

/* end of file --------------------------------------------------------------*/
