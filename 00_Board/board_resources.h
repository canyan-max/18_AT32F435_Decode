/**
 ******************************************************************************
 *@file               :   board_resources.h
 *@brief              :   Define vendor-independent resources fitted on the board.
 *@version            :   V1.0
 *@note               :   1 tab == 4 spaces!  2026
 ******************************************************************************
 */

/* Define to prevent recursive inclusion ------------------------------------*/
#ifndef BOARD_RESOURCES_H
#define BOARD_RESOURCES_H

#ifdef __cplusplus
extern "C"
{
#endif

/* Includes -----------------------------------------------------------------*/
#include <stdint.h>

/* define -------------------------------------------------------------------*/
#define BOARD_GPIO_SW3          ((board_gpio_resource_id_t)0U)
#define BOARD_GPIO_SW4          ((board_gpio_resource_id_t)1U)
#define BOARD_GPIO_LED3         ((board_gpio_resource_id_t)2U)
#define BOARD_GPIO_LED4         ((board_gpio_resource_id_t)3U)
#define BOARD_GPIO_SD_CARD_DET  ((board_gpio_resource_id_t)4U)
#define BOARD_GPIO_RESOURCE_NUM ((board_gpio_resource_id_t)5U)

#define BOARD_UART_PROTOCOL     ((board_uart_resource_id_t)0U)
#define BOARD_UART_RESOURCE_NUM ((board_uart_resource_id_t)1U)

#define BOARD_I2S_AUDIO_OUTPUT  ((board_i2s_resource_id_t)0U)
#define BOARD_I2S_RESOURCE_NUM  ((board_i2s_resource_id_t)1U)

/* typedef ------------------------------------------------------------------*/
typedef uint8_t board_gpio_resource_id_t;
typedef uint8_t board_uart_resource_id_t;
typedef uint8_t board_i2s_resource_id_t;

/* variables ----------------------------------------------------------------*/

/* function  ----------------------------------------------------------------*/

#ifdef __cplusplus
}
#endif

/* end of file --------------------------------------------------------------*/
#endif /* BOARD_RESOURCES_H */
