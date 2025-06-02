/* ASDK User actions starts ************************************************ */

/* ASDK User Action: add application include files */
#include "asdk_platform.h"

#include "asdk_system.h"
#include "asdk_clock.h"

#include "per_uart.h"
#include "per_can.h"
#include "per_gpio.h"
#include "per_timer.h"
#include "per_wdt.h"
#include "state_machine.h"
#include "scheduler.h"
#include "can_msg_queue.h"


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
     .feedback_resistor_trim = 0x1,
    },
};

circular_queue_t can_to_uart_q;
circular_queue_t uart_to_can_q;

/* below functions are called by main.c */

void asdk_app_init()
{
    //Initialize the clock
    asdk_clock_init(&clk_cfg);

    asdk_sys_enable_interrupts();

    /* ASDK User Action: add application init calls */

    queue_init(&can_to_uart_q);
	queue_init(&uart_to_can_q);

    per_gpio_init();

    per_timer_init();

	per_can_init(&can_to_uart_q, &uart_to_can_q);

	per_uart_init(&can_to_uart_q, &uart_to_can_q);

	app_sm_init_f();

	task_scheduler_init();

	per_wdt_init();

	app_sm_set_state_wait_f();
}

void asdk_app_loop()
{
    while(1)
    {
        /* ASDK User Action: add application iteration calls */

        task_scheduler_iteration();

    	per_uart_parse_frame();
    	per_uart_send_iteration();
    	per_can_iteration();
    }
}

/* ASDK User actions ends ************************************************** */
