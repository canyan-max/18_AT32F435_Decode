/**
 ******************************************************************************
 *@file               :   plat_gpio.h
 *@brief              :   MCU GPIO abstraction — write, read, toggle.
 *                        Only for board-level GPIO (LED, Key).
 *                        Complex peripherals (SPI/I2C) keep their own ops.
 *@version            :   V1.0
 *@note               :   1 tab == 4 spaces!  2026
 ******************************************************************************
 */
#ifndef PLAT_GPIO_H
#define PLAT_GPIO_H

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdint.h>
#include "plat_error.h" /* platform error code header file. */
typedef enum
{
    PLAT_GPIO_PORT_A = 0,
    PLAT_GPIO_PORT_B,
    PLAT_GPIO_PORT_C,
    PLAT_GPIO_PORT_D,
    PLAT_GPIO_PORT_E,
    PLAT_GPIO_PORT_F,
    PLAT_GPIO_PORT_G,
    PLAT_GPIO_PORT_H,
    PLAT_GPIO_PORT_I,
    PLAT_GPIO_PORT_RESERVED = 0x7FFFFFFF
} plat_gpio_port_t;

typedef enum
{
    PLAT_GPIO_RESET = 0,
    PLAT_GPIO_SET,
    PLAT_GPIO_RESERVED = 0x7FFFFFFF
} plat_gpio_state_t;

platform_err_t
plat_gpio_write(plat_gpio_port_t port, uint8_t pin, plat_gpio_state_t state);
platform_err_t
plat_gpio_read(plat_gpio_port_t port, uint8_t pin, plat_gpio_state_t *p_state);
platform_err_t plat_gpio_toggle(plat_gpio_port_t port, uint8_t pin);
#ifdef __cplusplus
}
#endif

#endif /* PLAT_GPIO_H */
