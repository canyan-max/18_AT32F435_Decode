/**
 ******************************************************************************
 *@file               :   bsp_cs4344.h
 *@brief              :   Provide the fixed board CS4344 audio output.
 *@version            :   V1.0
 *@note               :   1 tab == 4 spaces!  2026
 ******************************************************************************
 */
#ifndef BSP_CS4344_H
#define BSP_CS4344_H

#ifdef __cplusplus
extern "C"
{
#endif

/* Includes -----------------------------------------------------------------*/
#include <stdint.h>
#include "plat_error.h"

/* typedef ------------------------------------------------------------------*/
typedef enum BSP_CS4344_EVENT_T
{
    BSP_CS4344_EVENT_NONE        = 0U,
    BSP_CS4344_EVENT_BUFFER_HALF = (1U << 0),
    BSP_CS4344_EVENT_BUFFER_FULL = (1U << 1),
    BSP_CS4344_EVENT_ERROR       = (1U << 2)
} bsp_cs4344_event_t;

typedef void (*bsp_cs4344_cb_t)(bsp_cs4344_event_t event);

/* function  ----------------------------------------------------------------*/
/**
  * @brief            : Register the CS4344 stream event callback.
  * @retval           : PLATFORM_ERR_OK.
  * @param[in]        : callback Callback invoked in DMA ISR context; NULL
  *                     removes the current callback.
  */
platform_err_t bsp_cs4344_set_callback(bsp_cs4344_cb_t callback);

/**
  * @brief            : Start a 16-bit stereo PCM stream to the CS4344.
  * @retval           : PLATFORM_ERR_OK, PLATFORM_ERR_PARAM or
  *                     PLATFORM_ERR_BUSY.
  * @param[in]        : sample_rate_hz PCM sample rate.
  * @param[in]        : p_samples Caller-owned interleaved stereo buffer.
  * @param[in]        : sample_count Total number of 16-bit channel samples.
  * @note             : The buffer remains owned by the caller and must stay
  *                     valid and writable until bsp_cs4344_stream_stop().
  */
platform_err_t bsp_cs4344_stream_start(uint32_t  sample_rate_hz,
                                       uint16_t *p_samples,
                                       uint16_t  sample_count);

/**
  * @brief            : Stop the CS4344 PCM stream.
  * @retval           : PLATFORM_ERR_OK.
  */
platform_err_t bsp_cs4344_stream_stop(void);

#ifdef __cplusplus
}
#endif

#endif /* BSP_CS4344_H */
