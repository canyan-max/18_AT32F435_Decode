/**
 ******************************************************************************
 *@file               :   app_audio_player.c
 *@brief              :   Run MP3 decoding when I2S DMA requests more PCM.
 *@version            :   V1.0
 *@note               :   1 tab == 4 spaces!  2026
 ******************************************************************************
 */

#include "FreeRTOS.h"
#include "task.h"
#include "app_audio_player.h"
#include "audio_player_service.h"
#include "audio_sd_file_source.h"
#include "audio_sd_playlist.h"
#include "plat_log.h"
#include "project_config.h"

static TaskHandle_t audio_task_handle;
static audio_data_source_t audio_source;
static char audio_file_path[AUDIO_SD_PLAYLIST_PATH_SIZE];

static void app_audio_notify_from_isr(void                *p_context,
                                      audio_player_work_t  work)
{
    TaskHandle_t task_handle = (TaskHandle_t)p_context;
    BaseType_t higher_priority_task_woken = pdFALSE;

    if(NULL == task_handle)
    {
        return;
    }
    (void)xTaskNotifyFromISR(task_handle,
                            (uint32_t)work,
                            eSetBits,
                            &higher_priority_task_woken);
    portYIELD_FROM_ISR(higher_priority_task_woken);
}

static platform_err_t app_audio_start_next(uint8_t *p_has_file)
{
    platform_err_t ret;

    if(NULL == p_has_file)
    {
        return PLATFORM_ERR_PARAM;
    }

    for(;;)
    {
        ret = audio_sd_playlist_next(audio_file_path,
                                     (uint16_t)sizeof(audio_file_path),
                                     p_has_file);
        if(PLATFORM_ERR_OK != ret)
        {
            plat_log_e("Audio directory read failed, error=%u",
                       (unsigned int)ret);
            return ret;
        }
        if(0U == *p_has_file)
        {
            return PLATFORM_ERR_OK;
        }

        ret = audio_sd_file_source_open(audio_file_path, &audio_source);
        if(PLATFORM_ERR_OK != ret)
        {
            plat_log_e("Audio skip open failure %s, error=%u",
                       audio_file_path,
                       (unsigned int)ret);
            continue;
        }

        ret = audio_player_service_start(&audio_source);
        if(PLATFORM_ERR_OK != ret)
        {
            (void)audio_sd_file_source_close();
            plat_log_e("Audio skip decode/start failure %s, error=%u",
                       audio_file_path,
                       (unsigned int)ret);
            continue;
        }

        plat_log_i("Audio playing %s at %lu Hz",
                   audio_file_path,
                   (unsigned long)audio_player_service_sample_rate_get());
        return PLATFORM_ERR_OK;
    }
}

static void app_audio_release_playlist(void)
{
    (void)audio_sd_file_source_close();
    (void)audio_sd_playlist_close();
    (void)audio_player_service_set_notify_from_isr(NULL, NULL);
}

static void app_audio_task(void *p_argument)
{
    platform_err_t ret;
    audio_player_process_result_t process_result;
    uint32_t work_flags;
    uint8_t has_file;

    (void)p_argument;
    vTaskDelay(pdMS_TO_TICKS(500U));
    ret = audio_player_service_set_notify_from_isr(
        app_audio_notify_from_isr,
        (void *)audio_task_handle);
    if(PLATFORM_ERR_OK == ret)
    {
        ret = audio_sd_playlist_open(CONFIG_AUDIO_DIRECTORY_PATH);
    }
    if(PLATFORM_ERR_OK == ret)
    {
        ret = app_audio_start_next(&has_file);
    }
    if(PLATFORM_ERR_OK != ret)
    {
        app_audio_release_playlist();
        plat_log_e("Audio start failed, error=%u", (unsigned int)ret);
        vTaskDelete(NULL);
        return;
    }
    if(0U == has_file)
    {
        plat_log_i("No MP3 files found in %s", CONFIG_AUDIO_DIRECTORY_PATH);
        app_audio_release_playlist();
        vTaskDelete(NULL);
        return;
    }
    plat_log_i("Audio task stack high-water=%lu bytes",
               (unsigned long)(uxTaskGetStackHighWaterMark(NULL) *
                               sizeof(StackType_t)));

    for(;;)
    {
        if(pdPASS != xTaskNotifyWait(0U,
                                     UINT32_MAX,
                                     &work_flags,
                                     portMAX_DELAY))
        {
            continue;
        }
        ret = audio_player_service_process((audio_player_work_t)work_flags,
                                           &process_result);
        if(PLATFORM_ERR_OK != ret)
        {
            plat_log_e("Audio stream failed, error=%u", (unsigned int)ret);
            (void)audio_player_service_stop();
            app_audio_release_playlist();
            vTaskDelete(NULL);
            return;
        }
        if(AUDIO_PLAYER_PROCESS_FINISHED == process_result)
        {
            plat_log_i("Audio finished %s", audio_file_path);
            ret = audio_player_service_stop();
            (void)audio_sd_file_source_close();
            if(PLATFORM_ERR_OK == ret)
            {
                ret = app_audio_start_next(&has_file);
            }
            if(PLATFORM_ERR_OK != ret)
            {
                plat_log_e("Audio next failed, error=%u", (unsigned int)ret);
                app_audio_release_playlist();
                vTaskDelete(NULL);
                return;
            }
            if(0U == has_file)
            {
                plat_log_i("Audio playlist completed");
                app_audio_release_playlist();
                vTaskDelete(NULL);
                return;
            }
        }
    }
}

platform_err_t app_audio_player_task_create(void)
{
    BaseType_t result;

    result = xTaskCreate(app_audio_task,
                         "audio_player",
                         CONFIG_AUDIO_TASK_STACK_SIZE,
                         NULL,
                         CONFIG_AUDIO_TASK_PRIORITY,
                         &audio_task_handle);
    return (pdPASS == result) ? PLATFORM_ERR_OK : PLATFORM_ERR_HW;
}
