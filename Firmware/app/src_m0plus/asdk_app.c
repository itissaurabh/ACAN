/* ASDK User actions starts ************************************************ */

/* ASDK User Action: add application include files */
#include "asdk_platform.h"
#include "asdk_system.h"
#include "asdk_clock.h"

/* below functions are called by main.c */

asdk_clock_config_t clk_cfg = {
    .clk_source = ASDK_CLOCK_SRC_EXT,
    .pll = {
        .input_frequency = 24000000,
        .output_frequency = 160000000,
    },
    .xtal_trim = {
     .watchdog_trim = 0x2,
     .amplitude_trim = 0x4,
     .filter_trim = 0x3,
     .gain_trim = 0x7,
     .feedback_resistor_trim = 0x1}
    };


void asdk_app_init()
{ 

    //Initialize the clock
    asdk_clock_init(&clk_cfg);

    asdk_sys_enable_interrupts();

    //Enable CM4 Core
    Cy_SysEnableApplCore(CY_CORTEX_M4_APPL_ADDR);
}

void asdk_app_loop()
{
    while(1)
    {
        /* ASDK User Action: add application iteration calls */
    }
}

/* ASDK User actions ends ************************************************** */
