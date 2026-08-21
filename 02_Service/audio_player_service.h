/**
 ******************************************************************************
 *@file               :   audio_player_service.h
 *@brief              :   Decode an MP3 byte source to the board audio output.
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
#include "audio_data_source.h"
#include "plat_error.h"

typedef enum AUDIO_PLAYER_WORK_T
{
    AUDIO_PLAYER_WORK_NONE               = 0U,
    AUDIO_PLAYER_WORK_REFILL_FIRST_HALF  = (1U << 0),
    AUDIO_PLAYER_WORK_REFILL_SECOND_HALF = (1U << 1),
    AUDIO_PLAYER_WORK_OUTPUT_ERROR       = (1U << 2)
} audio_player_work_t;

typedef enum AUDIO_PLAYER_PROCESS_RESULT_T
{
    AUDIO_PLAYER_PROCESS_CONTINUE = 0U,
    AUDIO_PLAYER_PROCESS_FINISHED
} audio_player_process_result_t;

typedef void (*audio_player_notify_from_isr_fn_t)(void                *p_context,
                                                  audio_player_work_t  work);

/**
  * @brief            : Bind the one scheduler notification port while stopped.
  * @retval           : PLATFORM_ERR_OK or PLATFORM_ERR_BUSY.
  * @param[in]        : notify Callback invoked only from the audio DMA ISR;
  *                     NULL removes the current binding.
  * @param[in]        : p_context Caller-owned context passed to notify.
  * @note             : The callback may only save work and invoke an RTOS
  *                     FromISR notification. It must not block, decode, access
  *                     files, log, or start/stop the player.
  */
platform_err_t audio_player_service_set_notify_from_isr(
    audio_player_notify_from_isr_fn_t notify,
    void                            *p_context);
/**
  * @brief            : Start decoding and playing an MP3 byte source.
  * @retval           : PLATFORM_ERR_OK, PLATFORM_ERR_PARAM,
  *                     PLATFORM_ERR_BUSY or PLATFORM_ERR_HW.
  * @param[in]        : p_source Borrowed synchronous byte source.
  * @note             : The source and its context must remain valid until
  *                     audio_player_service_stop(). Reads occur only in the
  *                     caller's task context, never in the DMA ISR.
  */
platform_err_t audio_player_service_start(
    const audio_data_source_t *p_source);
platform_err_t audio_player_service_process(
    audio_player_work_t            work,
    audio_player_process_result_t *p_result);
platform_err_t audio_player_service_stop(void);
uint32_t audio_player_service_sample_rate_get(void);

#ifdef __cplusplus
}
#endif

#endif /* AUDIO_PLAYER_SERVICE_H */
