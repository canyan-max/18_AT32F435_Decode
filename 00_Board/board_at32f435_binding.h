/**
 ******************************************************************************
 *@file               :   board_at32f435_binding.h
 *@brief              :   Bind board GPIO resources to the AT32F435 target.
 *@version            :   V1.0
 *@note               :   1 tab == 4 spaces!  2026
 ******************************************************************************
 */

/* Define to prevent recursive inclusion ------------------------------------*/
#ifndef BOARD_AT32F435_BINDING_H
#define BOARD_AT32F435_BINDING_H

#ifdef __cplusplus
extern "C"
{
#endif

/* Includes -----------------------------------------------------------------*/
#include "at32f435_437_wk_config.h"

/* define -------------------------------------------------------------------*/
#define BOARD_GPIO_SW3_PORT          PA3_SW3_GPIO_PORT
#define BOARD_GPIO_SW3_PIN           PA3_SW3_PIN
#define BOARD_GPIO_SW4_PORT          PE2_SW4_GPIO_PORT
#define BOARD_GPIO_SW4_PIN           PE2_SW4_PIN
#define BOARD_GPIO_LED3_PORT         PD10_LED3_GPIO_PORT
#define BOARD_GPIO_LED3_PIN          PD10_LED3_PIN
#define BOARD_GPIO_LED4_PORT         PE15_LED4_GPIO_PORT
#define BOARD_GPIO_LED4_PIN          PE15_LED4_PIN
#define BOARD_GPIO_SD_CARD_DET_PORT  PE14_SD_CAR_DEN_GPIO_PORT
#define BOARD_GPIO_SD_CARD_DET_PIN   PE14_SD_CAR_DEN_PIN

#define BOARD_UART_PROTOCOL_INSTANCE          USART2
#define BOARD_UART_PROTOCOL_RX_DMA            DMA1_CHANNEL3
#define BOARD_UART_PROTOCOL_RX_DMA_GLOBAL     DMA1_GL3_FLAG
#define BOARD_UART_PROTOCOL_RX_DMA_HALF       DMA1_HDT3_FLAG
#define BOARD_UART_PROTOCOL_RX_DMA_FULL       DMA1_FDT3_FLAG
#define BOARD_UART_PROTOCOL_RX_DMA_ERROR      DMA1_DTERR3_FLAG

#define BOARD_I2S_AUDIO_OUTPUT_INSTANCE       SPI1
#define BOARD_I2S_AUDIO_OUTPUT_TX_DMA         DMA1_CHANNEL1
#define BOARD_I2S_AUDIO_OUTPUT_TX_DMA_HALF    DMA1_HDT1_FLAG
#define BOARD_I2S_AUDIO_OUTPUT_TX_DMA_FULL    DMA1_FDT1_FLAG
#define BOARD_I2S_AUDIO_OUTPUT_TX_DMA_ERROR   DMA1_DTERR1_FLAG

/* typedef ------------------------------------------------------------------*/

/* variables ----------------------------------------------------------------*/

/* function  ----------------------------------------------------------------*/

#ifdef __cplusplus
}
#endif

/* end of file --------------------------------------------------------------*/
#endif /* BOARD_AT32F435_BINDING_H */
