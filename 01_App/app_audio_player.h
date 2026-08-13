/**
 ******************************************************************************
 *@file               :   app_audio_player.h
 *@brief              :   Provide the FreeRTOS MP3 playback task entry.
 *@version            :   V1.0
 *@note               :   1 tab == 4 spaces!  2026
 ******************************************************************************
 */
#ifndef APP_AUDIO_PLAYER_H
#define APP_AUDIO_PLAYER_H

#ifdef __cplusplus
extern "C"
{
#endif

#include "plat_error.h"

platform_err_t app_audio_player_task_create(void);

#ifdef __cplusplus
}
#endif

#endif /* APP_AUDIO_PLAYER_H */
