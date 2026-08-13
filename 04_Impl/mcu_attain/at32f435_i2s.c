/**
 ******************************************************************************
 *@file               :   at32f435_i2s.c
 *@brief              :   Provide the AT32F435 I2S transmit implementation.
 *@version            :   V1.0
 *@note               :   1 tab == 4 spaces!  2026
 ******************************************************************************
 */

/* Includes -----------------------------------------------------------------*/
#include <stddef.h>
#include "plat_i2s.h"
#include "wk_dma.h"
#include "wk_i2s.h"

/* define   -----------------------------------------------------------------*/

/* typedef ------------------------------------------------------------------*/
typedef struct AT32F435_I2S_CFG_T
{
    spi_type         *p_i2s;
    dma_channel_type *p_tx_dma;
    uint32_t          dma_half_flag;
    uint32_t          dma_full_flag;
    uint32_t          dma_error_flag;
} at32f435_i2s_cfg_t;

/* variables ----------------------------------------------------------------*/
static const at32f435_i2s_cfg_t i2s_cfg[PLAT_I2S_NUM] =
{
    {SPI1, DMA1_CHANNEL1, DMA1_HDT1_FLAG, DMA1_FDT1_FLAG, DMA1_DTERR1_FLAG}
};
static plat_i2s_cb_t i2s_callback[PLAT_I2S_NUM];
static uint8_t i2s_is_started[PLAT_I2S_NUM];

/* Private  functions  ------------------------------------------------------*/
static platform_err_t at32f435_i2s_rate_get(uint32_t sample_rate_hz,
                                            i2s_audio_sampling_freq_type *p_rate)
{
    if(NULL == p_rate)
    {
        return PLATFORM_ERR_PARAM;
    }

    switch(sample_rate_hz)
    {
        case 8000U:
            *p_rate = I2S_AUDIO_FREQUENCY_8K;
            break;
        case 11025U:
            *p_rate = I2S_AUDIO_FREQUENCY_11_025K;
            break;
        case 16000U:
            *p_rate = I2S_AUDIO_FREQUENCY_16K;
            break;
        case 22050U:
            *p_rate = I2S_AUDIO_FREQUENCY_22_05K;
            break;
        case 32000U:
            *p_rate = I2S_AUDIO_FREQUENCY_32K;
            break;
        case 44100U:
            *p_rate = I2S_AUDIO_FREQUENCY_44_1K;
            break;
        case 48000U:
            *p_rate = I2S_AUDIO_FREQUENCY_48K;
            break;
        default:
            return PLATFORM_ERR_PARAM;
    }
    return PLATFORM_ERR_OK;
}

/* Exported functions -------------------------------------------------------*/
platform_err_t plat_i2s_configure(plat_i2s_id_t id, uint32_t sample_rate_hz)
{
    i2s_init_type init;
    i2s_audio_sampling_freq_type rate;

    if(id >= PLAT_I2S_NUM)
    {
        return PLATFORM_ERR_PARAM;
    }
    if(0U != i2s_is_started[id])
    {
        return PLATFORM_ERR_BUSY;
    }
    if(PLATFORM_ERR_OK != at32f435_i2s_rate_get(sample_rate_hz, &rate))
    {
        return PLATFORM_ERR_PARAM;
    }

    i2s_enable(i2s_cfg[id].p_i2s, FALSE);
    i2s_default_para_init(&init);
    init.operation_mode = I2S_MODE_MASTER_TX;
    init.audio_protocol = I2S_AUDIO_PROTOCOL_PHILLIPS;
    init.data_channel_format = I2S_DATA_16BIT_CHANNEL_16BIT;
    init.audio_sampling_freq = rate;
    init.clock_polarity = I2S_CLOCK_POLARITY_LOW;
    init.mclk_output_enable = TRUE;
    i2s_init(i2s_cfg[id].p_i2s, &init);
    spi_i2s_dma_transmitter_enable(i2s_cfg[id].p_i2s, TRUE);
    return PLATFORM_ERR_OK;
}

platform_err_t plat_i2s_start(plat_i2s_id_t id,
                              uint16_t     *p_samples,
                              uint16_t      sample_count)
{
    const at32f435_i2s_cfg_t *p_cfg;

    if((id >= PLAT_I2S_NUM) || (NULL == p_samples) ||
       (0U == sample_count) || (0U != (sample_count & 1U)))
    {
        return PLATFORM_ERR_PARAM;
    }
    if(0U != i2s_is_started[id])
    {
        return PLATFORM_ERR_BUSY;
    }

    p_cfg = &i2s_cfg[id];
    dma_channel_enable(p_cfg->p_tx_dma, FALSE);
    dma_flag_clear(p_cfg->dma_half_flag | p_cfg->dma_full_flag |
                   p_cfg->dma_error_flag);
    wk_dma_channel_config(p_cfg->p_tx_dma,
                          (uint32_t)&p_cfg->p_i2s->dt,
                          (uint32_t)p_samples,
                          sample_count);
    p_cfg->p_tx_dma->ctrl_bit.lm = TRUE;
    dma_interrupt_enable(p_cfg->p_tx_dma, DMA_HDT_INT, TRUE);
    dma_interrupt_enable(p_cfg->p_tx_dma, DMA_FDT_INT, TRUE);
    dma_interrupt_enable(p_cfg->p_tx_dma, DMA_DTERR_INT, TRUE);
    i2s_is_started[id] = 1U;
    dma_channel_enable(p_cfg->p_tx_dma, TRUE);
    i2s_enable(p_cfg->p_i2s, TRUE);
    return PLATFORM_ERR_OK;
}

platform_err_t plat_i2s_stop(plat_i2s_id_t id)
{
    if(id >= PLAT_I2S_NUM)
    {
        return PLATFORM_ERR_PARAM;
    }
    dma_channel_enable(i2s_cfg[id].p_tx_dma, FALSE);
    i2s_enable(i2s_cfg[id].p_i2s, FALSE);
    i2s_is_started[id] = 0U;
    return PLATFORM_ERR_OK;
}

platform_err_t plat_i2s_set_callback(plat_i2s_id_t id, plat_i2s_cb_t callback)
{
    if(id >= PLAT_I2S_NUM)
    {
        return PLATFORM_ERR_PARAM;
    }
    i2s_callback[id] = callback;
    return PLATFORM_ERR_OK;
}

void plat_i2s_tx_dma_irq_handler(plat_i2s_id_t id)
{
    const at32f435_i2s_cfg_t *p_cfg;
    plat_i2s_event_t event = PLAT_I2S_EVENT_NONE;

    if(id >= PLAT_I2S_NUM)
    {
        return;
    }
    p_cfg = &i2s_cfg[id];
    if(RESET != dma_interrupt_flag_get(p_cfg->dma_half_flag))
    {
        dma_flag_clear(p_cfg->dma_half_flag);
        event = (plat_i2s_event_t)(event | PLAT_I2S_EVENT_HALF);
    }
    if(RESET != dma_interrupt_flag_get(p_cfg->dma_full_flag))
    {
        dma_flag_clear(p_cfg->dma_full_flag);
        event = (plat_i2s_event_t)(event | PLAT_I2S_EVENT_FULL);
    }
    if(RESET != dma_interrupt_flag_get(p_cfg->dma_error_flag))
    {
        dma_flag_clear(p_cfg->dma_error_flag);
        event = (plat_i2s_event_t)(event | PLAT_I2S_EVENT_ERROR);
    }
    if((PLAT_I2S_EVENT_NONE != event) && (NULL != i2s_callback[id]))
    {
        i2s_callback[id](id, event);
    }
}

/* end of file --------------------------------------------------------------*/
