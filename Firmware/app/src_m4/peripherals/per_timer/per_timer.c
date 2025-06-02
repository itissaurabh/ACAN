/*
 *@file
 *per_timer.c

 *@path
 *CYT_ACANX_FW/app/src_m4/peripherals/per_timer/per_timer.c

 *@Created on
 *Jan 28, 2024

 *@Author
 *kiran.reddy

 *@Copyright
 *Copyright (c) Ather Energy Ltd.  All rights reserved.

 *@brief
 *This file implements the timer module for scheduler.

*/

/*==============================================================================

                           INCLUDE FILES

==============================================================================*/

#include "per_timer.h"

/* Standard includes */

/* ASDK includes */
#include "asdk_platform.h"
#include "asdk_error.h"
#include "asdk_timer.h"

/*==============================================================================

                      LOCAL DEFINITIONS AND TYPES : MACROS

==============================================================================*/

#define PER_TIMER_CHANNEL               ASDK_TIMER_MODULE_CH_0

#define PER_TIMER_CLOCK_FREQ_100KHZ     100000U    // 100KHz -> 10us period
#define PER_TIMER_PERIOD_1MS_TICKS      100U       // 100 ticks x 10us = 1ms (100KHz clock)

/*==============================================================================

                      LOCAL DEFINITIONS AND TYPES : ENUMS

==============================================================================*/

/*==============================================================================

                    LOCAL DEFINITIONS AND TYPES : STRUCTURES

==============================================================================*/

/*==============================================================================

                            LOCAL FUNCTION PROTOTYPES

==============================================================================*/

void __per_timer_callback(asdk_timer_event_t timer_event);

/*==============================================================================

                        LOCAL AND EXTERNAL DEFINITIONS

==============================================================================*/

/* volatile global variables ***************** */

volatile uint64_t acan_glbl_tick_timer_ms = 0u;
volatile bool trigger_flag = false;

/* global variables ************************** */

asdk_timer_t per_timer_cfg = {
    .type = ASDK_TIMER_TYPE_PERIODIC,
    .direction = ASDK_TIMER_COUNT_DIRECTION_UP,
    .counter_clock = {
        .frequency = PER_TIMER_CLOCK_FREQ_100KHZ,
        .prescaler = ASDK_CLOCK_PRESCALER_1,
    },
    .mode = {
        .type = ASDK_TIMER_MODE_TIMER,
        .config.timer = {
            .timer_period = PER_TIMER_PERIOD_1MS_TICKS,
            .callback = &__per_timer_callback,
        }
    },
    .interrupt = {
        .enable = true,
        .priority = 3,
    },
};

/* static variables ************************** */

/*==============================================================================

                            LOCAL FUNCTION DEFINITIONS

==============================================================================*/

void per_timer_init()
{
    asdk_errorcode_t ret_value;

    ret_value = asdk_timer_init(PER_TIMER_CHANNEL, &per_timer_cfg);
    ASDK_DEV_ERROR_ASSERT(ret_value, ASDK_TIMER_SUCCESS);

    ret_value = asdk_timer_start(PER_TIMER_CHANNEL);
    ASDK_DEV_ERROR_ASSERT(ret_value, ASDK_TIMER_SUCCESS);
}


uint64_t per_timer_get_cur_tick(void)
{
    return acan_glbl_tick_timer_ms;
}

bool per_timer_get_1ms_trigger(void)
{
    return trigger_flag;
}

void per_timer_reset_1ms_trigger(void)
{
    trigger_flag = false;

}

//////////////////////////////////////////////////////////////// Private Functions

void __per_timer_callback(asdk_timer_event_t timer_event)
{
    if (timer_event == ASDK_TIMER_TERMINAL_COUNT_EVENT)
    {
        acan_glbl_tick_timer_ms++;

        if(trigger_flag == false)
        {
            trigger_flag = true;
        }
    }
    else
    {
        /* Do nothing */
    }
}
