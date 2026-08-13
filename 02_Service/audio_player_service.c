/**
 ******************************************************************************
 *@file               :   audio_player_service.c
 *@brief              :   Stream an MP3 file through minimp3 and I2S DMA.
 *@version            :   V1.0
 *@note               :   1 tab == 4 spaces!  2026
 ******************************************************************************
 */

/* Includes -----------------------------------------------------------------*/
#include <stddef.h>
#include <string.h>
#include "audio_player_service.h"
#include "bsp_cs4344.h"
#include "ff.h"
#include "minimp3.h"
#include "project_config.h"
#include "sd_file_service.h"

/* define   -----------------------------------------------------------------*/
#define AUDIO_CHANNEL_COUNT             2U
#define AUDIO_HALF_FRAME_COUNT          (CONFIG_AUDIO_DMA_FRAME_COUNT / 2U)
#define AUDIO_HALF_SAMPLE_COUNT         (AUDIO_HALF_FRAME_COUNT * AUDIO_CHANNEL_COUNT)
#define AUDIO_DMA_SAMPLE_COUNT          (CONFIG_AUDIO_DMA_FRAME_COUNT * AUDIO_CHANNEL_COUNT)

/* variables ----------------------------------------------------------------*/
static FIL audio_file;
static mp3dec_t audio_decoder;
static mp3d_sample_t audio_decoded_pcm[MINIMP3_MAX_SAMPLES_PER_FRAME];
static uint8_t audio_mp3_input[CONFIG_AUDIO_MP3_INPUT_SIZE];
static uint16_t audio_dma_buffer[AUDIO_DMA_SAMPLE_COUNT];
static uint32_t audio_input_offset;
static uint32_t audio_input_size;
static uint32_t audio_sample_rate;
static uint8_t audio_file_open;
static uint8_t audio_end_of_file;
static uint8_t audio_is_started;
static audio_player_cb_t audio_player_callback;

/* Private  functions  ------------------------------------------------------*/
static void audio_player_cs4344_callback(bsp_cs4344_event_t event)
{
    audio_player_event_t player_event = AUDIO_PLAYER_EVENT_NONE;

    if(0U != ((uint32_t)event & (uint32_t)BSP_CS4344_EVENT_BUFFER_HALF))
    {
        player_event = (audio_player_event_t)(player_event |
                                              AUDIO_PLAYER_EVENT_BUFFER_HALF);
    }
    if(0U != ((uint32_t)event & (uint32_t)BSP_CS4344_EVENT_BUFFER_FULL))
    {
        player_event = (audio_player_event_t)(player_event |
                                              AUDIO_PLAYER_EVENT_BUFFER_FULL);
    }
    if(0U != ((uint32_t)event & (uint32_t)BSP_CS4344_EVENT_ERROR))
    {
        player_event = (audio_player_event_t)(player_event |
                                              AUDIO_PLAYER_EVENT_ERROR);
    }
    if((AUDIO_PLAYER_EVENT_NONE != player_event) &&
       (NULL != audio_player_callback))
    {
        audio_player_callback(player_event);
    }
}

static platform_err_t audio_input_refill(void)
{
    FRESULT result;
    UINT bytes_read;
    uint32_t tail_offset;
    uint32_t free_size;

    if(0U != audio_end_of_file)
    {
        return PLATFORM_ERR_OK;
    }
    if((audio_input_offset > 0U) &&
       ((audio_input_offset + audio_input_size) >= CONFIG_AUDIO_MP3_INPUT_SIZE))
    {
        memmove(audio_mp3_input,
                &audio_mp3_input[audio_input_offset],
                audio_input_size);
        audio_input_offset = 0U;
    }
    tail_offset = audio_input_offset + audio_input_size;
    free_size = CONFIG_AUDIO_MP3_INPUT_SIZE - tail_offset;
    if(0U == free_size)
    {
        return PLATFORM_ERR_OK;
    }
    result = f_read(&audio_file,
                    &audio_mp3_input[tail_offset],
                    (UINT)free_size,
                    &bytes_read);
    if(FR_OK != result)
    {
        return PLATFORM_ERR_HW;
    }
    audio_input_size += bytes_read;
    if(bytes_read < free_size)
    {
        audio_end_of_file = 1U;
    }
    return PLATFORM_ERR_OK;
}

static platform_err_t audio_decode_frame(uint16_t *p_output,
                                         uint16_t  output_frame_capacity,
                                         uint16_t *p_output_frames)
{
    mp3dec_frame_info_t info;
    platform_err_t ret;
    uint16_t frame;
    int decoded_frames;

    if((NULL == p_output) || (NULL == p_output_frames) ||
       (0U == output_frame_capacity))
    {
        return PLATFORM_ERR_PARAM;
    }
    *p_output_frames = 0U;
    while((audio_input_size > 0U) || (0U == audio_end_of_file))
    {
        if(audio_input_size < (CONFIG_AUDIO_MP3_INPUT_SIZE / 2U))
        {
            ret = audio_input_refill();
            if(PLATFORM_ERR_OK != ret)
            {
                return ret;
            }
        }
        if(0U == audio_input_size)
        {
            return PLATFORM_ERR_OK;
        }
        (void)memset(&info, 0, sizeof(info));
        decoded_frames = mp3dec_decode_frame(&audio_decoder,
                                             &audio_mp3_input[audio_input_offset],
                                             (int)audio_input_size,
                                             audio_decoded_pcm,
                                             &info);
        if((info.frame_bytes < 0) || ((uint32_t)info.frame_bytes > audio_input_size))
        {
            return PLATFORM_ERR_HW;
        }
        if(info.frame_bytes > 0)
        {
            audio_input_offset += (uint32_t)info.frame_bytes;
            audio_input_size -= (uint32_t)info.frame_bytes;
        }
        else if(0U != audio_end_of_file)
        {
            audio_input_size = 0U;
            return PLATFORM_ERR_OK;
        }
        else
        {
            if((audio_input_offset + audio_input_size) >=
               CONFIG_AUDIO_MP3_INPUT_SIZE)
            {
                return PLATFORM_ERR_HW;
            }
            ret = audio_input_refill();
            if(PLATFORM_ERR_OK != ret)
            {
                return ret;
            }
            continue;
        }
        if(decoded_frames <= 0)
        {
            continue;
        }
        if((1 != info.channels) && (2 != info.channels))
        {
            return PLATFORM_ERR_HW;
        }
        if(0U == audio_sample_rate)
        {
            audio_sample_rate = (uint32_t)info.hz;
        }
        else if(audio_sample_rate != (uint32_t)info.hz)
        {
            return PLATFORM_ERR_HW;
        }
        if((uint32_t)decoded_frames > output_frame_capacity)
        {
            return PLATFORM_ERR_HW;
        }
        for(frame = 0U; frame < (uint16_t)decoded_frames; frame++)
        {
            if(1 == info.channels)
            {
                p_output[frame * AUDIO_CHANNEL_COUNT] =
                    (uint16_t)audio_decoded_pcm[frame];
                p_output[(frame * AUDIO_CHANNEL_COUNT) + 1U] =
                    (uint16_t)audio_decoded_pcm[frame];
            }
            else
            {
                p_output[frame * AUDIO_CHANNEL_COUNT] =
                    (uint16_t)audio_decoded_pcm[frame * AUDIO_CHANNEL_COUNT];
                p_output[(frame * AUDIO_CHANNEL_COUNT) + 1U] =
                    (uint16_t)audio_decoded_pcm[(frame * AUDIO_CHANNEL_COUNT) + 1U];
            }
        }
        *p_output_frames = (uint16_t)decoded_frames;
        return PLATFORM_ERR_OK;
    }
    return PLATFORM_ERR_OK;
}

static platform_err_t audio_fill_half(uint16_t *p_output)
{
    platform_err_t ret;
    uint16_t output_frames = 0U;
    uint16_t decoded_frames;

    if(NULL == p_output)
    {
        return PLATFORM_ERR_PARAM;
    }
    while(output_frames < AUDIO_HALF_FRAME_COUNT)
    {
        decoded_frames = 0U;
        ret = audio_decode_frame(&p_output[output_frames * AUDIO_CHANNEL_COUNT],
                                 (uint16_t)(AUDIO_HALF_FRAME_COUNT - output_frames),
                                 &decoded_frames);
        if(PLATFORM_ERR_OK != ret)
        {
            return ret;
        }
        if(0U == decoded_frames)
        {
            break;
        }
        output_frames += decoded_frames;
    }
    if(output_frames < AUDIO_HALF_FRAME_COUNT)
    {
        (void)memset(&p_output[output_frames * AUDIO_CHANNEL_COUNT],
                     0,
                     (AUDIO_HALF_FRAME_COUNT - output_frames) *
                     AUDIO_CHANNEL_COUNT * sizeof(uint16_t));
    }
    return PLATFORM_ERR_OK;
}

/* Exported functions -------------------------------------------------------*/
platform_err_t audio_player_service_set_callback(audio_player_cb_t callback)
{
    audio_player_callback = callback;
    return bsp_cs4344_set_callback(audio_player_cs4344_callback);
}

platform_err_t audio_player_service_start(const char *p_path)
{
    FRESULT result;
    platform_err_t ret;

    if(NULL == p_path)
    {
        return PLATFORM_ERR_PARAM;
    }
    if(0U != audio_is_started)
    {
        return PLATFORM_ERR_BUSY;
    }
    ret = sd_file_service_init();
    if(PLATFORM_ERR_OK != ret)
    {
        return ret;
    }
    result = f_open(&audio_file, p_path, FA_READ);
    if(FR_OK != result)
    {
        return PLATFORM_ERR_HW;
    }
    audio_file_open = 1U;
    audio_end_of_file = 0U;
    audio_input_offset = 0U;
    audio_input_size = 0U;
    audio_sample_rate = 0U;
    mp3dec_init(&audio_decoder);
    ret = audio_fill_half(audio_dma_buffer);
    if(PLATFORM_ERR_OK == ret)
    {
        ret = audio_fill_half(&audio_dma_buffer[AUDIO_HALF_SAMPLE_COUNT]);
    }
    if((PLATFORM_ERR_OK == ret) && (0U == audio_sample_rate))
    {
        ret = PLATFORM_ERR_HW;
    }
    if(PLATFORM_ERR_OK == ret)
    {
        ret = bsp_cs4344_stream_start(audio_sample_rate,
                                      audio_dma_buffer,
                                      AUDIO_DMA_SAMPLE_COUNT);
    }
    if(PLATFORM_ERR_OK != ret)
    {
        (void)f_close(&audio_file);
        audio_file_open = 0U;
        return ret;
    }
    audio_is_started = 1U;
    return PLATFORM_ERR_OK;
}

platform_err_t audio_player_service_process(uint32_t event_flags)
{
    platform_err_t ret = PLATFORM_ERR_OK;

    if(0U == audio_is_started)
    {
        return PLATFORM_ERR_PARAM;
    }
    if(0U != (event_flags & (uint32_t)AUDIO_PLAYER_EVENT_ERROR))
    {
        return PLATFORM_ERR_HW;
    }
    if(0U != (event_flags & (uint32_t)AUDIO_PLAYER_EVENT_BUFFER_HALF))
    {
        ret = audio_fill_half(audio_dma_buffer);
    }
    if((PLATFORM_ERR_OK == ret) &&
       (0U != (event_flags & (uint32_t)AUDIO_PLAYER_EVENT_BUFFER_FULL)))
    {
        ret = audio_fill_half(&audio_dma_buffer[AUDIO_HALF_SAMPLE_COUNT]);
    }
    return ret;
}

platform_err_t audio_player_service_stop(void)
{
    FRESULT result = FR_OK;

    (void)bsp_cs4344_stream_stop();
    if(0U != audio_file_open)
    {
        result = f_close(&audio_file);
    }
    audio_file_open = 0U;
    audio_is_started = 0U;
    return (FR_OK == result) ? PLATFORM_ERR_OK : PLATFORM_ERR_HW;
}

uint32_t audio_player_service_sample_rate_get(void)
{
    return audio_sample_rate;
}

/* end of file --------------------------------------------------------------*/
