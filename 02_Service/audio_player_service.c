/**
 ******************************************************************************
 *@file               :   audio_player_service.c
 *@brief              :   Decode an MP3 byte source through the audio output.
 *@version            :   V1.0
 *@note               :   1 tab == 4 spaces!  2026
 ******************************************************************************
 */

/* Includes -----------------------------------------------------------------*/
#include <stddef.h>
#include <string.h>
#include "audio_player_service.h"
#include "bsp_audio_output.h"
#include "minimp3.h"
#include "project_config.h"

/* define   -----------------------------------------------------------------*/
#define AUDIO_CHANNEL_COUNT             2U
#define AUDIO_HALF_FRAME_COUNT          (CONFIG_AUDIO_DMA_FRAME_COUNT / 2U)
#define AUDIO_HALF_SAMPLE_COUNT         (AUDIO_HALF_FRAME_COUNT * AUDIO_CHANNEL_COUNT)
#define AUDIO_DMA_SAMPLE_COUNT          (CONFIG_AUDIO_DMA_FRAME_COUNT * AUDIO_CHANNEL_COUNT)

/* variables ----------------------------------------------------------------*/
static mp3dec_t audio_decoder;
static mp3d_sample_t audio_decoded_pcm[MINIMP3_MAX_SAMPLES_PER_FRAME];
static uint8_t audio_mp3_input[CONFIG_AUDIO_MP3_INPUT_SIZE];
static uint16_t audio_dma_buffer[AUDIO_DMA_SAMPLE_COUNT];
static uint32_t audio_input_offset;
static uint32_t audio_input_size;
static uint32_t audio_sample_rate;
static uint8_t audio_end_of_file;
static uint8_t audio_is_started;
static uint8_t audio_half_has_audio[2];
static audio_player_notify_from_isr_fn_t audio_notify_from_isr;
static void *audio_notify_context;
static audio_data_source_t audio_data_source;

/* Private  functions  ------------------------------------------------------*/
static void audio_player_output_callback(bsp_audio_output_event_t event)
{
    audio_player_work_t work = AUDIO_PLAYER_WORK_NONE;

    if(0U != ((uint32_t)event &
             (uint32_t)BSP_AUDIO_OUTPUT_EVENT_FIRST_HALF_WRITABLE))
    {
        work = (audio_player_work_t)(work |
                                     AUDIO_PLAYER_WORK_REFILL_FIRST_HALF);
    }
    if(0U != ((uint32_t)event &
             (uint32_t)BSP_AUDIO_OUTPUT_EVENT_SECOND_HALF_WRITABLE))
    {
        work = (audio_player_work_t)(work |
                                     AUDIO_PLAYER_WORK_REFILL_SECOND_HALF);
    }
    if(0U != ((uint32_t)event & (uint32_t)BSP_AUDIO_OUTPUT_EVENT_ERROR))
    {
        work = (audio_player_work_t)(work | AUDIO_PLAYER_WORK_OUTPUT_ERROR);
    }
    if((AUDIO_PLAYER_WORK_NONE != work) && (NULL != audio_notify_from_isr))
    {
        audio_notify_from_isr(audio_notify_context, work);
    }
}

static platform_err_t audio_input_refill(void)
{
    audio_data_source_read_ret_t source_ret;
    uint32_t bytes_read = 0U;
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
    source_ret = audio_data_source.read(
        audio_data_source.p_context,
        &audio_mp3_input[tail_offset],
        free_size,
        &bytes_read);
    if(((AUDIO_DATA_SOURCE_READ_OK != source_ret) &&
        (AUDIO_DATA_SOURCE_READ_EOF != source_ret)) ||
       (bytes_read > free_size) ||
       ((AUDIO_DATA_SOURCE_READ_OK == source_ret) && (0U == bytes_read)))
    {
        return PLATFORM_ERR_HW;
    }
    audio_input_size += bytes_read;
    if(AUDIO_DATA_SOURCE_READ_EOF == source_ret)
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

static platform_err_t audio_fill_half(uint16_t *p_output,
                                      uint8_t  *p_has_audio)
{
    platform_err_t ret;
    uint16_t output_frames = 0U;
    uint16_t decoded_frames;

    if((NULL == p_output) || (NULL == p_has_audio))
    {
        return PLATFORM_ERR_PARAM;
    }
    *p_has_audio = 0U;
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
    if(output_frames > 0U)
    {
        *p_has_audio = 1U;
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
platform_err_t audio_player_service_set_notify_from_isr(
    audio_player_notify_from_isr_fn_t notify,
    void                            *p_context)
{
    platform_err_t ret;

    if(0U != audio_is_started)
    {
        return PLATFORM_ERR_BUSY;
    }
    ret = bsp_audio_output_set_callback((NULL != notify)
                                            ? audio_player_output_callback
                                            : NULL);
    if(PLATFORM_ERR_OK == ret)
    {
        audio_notify_from_isr = notify;
        audio_notify_context = p_context;
    }
    return ret;
}

platform_err_t audio_player_service_start(
    const audio_data_source_t *p_source)
{
    platform_err_t ret;

    if((NULL == p_source) || (NULL == p_source->read) ||
       (NULL == audio_notify_from_isr))
    {
        return PLATFORM_ERR_PARAM;
    }
    if(0U != audio_is_started)
    {
        return PLATFORM_ERR_BUSY;
    }
    audio_data_source = *p_source;
    audio_end_of_file = 0U;
    audio_input_offset = 0U;
    audio_input_size = 0U;
    audio_sample_rate = 0U;
    audio_half_has_audio[0] = 0U;
    audio_half_has_audio[1] = 0U;
    mp3dec_init(&audio_decoder);
    ret = audio_fill_half(audio_dma_buffer, &audio_half_has_audio[0]);
    if(PLATFORM_ERR_OK == ret)
    {
        ret = audio_fill_half(&audio_dma_buffer[AUDIO_HALF_SAMPLE_COUNT],
                              &audio_half_has_audio[1]);
    }
    if((PLATFORM_ERR_OK == ret) && (0U == audio_sample_rate))
    {
        ret = PLATFORM_ERR_HW;
    }
    if(PLATFORM_ERR_OK == ret)
    {
        ret = bsp_audio_output_stream_start(audio_sample_rate,
                                            audio_dma_buffer,
                                            AUDIO_DMA_SAMPLE_COUNT);
    }
    if(PLATFORM_ERR_OK != ret)
    {
        return ret;
    }
    audio_is_started = 1U;
    return PLATFORM_ERR_OK;
}

platform_err_t audio_player_service_process(
    audio_player_work_t            work,
    audio_player_process_result_t *p_result)
{
    platform_err_t ret = PLATFORM_ERR_OK;
    const uint32_t valid_work =
        (uint32_t)AUDIO_PLAYER_WORK_REFILL_FIRST_HALF |
        (uint32_t)AUDIO_PLAYER_WORK_REFILL_SECOND_HALF |
        (uint32_t)AUDIO_PLAYER_WORK_OUTPUT_ERROR;

    if((NULL == p_result) || (0U == audio_is_started) ||
       (AUDIO_PLAYER_WORK_NONE == work) ||
       (0U != ((uint32_t)work & ~valid_work)))
    {
        return PLATFORM_ERR_PARAM;
    }
    *p_result = AUDIO_PLAYER_PROCESS_CONTINUE;
    if(0U != ((uint32_t)work & (uint32_t)AUDIO_PLAYER_WORK_OUTPUT_ERROR))
    {
        return PLATFORM_ERR_HW;
    }
    if(0U != ((uint32_t)work &
             (uint32_t)AUDIO_PLAYER_WORK_REFILL_FIRST_HALF))
    {
        audio_half_has_audio[0] = 0U;
        ret = audio_fill_half(audio_dma_buffer, &audio_half_has_audio[0]);
    }
    if((PLATFORM_ERR_OK == ret) &&
       (0U != ((uint32_t)work &
               (uint32_t)AUDIO_PLAYER_WORK_REFILL_SECOND_HALF)))
    {
        audio_half_has_audio[1] = 0U;
        ret = audio_fill_half(&audio_dma_buffer[AUDIO_HALF_SAMPLE_COUNT],
                              &audio_half_has_audio[1]);
    }
    if((PLATFORM_ERR_OK == ret) && (0U != audio_end_of_file) &&
       (0U == audio_input_size) && (0U == audio_half_has_audio[0]) &&
       (0U == audio_half_has_audio[1]))
    {
        *p_result = AUDIO_PLAYER_PROCESS_FINISHED;
    }
    return ret;
}

platform_err_t audio_player_service_stop(void)
{
    platform_err_t ret = bsp_audio_output_stream_stop();
    audio_is_started = 0U;
    audio_data_source.p_context = NULL;
    audio_data_source.read = NULL;
    audio_half_has_audio[0] = 0U;
    audio_half_has_audio[1] = 0U;
    return ret;
}

uint32_t audio_player_service_sample_rate_get(void)
{
    return audio_sample_rate;
}

/* end of file --------------------------------------------------------------*/
