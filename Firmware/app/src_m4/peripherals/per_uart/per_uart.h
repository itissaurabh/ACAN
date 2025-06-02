#ifndef PER_UART_H
#define PER_UART_H

/*==============================================================================

                               INCLUDE FILES

==============================================================================*/

#include <stdint.h>
#include <stdbool.h>

#include "scb/cy_scb_uart.h"
#include "can_msg_queue.h"

/*==============================================================================

                      DEFINITIONS AND TYPES : MACROS

==============================================================================*/

// Pinmux Configurations
#define ACX_SCB_UART_TYPE			SCB0
#define ACX_SCB_UART_RX_PIN_MUX		P0_0_SCB0_UART_RX
#define ACX_SCB_UART_RX_PORT		GPIO_PRT0
#define ACX_SCB_UART_RX_PIN			0u
#define ACX_SCB_UART_TX_PIN_MUX		P0_1_SCB0_UART_TX
#define ACX_SCB_UART_TX_PORT		GPIO_PRT0
#define ACX_SCB_UART_TX_PIN			1u
#define ACX_SCB_UART_PCLK			PCLK_SCB0_CLOCK
#define ACX_SCB_UART_IRQN			scb_0_interrupt_IRQn

#define E_UART_BAUD_1MBPS			1000000

/*==============================================================================

                      DEFINITIONS AND TYPES : ENUMS

==============================================================================*/

/*==============================================================================

                   DEFINITIONS AND TYPES : STRUCTURES

==============================================================================*/

/*==============================================================================

                           EXTERNAL DECLARATIONS

==============================================================================*/

/*==============================================================================

                           FUNCTION PROTOTYPES

==============================================================================*/

void per_uart_init(circular_queue_t *uart_queue_tx, circular_queue_t *uart_queue_rx);
void per_uart_send_iteration();
uint8_t per_uart_parse_frame();

#endif // PER_UART_H
