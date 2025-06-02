/*
 *@file
 *scheduler.c

 *@path
 *CYT_ACANX_FW/app/src_m4/scheduler/scheduler.c

 *@Created on
 *Feb 24, 2023

 *@Author
 *kiran.reddy

 *@Copyright
 *Copyright (c) Ather Energy Ltd.  All rights reserved.

 *@brief
 *This file implements the scheduler which schedules tasks periodically.

*/

/*==============================================================================

                           INCLUDE FILES

==============================================================================*/

#include "scheduler.h"
#include "scheduler_cfg.h"
#include "per_timer.h"
#include "cy_project.h"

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

/* static variables ************************** */

static uint32_t SchM_OverLd;

/*==============================================================================

                            LOCAL FUNCTION DEFINITIONS

==============================================================================*/

void task_scheduler_init(void)
{
    /* reset overload flag*/
    SchM_OverLd = 0;
}

void task_scheduler_iteration(void)
{
    uint16_t idx_task_blk;
    uint32_t start_sch_time;
    uint32_t end_sch_time;
    uint32_t current_delay;
    bool schm_1ms_trig;

    schm_1ms_trig = per_timer_get_1ms_trigger();

    if(schm_1ms_trig)
    {
        start_sch_time = per_timer_get_cur_tick();
        per_timer_reset_1ms_trigger();

        /* 1Msec Tasks*/

        #ifdef SCHM_TASKBLK5MSSIZE
        /* invoke 5ms task */
        /* current delay for 5ms period */
        current_delay = start_sch_time % SCHM_5MSTASK;
        for(idx_task_blk = 0; idx_task_blk < SCHM_TASKBLK5MSSIZE; idx_task_blk++)
        {
            if(current_delay == SchM_icTaskBlk5ms[idx_task_blk].delay)
            {
                (*(SchM_icTaskBlk5ms[idx_task_blk].fptr))();
            }

        }
        #endif

        #ifdef SCHM_TASKBLK10MSSIZE
        /* invoke 10ms task */
        /* current delay for 10ms period */
        current_delay = start_sch_time % SCHM_10MSTASK;
        for(idx_task_blk = 0; idx_task_blk < SCHM_TASKBLK10MSSIZE; idx_task_blk++)
        {
            if(current_delay == SchM_icTaskBlk10ms[idx_task_blk].delay)
            {
                (*(SchM_icTaskBlk10ms[idx_task_blk].fptr))();
            }
        }
        #endif

        #ifdef SCHM_TASKBLK100MSSIZE
        /* invoke 100ms task */
        /* current delay for 100ms period */
        current_delay = start_sch_time % SCHM_100MSTASK;
        for(idx_task_blk = 0; idx_task_blk < SCHM_TASKBLK100MSSIZE; idx_task_blk++)
        {
            if(current_delay == SchM_icTaskBlk100ms[idx_task_blk].delay)
            {
                (*(SchM_icTaskBlk100ms[idx_task_blk].fptr))();
            }
        }
        #endif

        end_sch_time = per_timer_get_cur_tick();
        /* if execution time is more than 1ms */
        if ((end_sch_time - start_sch_time) > 1)
        {
            SchM_OverLd++;
        }

    }
}

uint32_t scheduler_get_status(void)
{
    /* return overload flag status */
    return SchM_OverLd;
}
