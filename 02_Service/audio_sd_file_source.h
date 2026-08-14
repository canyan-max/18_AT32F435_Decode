/**
 ******************************************************************************
 *@file               :   audio_sd_file_source.h
 *@brief              :   Adapt one SD FatFs file to an audio byte source.
 *@version            :   V1.0
 *@note               :   1 tab == 4 spaces!  2026
 ******************************************************************************
 */
#ifndef AUDIO_SD_FILE_SOURCE_H
#define AUDIO_SD_FILE_SOURCE_H

#ifdef __cplusplus
extern "C"
{
#endif

/* Includes -----------------------------------------------------------------*/
#include "audio_data_source.h"
#include "plat_error.h"

/* function  ----------------------------------------------------------------*/
/**
  * @brief            : Open one SD file and return a borrowed byte source.
  * @retval           : PLATFORM_ERR_OK, PLATFORM_ERR_PARAM,
  *                     PLATFORM_ERR_BUSY or PLATFORM_ERR_HW.
  * @param[in]        : p_path FatFs file path.
  * @param[out]       : p_source Source valid until
  *                     audio_sd_file_source_close().
  */
platform_err_t audio_sd_file_source_open(const char          *p_path,
                                         audio_data_source_t *p_source);

/**
  * @brief            : Close the current SD audio file.
  * @retval           : PLATFORM_ERR_OK or PLATFORM_ERR_HW.
  * @note             : The source must no longer be used by the player.
  */
platform_err_t audio_sd_file_source_close(void);

#ifdef __cplusplus
}
#endif

#endif /* AUDIO_SD_FILE_SOURCE_H */
