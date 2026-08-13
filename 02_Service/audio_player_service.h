/**
 ******************************************************************************
 *@file               :   audio_player_service.h
 *@brief              :   Stream an MP3 file to the board I2S audio output.
 *@version            :   V1.0
 *@note               :   1 tab == 4 spaces!  2026
 ******************************************************************************
 */
#ifndef AUDIO_PLAYER_SERVICE_H
#define AUDIO_PLAYER_SERVICE_H

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdint.h>
#include "plat_error.h"

typedef enum AUDIO_PLAYER_EVENT_T
{
    AUDIO_PLAYER_EVENT_NONE        = 0U,
    AUDIO_PLAYER_EVENT_BUFFER_HALF = (1U << 0),
    AUDIO_PLAYER_EVENT_BUFFER_FULL = (1U << 1),
    AUDIO_PLAYER_EVENT_ERROR       = (1U << 2)
} audio_player_event_t;

typedef void (*audio_player_cb_t)(audio_player_event_t event);

platform_err_t audio_player_service_set_callback(audio_player_cb_t callback);
platform_err_t audio_player_service_start(const char *p_path);
platform_err_t audio_player_service_process(uint32_t event_flags);
platform_err_t audio_player_service_stop(void);
uint32_t audio_player_service_sample_rate_get(void);

#ifdef __cplusplus
}
#endif

#endif /* AUDIO_PLAYER_SERVICE_H */
