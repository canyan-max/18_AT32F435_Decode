/**
 ******************************************************************************
 *@file               :   project_config.h
 *@brief              :   Define product-level feature and buffer settings.
 *@version            :   V1.0
 *@note               :   1 tab == 4 spaces!  2026
 ******************************************************************************
 */

/* Define to prevent recursive inclusion ------------------------------------*/
#ifndef PROJECT_CONFIG_H
#define PROJECT_CONFIG_H

#ifdef __cplusplus
extern "C"
{
#endif

/* Includes -----------------------------------------------------------------*/

/* define -------------------------------------------------------------------*/
/* UART protocol task configuration. */
#define CONFIG_PROTO_UART_RX_FIFO_SIZE  8192U
#define CONFIG_PROTO_UART_READ_SIZE     256U
#define CONFIG_PROTO_TASK_STACK_SIZE    1024U

/* SD file read verification configuration. */
#define CONFIG_SD_TEST_FILE_PATH        "0:/test.mp3"
#define CONFIG_SD_TEST_DUMP_SIZE        1024U

/* MP3 playback configuration. Stack sizes use FreeRTOS StackType_t units. */
#define CONFIG_AUDIO_FILE_PATH           "0:/test.mp3"
#define CONFIG_AUDIO_TASK_STACK_SIZE     6144U
#define CONFIG_AUDIO_TASK_PRIORITY       2U
#define CONFIG_AUDIO_MP3_INPUT_SIZE      16384U
#define CONFIG_AUDIO_DMA_FRAME_COUNT     2304U

/* typedef ------------------------------------------------------------------*/

/* variables ----------------------------------------------------------------*/

/* function  ----------------------------------------------------------------*/

#ifdef __cplusplus
}
#endif

/* end of file --------------------------------------------------------------*/
#endif /* PROJECT_CONFIG_H */
