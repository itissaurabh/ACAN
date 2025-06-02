/*
 *@file
 *per_wdt.c

 *@path
 *CYT_ACANX_FW/app/src_m4/peripherals/per_wdt/per_wdt.c

 *@Created on
 *Feb 24, 2023

 *@Author
 *kiran.reddy

 *@Copyright
 *Copyright (c) Ather Energy Ltd.  All rights reserved.

 *@brief
 *This file implements watchdog module.

*/

/*==============================================================================

                           INCLUDE FILES

==============================================================================*/

#include "per_wdt.h"

/* Standard includes */

/* ASDK includes */
#include "asdk_platform.h"
#include "asdk_system.h"
#include "asdk_error.h"
#include "asdk_wdt.h"

/*==============================================================================

                      LOCAL DEFINITIONS AND TYPES : MACROS

==============================================================================*/

#define PER_WDT_CHANNEL_NO		0U
#define PER_WDT_TIMEOUT_500MS	500U	/* 500 milliseconds */

/*==============================================================================

                      LOCAL DEFINITIONS AND TYPES : ENUMS

==============================================================================*/

/*==============================================================================

                    LOCAL DEFINITIONS AND TYPES : STRUCTURES

==============================================================================*/

/*==============================================================================

                            LOCAL FUNCTION PROTOTYPES

==============================================================================*/

/*==============================================================================

                        LOCAL AND EXTERNAL DEFINITIONS

==============================================================================*/

/* volatile global variables ***************** */

/* global variables ************************** */

asdk_wdt_config_t per_wdt_cfg = {
    .wdt_no = PER_WDT_CHANNEL_NO,										/*!< WDT number(WDT module) */
    .wdt_type = ASDK_WDT_TYPE_INDEPENDENT,								/*!< WDT type: IWDT or WWDT */
    .wdt_timeout_value_in_ms = PER_WDT_TIMEOUT_500MS,					/*!< WDT timeout value in ms */
    .wdt_wwdt_config = {
		.lower_window_timeout_value_in_ms = 0,							/*!< WWDT configuration parameters */
		.upper_window_timeout_value_in_ms = 0,							/*!< WWDT configuration parameters */
	},
    .wdt_timeout_action = ASDK_WDT_TIMEOUT_ACTION_RESET,				/*!< WDT timeout action to be taken */
    .wdt_warn_timeout_value_in_ms = 0,									/*!< WDT warning timeout value */
    .wdt_warn_timeout_action = ASDK_WDT_WARN_TIMEOUT_ACTION_NONE,		/*!< WDT warn action to taken */
	.enable_wdt_in_debug = true,                                       /*!< Enable or disable WDT in DEBUG mode */
    .enable_wdt = true,
};

/* static variables ************************** */

/*==============================================================================

                            LOCAL FUNCTION DEFINITIONS

==============================================================================*/

void per_wdt_init(void)
{
	asdk_errorcode_t ret_value;

	/*Disable global interrupts*/
	asdk_sys_disable_interrupts();

	ret_value = asdk_watchdog_deinit(PER_WDT_CHANNEL_NO);
    ASDK_DEV_ERROR_ASSERT(ret_value, ASDK_WDT_STATUS_SUCCESS);

    ret_value = asdk_watchdog_init(&per_wdt_cfg);
    ASDK_DEV_ERROR_ASSERT(ret_value, ASDK_WDT_STATUS_SUCCESS);

	/* Enable global interrupts */
	asdk_sys_enable_interrupts();
}

void per_wdt_deinit(void)
{
	asdk_errorcode_t ret_value;

	/*Disable global interrupts*/
	asdk_sys_disable_interrupts();

	ret_value = asdk_watchdog_deinit(PER_WDT_CHANNEL_NO);
	ASDK_DEV_ERROR_ASSERT(ret_value, ASDK_WDT_STATUS_SUCCESS);

	/* Enable global interrupts */
	asdk_sys_enable_interrupts();
}

void per_wdt_refresh(void)
{
	/*Disable global interrupts*/
	asdk_sys_disable_interrupts();

	asdk_watchdog_refresh(PER_WDT_CHANNEL_NO);

	/* Enable global interrupts */
	asdk_sys_enable_interrupts();
}

//////////////////////////////////////////////////////////////// Private Functions
