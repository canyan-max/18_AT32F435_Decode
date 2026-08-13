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
#include  "project_config.h"
#ifdef USE_DEBUG_LOG
#include  "plat_log.h"
#include  "sd_file_service.h"
#endif // end of 
#include  "plat_gpio.h"
#include  "plat_uart.h"
#include  "proto_files.h"
#include  "wk_gpio.h"
/* add user code end private includes */

/* private typedef -----------------------------------------------------------*/
/* add user code begin private typedef */

/* add user code end private typedef */

/* private define ------------------------------------------------------------*/
/* add user code begin private define */
/* add user code end private define */

/* private macro -------------------------------------------------------------*/
/* add user code begin private macro */

/* add user code end private macro */

/* private variables ---------------------------------------------------------*/
/* add user code begin private variables */
static uint8_t uart2_fifo_buffer[CONFIG_PROTO_UART_RX_FIFO_SIZE];
static uint8_t uart2_read_buffer[CONFIG_PROTO_UART_READ_SIZE];
static proto_files_parser_t proto_files_parser;
static volatile uint32_t uart2_rx_events;

/* add user code end private variables */

/* private function prototypes --------------------------------------------*/
/* add user code begin function prototypes */
static void uart2_rx_callback(plat_uart_id_t       id,
                              plat_uart_rx_event_t event,
                              uint16_t             size);
static void uart2_proto_feed(const uint8_t *p_data, uint16_t size);

/* add user code end function prototypes */

/* private user code ---------------------------------------------------------*/
/* add user code begin 0 */
static void uart2_test_send(const uint8_t *p_data, uint16_t size)
{
    (void)plat_uart_send(PLAT_UART_PROTO_1, p_data, size, 100U);
}

static void uart2_proto_error_send(proto_files_ret_t error)
{
    static const uint8_t general_error[] = "PROTO:ERR\r\n";
    static const uint8_t packnum_error[] = "PROTO:PACKNUM_ERR\r\n";
    static const uint8_t crc_error[] = "PROTO:CRC_ERR\r\n";
    static const uint8_t head_error[] = "PROTO:HEAD_ERR\r\n";

    switch(error)
    {
        case PROTO_FILE_RET_ERR:
        {
            uart2_test_send(general_error,
                            (uint16_t)(sizeof(general_error) - 1U));
            break;
        }
        case PROTO_FILE_RET_PACKNUM_ERR:
        {
            uart2_test_send(packnum_error,
                            (uint16_t)(sizeof(packnum_error) - 1U));
            break;
        }
        case PROTO_FILE_RET_CRC_ERR:
        {
            uart2_test_send(crc_error,
                            (uint16_t)(sizeof(crc_error) - 1U));
            break;
        }
        case PROTO_FILE_RET_HEAD_ERR:
        {
            uart2_test_send(head_error,
                            (uint16_t)(sizeof(head_error) - 1U));
            break;
        }
        case PROTO_FILE_RET_OK:
        default:
        {
            break;
        }
    }
}

static void uart2_proto_feed(const uint8_t *p_data, uint16_t size)
{
    static const uint8_t handshake_ok[] = "PROTO:READY\r\n";
    static const uint8_t info_ok[] = "PROTO:INFO_OK\r\n";
    static const uint8_t data_ok[] = "PROTO:DATA_OK\r\n";
    static const uint8_t end_ok[] = "PROTO:END_OK\r\n";
    proto_files_state_t previous_state;
    proto_files_ret_t ret;
    uint16_t previous_idx;
    uint16_t index;

    for(index = 0U; index < size; index++)
    {
        previous_state = proto_files_parser.state;
        previous_idx = proto_files_parser.idx;
        ret = proto_files_feed(&proto_files_parser, p_data[index]);
        if(PROTO_FILE_RET_OK != ret)
        {
            uart2_proto_error_send(ret);
            continue;
        }

        if((PROTO_FILE_IDLE == previous_state) &&
           (PROTO_FILE_RECEIVE_FILE_INFO == proto_files_parser.state))
        {
            uart2_test_send(handshake_ok,
                            (uint16_t)(sizeof(handshake_ok) - 1U));
        }
        else if((PROTO_FILE_RECEIVE_FILE_INFO == previous_state) &&
                (PROTO_FILE_RECEIVE_DATA_INFO == proto_files_parser.state))
        {
            uart2_test_send(info_ok, (uint16_t)(sizeof(info_ok) - 1U));
        }
        else if((PROTO_FILE_RECEIVE_DATA_INFO == previous_state) &&
                (PROTO_FILE_RECEIVE_DATA_INFO == proto_files_parser.state) &&
                (previous_idx > 0U) &&
                (0U == proto_files_parser.idx))
        {
            uart2_test_send(data_ok, (uint16_t)(sizeof(data_ok) - 1U));
        }
        else if((PROTO_FILE_RECEIVE_END_SESSION == previous_state) &&
                (PROTO_FILE_IDLE == proto_files_parser.state))
        {
            uart2_test_send(end_ok, (uint16_t)(sizeof(end_ok) - 1U));
        }
        else
        {
            /* The current protocol frame is still accumulating. */
        }
    }
}

static void uart2_rx_callback(plat_uart_id_t       id,
                              plat_uart_rx_event_t event,
                              uint16_t             size)
{
    BaseType_t higher_priority_task_woken = pdFALSE;

    (void)id;
    (void)size;
    uart2_rx_events |= (uint32_t)event;
    vTaskNotifyGiveFromISR(my_task01_handle, &higher_priority_task_woken);
    portYIELD_FROM_ISR(higher_priority_task_woken);
}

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
              128,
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
    static const uint8_t rx_ready[] = "UART2:RX_READY\r\n";
    static const uint8_t rx_init_error[] = "UART2:RX_INIT_ERR\r\n";
    static const uint8_t rx_overflow[] = "UART2:RX_OVERFLOW\r\n";
    static const uint8_t rx_error[] = "UART2:RX_ERROR\r\n";
    platform_err_t uart_ret;
    ((void)pvParameters);
#ifdef USE_DEBUG_LOG    
    platform_err_t ret = plat_log_init();
    if(PLATFORM_ERR_OK != ret) 
    {
        plat_log_e("logger sevice is err");
    }
    else
    {
        ret = sd_file_service_init();
        if(PLATFORM_ERR_OK != ret)
        {
            plat_log_e("SD file service init failed");
        }
        else
        {
            ret = sd_file_service_dump(CONFIG_SD_TEST_FILE_PATH,
                                       CONFIG_SD_TEST_DUMP_SIZE);
            if(PLATFORM_ERR_OK != ret)
            {
                plat_log_e("SD file dump failed");
            }
        }
    }
#endif     
    (void)proto_files_init(&proto_files_parser);
    (void)plat_uart_set_rx_callback(PLAT_UART_PROTO_1, uart2_rx_callback);
    uart_ret = plat_uart_receive_start(PLAT_UART_PROTO_1,
                                       uart2_fifo_buffer,
                                       CONFIG_PROTO_UART_RX_FIFO_SIZE);
    if(PLATFORM_ERR_OK != uart_ret)
    {
        uart2_test_send(rx_init_error,
                        (uint16_t)(sizeof(rx_init_error) - 1U));
    }
    else
    {
        uart2_test_send(rx_ready, (uint16_t)(sizeof(rx_ready) - 1U));
    }
  /* add user code end my_task01_func 0 */

  /* add user code begin my_task01_func 2 */

  /* add user code end my_task01_func 2 */

  /* Infinite loop */
  while(1)
  {
  /* add user code begin my_task01_func 1 */
    uint32_t event_flags;
    uint16_t read_size;

    (void)ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    taskENTER_CRITICAL();
    event_flags = uart2_rx_events;
    uart2_rx_events = 0U;
    taskEXIT_CRITICAL();

    if(0U != (event_flags & (uint32_t)PLAT_UART_RX_EVENT_OVERFLOW))
    {
        (void)proto_files_init(&proto_files_parser);
        uart2_test_send(rx_overflow,
                        (uint16_t)(sizeof(rx_overflow) - 1U));
    }
    if(0U != (event_flags & (uint32_t)PLAT_UART_RX_EVENT_ERROR))
    {
        (void)proto_files_init(&proto_files_parser);
        uart2_test_send(rx_error, (uint16_t)(sizeof(rx_error) - 1U));
    }

    do
    {
        read_size = 0U;
        uart_ret = plat_uart_read(PLAT_UART_PROTO_1,
                                  uart2_read_buffer,
                                  CONFIG_PROTO_UART_READ_SIZE,
                                  &read_size);
        if((PLATFORM_ERR_OK == uart_ret) && (read_size > 0U))
        {
            uart2_proto_feed(uart2_read_buffer, read_size);
        }
    } while((PLATFORM_ERR_OK == uart_ret) && (read_size > 0U));
  /* add user code end my_task01_func 1 */
  }
}


/* add user code begin 2 */

/* add user code end 2 */

