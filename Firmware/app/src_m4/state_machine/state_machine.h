#ifndef STATE_MACHINE_H
#define STATE_MACHINE_H

/*==============================================================================

                               INCLUDE FILES

==============================================================================*/

#include <stdint.h>

/*==============================================================================

                      DEFINITIONS AND TYPES : MACROS

==============================================================================*/

/*==============================================================================

                      DEFINITIONS AND TYPES : ENUMS

==============================================================================*/

typedef enum
{
	ACAN_SM_STATE_INIT,
	ACAN_SM_STATE_WAIT,
	ACAN_SM_STATE_COMM,
	ACAN_SM_STATE_FAULT,

  ACAN_SM_STATE_MAX
} acan_app_sm_state_e;

/*==============================================================================

                   DEFINITIONS AND TYPES : STRUCTURES

==============================================================================*/

/*==============================================================================

                           EXTERNAL DECLARATIONS

==============================================================================*/

/*==============================================================================

                           FUNCTION PROTOTYPES

==============================================================================*/

void app_sm_set_state_init_f(void);
void app_sm_set_state_wait_f(void);
void app_sm_set_state_comm_f(void);
void app_sm_set_state_fault_f(void);
acan_app_sm_state_e app_sm_get_state_f(void);

void app_sm_init_f();
void app_sm_routine_f(void);
void app_sm_update_last_rx_msg_time_f(void);
void app_sm_update_last_err_msg_time_f(void); 

#endif // STATE_MACHINE_H
