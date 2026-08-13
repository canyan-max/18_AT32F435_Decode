/**
 ******************************************************************************
 *@file               :   bsp_cs4344.c
 *@brief              :   Drive the fixed board CS4344 through MCU I2S.
 *@version            :   V1.0
 *@note               :   1 tab == 4 spaces!  2026
 ******************************************************************************
 */

/* Includes -----------------------------------------------------------------*/
#include <stddef.h>
#include "bsp_cs4344.h"
#include "plat_i2s.h"

/* variables ----------------------------------------------------------------*/
static bsp_cs4344_cb_t cs4344_callback;
static uint8_t cs4344_is_started;

/* Private  functions  ------------------------------------------------------*/
static void bsp_cs4344_i2s_callback(plat_i2s_id_t id, plat_i2s_event_t event)
{
    bsp_cs4344_event_t cs4344_event = BSP_CS4344_EVENT_NONE;

    (void)id;
    if(0U != ((uint32_t)event & (uint32_t)PLAT_I2S_EVENT_HALF))
    {
        cs4344_event = (bsp_cs4344_event_t)(cs4344_event |
                                            BSP_CS4344_EVENT_BUFFER_HALF);
    }
    if(0U != ((uint32_t)event & (uint32_t)PLAT_I2S_EVENT_FULL))
    {
        cs4344_event = (bsp_cs4344_event_t)(cs4344_event |
                                            BSP_CS4344_EVENT_BUFFER_FULL);
    }
    if(0U != ((uint32_t)event & (uint32_t)PLAT_I2S_EVENT_ERROR))
    {
        cs4344_event = (bsp_cs4344_event_t)(cs4344_event |
                                            BSP_CS4344_EVENT_ERROR);
    }
    if((BSP_CS4344_EVENT_NONE != cs4344_event) &&
       (NULL != cs4344_callback))
    {
        cs4344_callback(cs4344_event);
    }
}

/* Exported functions -------------------------------------------------------*/
platform_err_t bsp_cs4344_set_callback(bsp_cs4344_cb_t callback)
{
    cs4344_callback = callback;
    return PLATFORM_ERR_OK;
}

platform_err_t bsp_cs4344_stream_start(uint32_t  sample_rate_hz,
                                       uint16_t *p_samples,
                                       uint16_t  sample_count)
{
    platform_err_t ret;

    if((NULL == p_samples) || (0U == sample_count) ||
       (0U != (sample_count & 1U)))
    {
        return PLATFORM_ERR_PARAM;
    }
    if(0U != cs4344_is_started)
    {
        return PLATFORM_ERR_BUSY;
    }
    ret = plat_i2s_set_callback(PLAT_I2S_AUDIO_1,
                                bsp_cs4344_i2s_callback);
    if(PLATFORM_ERR_OK == ret)
    {
        ret = plat_i2s_configure(PLAT_I2S_AUDIO_1, sample_rate_hz);
    }
    if(PLATFORM_ERR_OK == ret)
    {
        ret = plat_i2s_start(PLAT_I2S_AUDIO_1,
                             p_samples,
                             sample_count);
    }
    if(PLATFORM_ERR_OK == ret)
    {
        cs4344_is_started = 1U;
    }
    return ret;
}

platform_err_t bsp_cs4344_stream_stop(void)
{
    platform_err_t ret;

    ret = plat_i2s_stop(PLAT_I2S_AUDIO_1);
    cs4344_is_started = 0U;
    return ret;
}

/* end of file --------------------------------------------------------------*/
