/*
 *@file
 *scheduler_cfg.c

 *@path
 *CYT_ACANX_FW/app/src_m4/scheduler/scheduler_cfg.c

 *@Created on
 *Feb 24, 2023

 *@Author
 *kiran.reddy

 *@Copyright
 *Copyright (c) Ather Energy Ltd.  All rights reserved.

 *@brief
 *This file implements the configure the tasks, that needs to be scheduled.

*/

/*==============================================================================

                           INCLUDE FILES

==============================================================================*/

#include "scheduler_cfg.h"
#include "state_machine.h"
#include "per_wdt.h"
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

void Task1(void);

/*==============================================================================

                        LOCAL AND EXTERNAL DEFINITIONS

==============================================================================*/

/* volatile global variables ***************** */

/* global variables ************************** */

#ifdef SCHM_TASKBLK5MSSIZE
const SchM_SchBlkType SchM_icTaskBlk5ms[SCHM_TASKBLK5MSSIZE] =
{
	{(uint8_t)0,	&Task1},
};
#endif

#ifdef SCHM_TASKBLK10MSSIZE
const SchM_SchBlkType SchM_icTaskBlk10ms[SCHM_TASKBLK10MSSIZE] =
{
	{(uint8_t)0,	&per_wdt_refresh},
};
#endif

#ifdef SCHM_TASKBLK100MSSIZE
const SchM_SchBlkType SchM_icTaskBlk100ms[SCHM_TASKBLK100MSSIZE] =
{
	{(uint8_t)0,	&app_sm_routine_f},
	// {(uint8_t)1,	&per_can_send_default_message},
};
#endif

/* static variables ************************** */

/*==============================================================================

                            LOCAL FUNCTION DEFINITIONS

==============================================================================*/

void Task1(void)
{
	// Do something (sd card operation)
}
