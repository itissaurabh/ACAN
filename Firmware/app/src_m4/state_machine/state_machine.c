/*
 *@file
 *state_machine.c

 *@path
 *CYT_ACANX_FW/app/src_m4/state_machine/state_machine.c

 *@Created on
 *Feb 22, 2023

 *@Author
 *kiran.reddy

 *@Copyright
 *Copyright (c) Ather Energy Ltd.  All rights reserved.

 *@brief
 *State flow for ACAN.

*/

/*==============================================================================

                           INCLUDE FILES

==============================================================================*/

#include <string.h>

#include "state_machine.h"
#include "per_timer.h"
#include "per_gpio.h"
#include "per_can.h"

/*==============================================================================

                      LOCAL DEFINITIONS AND TYPES : MACROS

==============================================================================*/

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

uint32_t last_rx_msg_tick_time = 0, last_err_msg_tick_time = 0;
uint8_t fault_recovery_status = 0;

/* static variables ************************** */

static volatile acan_app_sm_state_e state = ACAN_SM_STATE_INIT;
static uint8_t led_delay_counter[ACAN_SM_STATE_MAX] = {0};

/*==============================================================================

                            LOCAL FUNCTION DEFINITIONS

==============================================================================*/

void app_sm_set_state_init_f(void)
{
	state = ACAN_SM_STATE_INIT;
    memset(led_delay_counter, 0, ACAN_SM_STATE_MAX);
}

void app_sm_set_state_wait_f(void)
{
	state = ACAN_SM_STATE_WAIT;
    memset(led_delay_counter, 0, ACAN_SM_STATE_MAX);
}

void app_sm_set_state_comm_f(void)
{
	state = ACAN_SM_STATE_COMM;
    memset(led_delay_counter, 0, ACAN_SM_STATE_MAX);
}

void app_sm_set_state_fault_f(void)
{
	state = ACAN_SM_STATE_FAULT;
    memset(led_delay_counter, 0, ACAN_SM_STATE_MAX);
}

acan_app_sm_state_e app_sm_get_state_f(void)
{
	return state;
}

void app_sm_init_f()
{
    state = ACAN_SM_STATE_INIT;
    memset(led_delay_counter, 0, ACAN_SM_STATE_MAX);
}

// Run the routine every 100ms
void app_sm_routine_f(void)
{
	switch (state)
	{
	case ACAN_SM_STATE_INIT:
        // both led's on
        per_gpio_set_status_led(RED_LED);
        per_gpio_set_status_led(GREEN_LED);
		break;

	case ACAN_SM_STATE_WAIT:    
        if(per_timer_get_cur_tick() < last_rx_msg_tick_time + 500)
        {
            app_sm_set_state_comm_f();
        }

        // blink green at 1s
        per_gpio_clear_status_led(RED_LED);
        led_delay_counter[ACAN_SM_STATE_WAIT]++;

        if(led_delay_counter[ACAN_SM_STATE_WAIT] == 10)
        {
            per_gpio_toggle_status_led(GREEN_LED);
            led_delay_counter[ACAN_SM_STATE_WAIT] = 0;
        }

		break;

	case ACAN_SM_STATE_COMM:
        if(per_timer_get_cur_tick() > last_rx_msg_tick_time + 2000)
        {
            app_sm_set_state_wait_f();
        }

        // blink green at 300ms
        per_gpio_clear_status_led(RED_LED);
        led_delay_counter[ACAN_SM_STATE_COMM]++;
        
        if(led_delay_counter[ACAN_SM_STATE_COMM] == 3)
        {
            per_gpio_toggle_status_led(GREEN_LED);
            led_delay_counter[ACAN_SM_STATE_COMM] = 0;
        }
		break;

	case ACAN_SM_STATE_FAULT:
        // red led on
        per_gpio_clear_status_led(GREEN_LED);
        per_gpio_set_status_led(RED_LED);

        /* TODO : (opensource) */
        if((error_event == ASDK_CAN_BUS_OFF_EVENT) && 
            (per_timer_get_cur_tick() > last_err_msg_tick_time + 1000))
        {
            fault_recovery_status = per_can_reinit();
            if(fault_recovery_status == 1)
            {
                app_sm_set_state_wait_f();
                error_event = ASDK_CAN_RX_EVENT;
            }
        }
		break;

	default:
        // yellow led on (unknown state)
        per_gpio_set_status_led(RED_LED);
        per_gpio_set_status_led(GREEN_LED);
        break;
	}

}

void app_sm_update_last_rx_msg_time_f(void)
{
    last_rx_msg_tick_time = per_timer_get_cur_tick();
}

void app_sm_update_last_err_msg_time_f(void)
{
    last_err_msg_tick_time = per_timer_get_cur_tick();
}

//////////////////////////////////////////////////////////////// Private Functions
