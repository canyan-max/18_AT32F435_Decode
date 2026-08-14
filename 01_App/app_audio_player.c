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
#include "plat_log.h"
#include "project_config.h"

static TaskHandle_t audio_task_handle;
static audio_data_source_t audio_source;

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

static void app_audio_task(void *p_argument)
{
    platform_err_t ret;
    uint32_t work_flags;

    (void)p_argument;
    vTaskDelay(pdMS_TO_TICKS(500U));
    ret = audio_player_service_set_notify_from_isr(
        app_audio_notify_from_isr,
        (void *)audio_task_handle);
    if(PLATFORM_ERR_OK == ret)
    {
        ret = audio_sd_file_source_open(CONFIG_AUDIO_FILE_PATH, &audio_source);
    }
    if(PLATFORM_ERR_OK == ret)
    {
        ret = audio_player_service_start(&audio_source);
    }
    if(PLATFORM_ERR_OK != ret)
    {
        (void)audio_sd_file_source_close();
        (void)audio_player_service_set_notify_from_isr(NULL, NULL);
        plat_log_e("Audio start failed, error=%u", (unsigned int)ret);
        vTaskDelete(NULL);
    }
    plat_log_i("Audio playing %s at %lu Hz",
               CONFIG_AUDIO_FILE_PATH,
               (unsigned long)audio_player_service_sample_rate_get());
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
        ret = audio_player_service_process((audio_player_work_t)work_flags);
        if(PLATFORM_ERR_OK != ret)
        {
            plat_log_e("Audio stream failed, error=%u", (unsigned int)ret);
            (void)audio_player_service_stop();
            (void)audio_player_service_set_notify_from_isr(NULL, NULL);
            (void)audio_sd_file_source_close();
            vTaskDelete(NULL);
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
