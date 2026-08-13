/**
 ******************************************************************************
 *@file               :   plat_i2s.h
 *@brief              :   Provide logical I2S transmit APIs.
 *@version            :   V1.0
 *@note               :   1 tab == 4 spaces!  2026
 ******************************************************************************
 */
#ifndef PLAT_I2S_H
#define PLAT_I2S_H

#ifdef __cplusplus
extern "C"
{
#endif

/* Includes -----------------------------------------------------------------*/
#include <stdint.h>
#include "plat_error.h"

/* define -------------------------------------------------------------------*/

/* typedef ------------------------------------------------------------------*/
typedef enum PLAT_I2S_ID_T
{
    PLAT_I2S_AUDIO_1 = 0U,
    PLAT_I2S_NUM
} plat_i2s_id_t;

typedef enum PLAT_I2S_EVENT_T
{
    PLAT_I2S_EVENT_NONE  = 0U,
    PLAT_I2S_EVENT_HALF  = (1U << 0),
    PLAT_I2S_EVENT_FULL  = (1U << 1),
    PLAT_I2S_EVENT_ERROR = (1U << 2)
} plat_i2s_event_t;

typedef void (*plat_i2s_cb_t)(plat_i2s_id_t id, plat_i2s_event_t event);

/* variables ----------------------------------------------------------------*/

/* function  ----------------------------------------------------------------*/
platform_err_t plat_i2s_configure(plat_i2s_id_t id, uint32_t sample_rate_hz);
platform_err_t plat_i2s_start(plat_i2s_id_t id,
                              uint16_t     *p_samples,
                              uint16_t      sample_count);
platform_err_t plat_i2s_stop(plat_i2s_id_t id);
platform_err_t plat_i2s_set_callback(plat_i2s_id_t id, plat_i2s_cb_t callback);
void plat_i2s_tx_dma_irq_handler(plat_i2s_id_t id);

#ifdef __cplusplus
}
#endif

#endif /* PLAT_I2S_H */
