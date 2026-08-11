/* add user code begin Header */
/**
  ******************************************************************************
  * File Name          : freertos_app.c
  * Description        : Code for freertos applications
  */
/* add user code end Header */

/* Includes ------------------------------------------------------------------*/
#include "freertos_app.h"

/* private includes ----------------------------------------------------------*/
/* add user code begin private includes */
#include "stdio.h"
#ifdef USE_DEBUG_LOG
#include  "plat_log.h"
#include  "ff.h"
#endif // end of 
#include  "plat_gpio.h"
#include  "wk_gpio.h"
/* add user code end private includes */

/* private typedef -----------------------------------------------------------*/
/* add user code begin private typedef */

/* add user code end private typedef */

/* private define ------------------------------------------------------------*/
/* add user code begin private define */
#define SD_LOG_FILE_PATH       "0:/mp3log.txt"
#define SD_READ_BUFFER_SIZE    128U

/* add user code end private define */

/* private macro -------------------------------------------------------------*/
/* add user code begin private macro */

/* add user code end private macro */

/* private variables ---------------------------------------------------------*/
/* add user code begin private variables */
#ifdef USE_DEBUG_LOG
static FATFS sd_file_system;
static char sd_read_buffer[SD_READ_BUFFER_SIZE + 1U];
#endif

/* add user code end private variables */

/* private function prototypes --------------------------------------------*/
/* add user code begin function prototypes */
#ifdef USE_DEBUG_LOG
static void sd_file_log_output(void);
#endif

/* add user code end function prototypes */

/* private user code ---------------------------------------------------------*/
/* add user code begin 0 */
#ifdef USE_DEBUG_LOG
static void sd_file_log_output(void)
{
    FIL file;
    FRESULT result;
    UINT bytes_read;

    result = f_mount(&sd_file_system, "0:", 1U);
    if (result != FR_OK)
    {
        plat_log_e("SD mount failed, FatFs error=%u", (unsigned int)result);
        return;
    }

    result = f_open(&file, SD_LOG_FILE_PATH, FA_READ);
    if (result != FR_OK)
    {
        plat_log_e("SD open %s failed, FatFs error=%u",
                   SD_LOG_FILE_PATH,
                   (unsigned int)result);
        return;
    }

    plat_log_i("SD read %s, size=%lu bytes",
               SD_LOG_FILE_PATH,
               (unsigned long)f_size(&file));

    do
    {
        result = f_read(&file,
                        sd_read_buffer,
                        (UINT)SD_READ_BUFFER_SIZE,
                        &bytes_read);
        if (result != FR_OK)
        {
            plat_log_e("SD read failed, FatFs error=%u", (unsigned int)result);
            break;
        }

        if (bytes_read > 0U)
        {
            sd_read_buffer[bytes_read] = '\0';
            plat_log_i("%s", sd_read_buffer);
        }
    } while (bytes_read == (UINT)SD_READ_BUFFER_SIZE);

    result = f_close(&file);
    if (result != FR_OK)
    {
        plat_log_e("SD close failed, FatFs error=%u", (unsigned int)result);
        return;
    }

    plat_log_i("SD file output complete");
}
#endif

/* add user code end 0 */

/* task handler */
TaskHandle_t my_task01_handle;

/* Idle task control block and stack */
static StackType_t idle_task_stack[configMINIMAL_STACK_SIZE];
static StackType_t timer_task_stack[configTIMER_TASK_STACK_DEPTH];

static StaticTask_t idle_task_tcb;
static StaticTask_t timer_task_tcb;

/* External Idle and Timer task static memory allocation functions */
extern void vApplicationGetIdleTaskMemory( StaticTask_t ** ppxIdleTaskTCBBuffer, StackType_t ** ppxIdleTaskStackBuffer, uint32_t *pulIdleTaskStackSize );
extern void vApplicationGetTimerTaskMemory( StaticTask_t ** ppxTimerTaskTCBBuffer, StackType_t ** ppxTimerTaskStackBuffer, uint32_t * pulTimerTaskStackSize );

/*
  vApplicationGetIdleTaskMemory gets called when configSUPPORT_STATIC_ALLOCATION
  equals to 1 and is required for static memory allocation support.
*/
void vApplicationGetIdleTaskMemory( StaticTask_t ** ppxIdleTaskTCBBuffer, StackType_t ** ppxIdleTaskStackBuffer, uint32_t *pulIdleTaskStackSize )
{
  *ppxIdleTaskTCBBuffer = &idle_task_tcb;
  *ppxIdleTaskStackBuffer = &idle_task_stack[0];
  *pulIdleTaskStackSize = (uint32_t)configMINIMAL_STACK_SIZE;
}
/*
  vApplicationGetTimerTaskMemory gets called when configSUPPORT_STATIC_ALLOCATION
  equals to 1 and is required for static memory allocation support.
*/
void vApplicationGetTimerTaskMemory( StaticTask_t ** ppxTimerTaskTCBBuffer, StackType_t ** ppxTimerTaskStackBuffer, uint32_t * pulTimerTaskStackSize )
{
  *ppxTimerTaskTCBBuffer = &timer_task_tcb;
  *ppxTimerTaskStackBuffer = &timer_task_stack[0];
  *pulTimerTaskStackSize = (uint32_t)configTIMER_TASK_STACK_DEPTH;
}

void vApplicationIdleHook( void )
{
  /* vApplicationIdleHook() will only be called if configUSE_IDLE_HOOK is set
   to 1 in FreeRTOSConfig.h. It will be called on each iteration of the idle
   task. It is essential that code added to this hook function never attempts
   to block in any way (for example, call xQueueReceive() with a block time
   specified, or call vTaskDelay()). If the application makes use of the
   vTaskDelete() API function (as this demo application does) then it is also
   important that vApplicationIdleHook() is permitted to return to its calling
   function, because it is the responsibility of the idle task to clean up
   memory allocated by the kernel to any task that has since been deleted. */
   
/* add user code begin vApplicationIdleHook */

/* add user code end vApplicationIdleHook */
}

void vApplicationTickHook( void )
{
  /* This function will be called by each tick interrupt if
   configUSE_TICK_HOOK is set to 1 in FreeRTOSConfig.h. User code can be
   added here, but the tick hook is called from an interrupt context, so
   code must not attempt to block, and only the interrupt safe FreeRTOS API
   functions can be used (those that end in FromISR()). */

/* add user code begin vApplicationTickHook */

/* add user code end vApplicationTickHook */
}

void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
  /* Run time stack overflow checking is performed if
   configCHECK_FOR_STACK_OVERFLOW is defined to 1 or 2. This hook function is
   called if a stack overflow is detected. */

/* add user code begin vApplicationStackOverflowHook */
((void)xTask);
((void)pcTaskName);
/* add user code end vApplicationStackOverflowHook */
}

/* add user code begin 1 */

/* add user code end 1 */

/**
  * @brief  initializes all task.
  * @param  none
  * @retval none
  */
void freertos_task_create(void)
{
  /* create my_task01 task */
  xTaskCreate(my_task01_func,
              "my_task01",
              256,
              NULL,
              0,
              &my_task01_handle);
}

/**
  * @brief  freertos init and begin run.
  * @param  none
  * @retval none
  */
void wk_freertos_init(void)
{
  /* add user code begin freertos_init 0 */

  /* add user code end freertos_init 0 */

  /* enter critical */
  taskENTER_CRITICAL();

  freertos_task_create();
	
  /* add user code begin freertos_init 1 */

  /* add user code end freertos_init 1 */

  /* exit critical */
  taskEXIT_CRITICAL();

  /* start scheduler */
  vTaskStartScheduler();
}

/**
  * @brief my_task01 function.
  * @param  none
  * @retval none
  */
void my_task01_func(void *pvParameters)
{
  /* add user code begin my_task01_func 0 */
    ((void)pvParameters);
#ifdef USE_DEBUG_LOG    
    platform_err_t ret = plat_log_init();
    if(PLATFORM_ERR_OK != ret) 
    {
        plat_log_e("logger sevice is err");
    }
    else
    {
        sd_file_log_output();
    }
#endif     
  /* add user code end my_task01_func 0 */

  /* add user code begin my_task01_func 2 */

  /* add user code end my_task01_func 2 */

  /* Infinite loop */
  while(1)
  {
  /* add user code begin my_task01_func 1 */
#ifdef USE_DEBUG_LOG    
    plat_log_i("logger task is run");
#endif   

    plat_gpio_toggle(PLAT_GPIO_PORT_D, 10U);
    plat_gpio_toggle(PLAT_GPIO_PORT_E, 15U);
    vTaskDelay(10000);
  /* add user code end my_task01_func 1 */
  }
}


/* add user code begin 2 */

/* add user code end 2 */

