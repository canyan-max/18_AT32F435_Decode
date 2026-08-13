/**
 ******************************************************************************
 *@file               :   sd_file_service.h
 *@brief              :   Provide SD card file service APIs.
 *@version            :   V1.0
 *@note               :   1 tab == 4 spaces!  2026
 ******************************************************************************
 */

/* Define to prevent recursive inclusion ------------------------------------*/
#ifndef SD_FILE_SERVICE_H
#define SD_FILE_SERVICE_H

#ifdef __cplusplus
extern "C"
{
#endif

/* Includes -----------------------------------------------------------------*/
#include <stdint.h>
#include "plat_error.h"

/* define -------------------------------------------------------------------*/

/* typedef ------------------------------------------------------------------*/

/* variables ----------------------------------------------------------------*/

/* function  ----------------------------------------------------------------*/
/**
  * @brief            : [sd_file_service_init] Mount the SD card file system.
  * @retval           : [PLATFORM_ERR_OK] File system mounted successfully.
  * @retval           : [PLATFORM_ERR_HW] FatFs mount failed.
  */
platform_err_t sd_file_service_init(void);

/**
  * @brief            : [sd_file_service_dump] Read a file and print its data
  *                     to the log UART in hexadecimal form.
  * @retval           : [PLATFORM_ERR_OK] File data was read and printed.
  * @retval           : [PLATFORM_ERR_PARAM] Path is NULL, size is zero, or
  *                     the service has not been initialized.
  * @retval           : [PLATFORM_ERR_HW] FatFs open, read, or close failed.
  * @param[in]        : [p_path FatFs file path]
  * @param[in]        : [max_bytes Maximum number of bytes to print]
  */
platform_err_t sd_file_service_dump(const char *p_path, uint32_t max_bytes);

#ifdef __cplusplus
}
#endif

/* end of file --------------------------------------------------------------*/
#endif /* SD_FILE_SERVICE_H */
