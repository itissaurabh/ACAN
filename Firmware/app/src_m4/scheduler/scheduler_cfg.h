#ifndef	SCHEDULER_CFG_H
#define	SCHEDULER_CFG_H

/*==============================================================================

                               INCLUDE FILES

==============================================================================*/

#include <stdint.h>

/*==============================================================================

                      DEFINITIONS AND TYPES : MACROS

==============================================================================*/

#define SCHM_TASKBLK5MSSIZE     (uint8_t)1
#define SCHM_TASKBLK10MSSIZE    (uint8_t)1
#define SCHM_TASKBLK100MSSIZE   (uint8_t)1

#define SCHM_5MSTASK            (uint8_t)5
#define SCHM_10MSTASK           (uint8_t)10
#define SCHM_100MSTASK          (uint8_t)100

/*==============================================================================

                      DEFINITIONS AND TYPES : ENUMS

==============================================================================*/

/*==============================================================================

                   DEFINITIONS AND TYPES : STRUCTURES

==============================================================================*/

typedef struct
{
  uint8_t delay;
	void (*fptr)(void);
}SchM_SchBlkType;

/*==============================================================================

                           EXTERNAL DECLARATIONS

==============================================================================*/

extern const SchM_SchBlkType SchM_icTaskBlk5ms[SCHM_TASKBLK5MSSIZE];
extern const SchM_SchBlkType SchM_icTaskBlk10ms[SCHM_TASKBLK10MSSIZE];
extern const SchM_SchBlkType SchM_icTaskBlk100ms[SCHM_TASKBLK100MSSIZE];

/*==============================================================================

                           FUNCTION PROTOTYPES

==============================================================================*/

#endif // SCHEDULER_CFG_H
