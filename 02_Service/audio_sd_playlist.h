/**
 ******************************************************************************
 *@file               :   audio_sd_playlist.h
 *@brief              :   Enumerate MP3 files from one SD card directory.
 *@version            :   V1.0
 *@note               :   1 tab == 4 spaces!  2026
 ******************************************************************************
 */
#ifndef AUDIO_SD_PLAYLIST_H
#define AUDIO_SD_PLAYLIST_H

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdint.h>
#include "plat_error.h"

#define AUDIO_SD_PLAYLIST_PATH_SIZE 320U

/**
  * @brief            : Open one directory for sequential MP3 enumeration.
  * @retval           : PLATFORM_ERR_OK, PLATFORM_ERR_PARAM,
  *                     PLATFORM_ERR_BUSY or PLATFORM_ERR_HW.
  * @param[in]        : p_directory Absolute FatFs directory path.
  */
platform_err_t audio_sd_playlist_open(const char *p_directory);
/**
  * @brief            : Get the next regular file with an .mp3 extension.
  * @retval           : PLATFORM_ERR_OK, PLATFORM_ERR_PARAM or PLATFORM_ERR_HW.
  * @param[out]       : p_path Complete path for the next MP3 file.
  * @param[in]        : path_size Available bytes in p_path.
  * @param[out]       : p_has_file 1 when p_path contains a file, otherwise 0
  *                     when the directory has been exhausted.
  * @note             : Files are returned in FatFs directory order. Nested
  *                     directories are not traversed.
  */
platform_err_t audio_sd_playlist_next(char     *p_path,
                                      uint16_t  path_size,
                                      uint8_t  *p_has_file);
/**
  * @brief            : Close the current directory enumeration.
  * @retval           : PLATFORM_ERR_OK or PLATFORM_ERR_HW.
  */
platform_err_t audio_sd_playlist_close(void);

#ifdef __cplusplus
}
#endif

#endif /* AUDIO_SD_PLAYLIST_H */
