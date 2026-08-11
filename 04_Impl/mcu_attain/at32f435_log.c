/**
 ******************************************************************************
 *@file               :   at32f435_log.c
 *@brief              :   Provide the HAL APIs of description.
 *@version            :   V1.0 
 *@note               :   1 tab == 4 spaces!  2026
 ******************************************************************************
 */

/* Includes -----------------------------------------------------------------*/
#include "plat_log.h"
#ifdef USE_DEBUG_LOG
#include "elog.h"
#endif
/* define   -----------------------------------------------------------------*/

/* typedef ------------------------------------------------------------------*/

/* variables ----------------------------------------------------------------*/

/* private  functions  ------------------------------------------------------*/

/* exported functions -------------------------------------------------------*/
platform_err_t plat_log_init(void)
{
#ifdef USE_DEBUG_LOG
    if(ELOG_NO_ERR != elog_init())
    {
        return PLATFORM_ERR_HW;
    }
    elog_start();
#endif
    return PLATFORM_ERR_OK;
}
/* end of  file -------------------------------------------------------------*/
