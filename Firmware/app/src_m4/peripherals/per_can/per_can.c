/*
 *@file
 *per_can.c

 *@path
 *CYT_ACANX_FW/app/src_m4/peripherals/per_can/per_can.c

 *@Created on
 *Sep 14, 2023

 *@Author
 *kiran.reddy

 *@Copyright
 *Copyright (c) Ather Energy Ltd.  All rights reserved.

 *@brief
 *

*/

/*==============================================================================

                           INCLUDE FILES

==============================================================================*/

#include <stdint.h>
#include <string.h>

#include "per_can.h"
#include "asdk_error.h"
#include "state_machine.h"

/*==============================================================================

                      LOCAL DEFINITIONS AND TYPES : MACROS

==============================================================================*/

#define PER_CAN_MAILBOX     0U

#define PER_CAN_CHANNEL     ASDK_CAN_MODULE_CAN_CH_4

#define PER_CAN_TX_PIN      MCU_PIN_91
#define PER_CAN_RX_PIN      MCU_PIN_92

/*==============================================================================

                      LOCAL DEFINITIONS AND TYPES : ENUMS

==============================================================================*/

/*==============================================================================

                    LOCAL DEFINITIONS AND TYPES : STRUCTURES

==============================================================================*/

/*==============================================================================

                            LOCAL FUNCTION PROTOTYPES

==============================================================================*/

void __per_can_int_callback(uint8_t can_ch, asdk_can_event_t event, asdk_can_message_t *can_message);

/*==============================================================================

                        LOCAL AND EXTERNAL DEFINITIONS

==============================================================================*/

/* volatile global variables ***************** */

/* global variables ************************** */

circular_queue_t *can_rxd_q;
circular_queue_t *can_snd_q;

uint16_t can_enq_fail = 0;

asdk_can_event_t error_event = ASDK_CAN_RX_EVENT;

/* static variables ************************** */

static asdk_can_config_t per_can_cfg = {
    .mcu_pins = {
      .tx_pin = PER_CAN_TX_PIN,
      .rx_pin = PER_CAN_RX_PIN,
    },

    .controller_settings = {
        .mode = ASDK_CAN_MODE_STANDARD,
        .max_dlc = ASDK_CAN_DLC_8,
        .can_id_type = ASDK_CAN_ID_EXTENDED,
        .bitrate_config.can = {
            .baudrate = ASDK_CAN_BAUDRATE_500K, // tq = 40
            // sampling point = 87.5%
            .bit_time = {
                .prop_segment = 29,
                .phase_segment1 = 5,
                .phase_segment2 = 5,
                .sync_jump_width = 5,
            },
        },
            
        .interrupt_config = {
            .use_interrupt = true,
            .priority = 2,
        },
    },

    .hw_filter = {0}, /* not used */
};

/*==============================================================================

                            LOCAL FUNCTION DEFINITIONS

==============================================================================*/

void per_can_init(circular_queue_t *queue1, circular_queue_t *queue2)
{ 
    asdk_errorcode_t ret_value;

    ret_value = asdk_can_init(PER_CAN_CHANNEL, &per_can_cfg);
    ASDK_DEV_ERROR_ASSERT(ret_value, ASDK_CAN_SUCCESS);

    ret_value = asdk_can_install_callback(__per_can_int_callback);
    ASDK_DEV_ERROR_ASSERT(ret_value, ASDK_CAN_SUCCESS);

    /* Assign the queue to append incoming can data */
    can_rxd_q = queue1;
    can_snd_q = queue2;
}

bool per_can_reinit()
{
    asdk_errorcode_t ret_value;

    ret_value = asdk_can_deinit(PER_CAN_CHANNEL);
    if(ret_value != ASDK_CAN_SUCCESS)
    {
        return false;
    }

    // TODO : resolve this implicit function declaration
    Cy_SysTick_DelayInUs(10000);    // 10ms delay

    ret_value = asdk_can_init(PER_CAN_CHANNEL, &per_can_cfg);
    if(ret_value != ASDK_CAN_SUCCESS)
    {
        return false;
    }

    ret_value = asdk_can_install_callback(__per_can_int_callback);
    if(ret_value != ASDK_CAN_SUCCESS)
    {
        return false;
    }

    return true;
}

bool per_can_is_tx_busy()
{
    asdk_errorcode_t ret_value;
    bool busy_status = true;

    ret_value = asdk_can_is_tx_busy(PER_CAN_CHANNEL, PER_CAN_MAILBOX, &busy_status);
    if(ret_value != ASDK_CAN_SUCCESS)
    {
        return true;
    }

    return busy_status;
}

bool per_can_send_msg(asdk_can_message_t *can_msg)
{
    asdk_errorcode_t ret_value;
    
    ret_value = asdk_can_write(PER_CAN_CHANNEL, PER_CAN_MAILBOX, can_msg);
    if(ret_value != ASDK_CAN_SUCCESS)
    {
        return false;
    }

    return true;
}

void per_can_send_default_message()
{
    static uint32_t can_heartbeat = 0;
    uint8_t data[8] = {0};
    asdk_can_message_t can_default_msg = {
        .can_id = 0x71E,
        .dlc = 8,
        .message = data,
    };
    
    memcpy(data, &can_heartbeat, 4);
    
    asdk_can_write(PER_CAN_CHANNEL, PER_CAN_MAILBOX, &can_default_msg);
    can_heartbeat++;
}

void per_can_iteration()
{
    can_msg_t extracted_msg;
    uint8_t data[8] = {0};
    asdk_can_message_t can_tx_msg = {
                                    .message = data,
                                    };

    if(queue_is_empty(can_snd_q))
        return;
    
    if(per_can_is_tx_busy())
        return;
    
    bool status = dequeue_msg(can_snd_q, &extracted_msg);  

    if(!status)
    {
        can_tx_msg.can_id = extracted_msg.can_id;
        can_tx_msg.dlc = extracted_msg.dlc;
        memcpy(can_tx_msg.message, extracted_msg.data, extracted_msg.dlc);
        memset(&can_tx_msg.message[extracted_msg.dlc], '\0', 8 - extracted_msg.dlc);
        
        asdk_can_write(PER_CAN_CHANNEL, PER_CAN_MAILBOX, &can_tx_msg);
    }
}


//////////////////////////////////////////////////////////////// Private Functions

void __per_can_int_callback(uint8_t can_ch, asdk_can_event_t event, asdk_can_message_t *can_message)
{
    can_msg_t cur_msg;
    int status = 0;

    switch (event)
    {
    case ASDK_CAN_RX_EVENT:
        app_sm_update_last_rx_msg_time_f();

        cur_msg.can_id = can_message->can_id;
        cur_msg.dlc = can_message->dlc;
        memcpy(cur_msg.data, can_message->message, cur_msg.dlc);
        if(cur_msg.dlc < 8)
        {
            memset(&cur_msg.data[cur_msg.dlc], '\0', 8 - cur_msg.dlc);
        }

        status = enqueue_msg(can_rxd_q, cur_msg);
        if(status)
        {
            can_enq_fail++;
        }
        break;

    case ASDK_CAN_TX_COMPLETE_EVENT:
        break;

    case ASDK_CAN_BUS_OFF_EVENT:
        error_event = ASDK_CAN_BUS_OFF_EVENT;
        app_sm_update_last_err_msg_time_f();
        app_sm_set_state_fault_f();
        break;
    
    default:
        break;
    }

}
