/**
 ******************************************************************************
 *@file               :   at32f435_gpio.c
 *@brief              :   Provide the HAL APIs of description.
 *@version            :   V1.0
 *@note               :   1 tab == 4 spaces!  2026
 ******************************************************************************
 */

/* Includes -----------------------------------------------------------------*/
#include "plat_gpio.h"
#include "wk_gpio.h"
/* define   -----------------------------------------------------------------*/

/* typedef ------------------------------------------------------------------*/

/* variables ----------------------------------------------------------------*/

/* private  functions  ------------------------------------------------------*/
static gpio_type *at32f4x_gpio_get_port(plat_gpio_port_t port)
{
    switch(port)
    {
        case PLAT_GPIO_PORT_A:
        {
            return GPIOA;
        }
        case PLAT_GPIO_PORT_B:
        {
            return GPIOB;
        }
        case PLAT_GPIO_PORT_C:
        {
            return GPIOC;
        }
        case PLAT_GPIO_PORT_D:
        {
            return GPIOD;
        }
        case PLAT_GPIO_PORT_E:
        {
            return GPIOE;
        }
        case PLAT_GPIO_PORT_F:
        {
            return GPIOF;
        }
        case PLAT_GPIO_PORT_G:
        {
            return GPIOG;
        }
        case PLAT_GPIO_PORT_H:
        {
            return GPIOH;
        }
        default:
        {
            return NULL;
        }
    }
}
static uint16_t at32f4x_gpio_get_pin(uint8_t pin)
{
    return (uint16_t)(1u << pin);
}
/* exported functions -------------------------------------------------------*/
platform_err_t
plat_gpio_write(plat_gpio_port_t port, uint8_t pin, plat_gpio_state_t state)
{
    gpio_type *p_gpio = at32f4x_gpio_get_port(port);
    uint16_t pin_num = at32f4x_gpio_get_pin(pin);
    confirm_state pin_state = (PLAT_GPIO_SET == state) ? TRUE:FALSE;
    if((NULL == p_gpio) || (15u < pin))
    {
        return PLATFORM_ERR_PARAM;
    }
    gpio_bits_write(p_gpio, pin_num,pin_state);
    return PLATFORM_ERR_OK;
}

platform_err_t plat_gpio_toggle(plat_gpio_port_t port, uint8_t pin)
{
    gpio_type *p_gpio = at32f4x_gpio_get_port(port);
    uint16_t pin_num = at32f4x_gpio_get_pin(pin);
    if((NULL == p_gpio) || (15u < pin))
    {
        return PLATFORM_ERR_PARAM;
    }
    gpio_bits_toggle(p_gpio, pin_num);
    return PLATFORM_ERR_OK;
}

platform_err_t
plat_gpio_read(plat_gpio_port_t port, uint8_t pin, plat_gpio_state_t *p_state)
{
    gpio_type *p_gpio = at32f4x_gpio_get_port(port);
    uint16_t pin_num = at32f4x_gpio_get_pin(pin);
    if((NULL == p_gpio) || (15u < pin)||NULL == p_state)
    {
        return PLATFORM_ERR_PARAM;
    }
    flag_status ret = gpio_input_data_bit_read(p_gpio, pin_num);
    *p_state = (RESET == ret) ? PLAT_GPIO_RESET:PLAT_GPIO_SET;
    return PLATFORM_ERR_OK;
}

/* end of  file -------------------------------------------------------------*/
