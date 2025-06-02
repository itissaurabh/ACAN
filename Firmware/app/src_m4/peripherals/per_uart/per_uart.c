/*
 *@file
 *per_uart.c

 *@path
 *app/src_m4/peripherals/per_uart/per_uart.c

 *@Created on
 *Sep 15, 2023

 *@Author
 *rashmi.a

 *@Copyright
 *Copyright (c) Ather Energy Ltd.  All rights reserved.

 *@brief
 *

*/

/*==============================================================================

                           INCLUDE FILES

==============================================================================*/

#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#include "per_uart.h"
#include "per_timer.h"
#include "state_machine.h"
#include "cy_project.h"
#include "cy_device_headers.h"

/*==============================================================================

                      LOCAL DEFINITIONS AND TYPES : MACROS

==============================================================================*/

#define E_UART_RX_INTR_FACTER   (                               \
                                CY_SCB_UART_RX_TRIGGER      |   \
                                /*CY_SCB_UART_RX_NOT_EMPTY    |   */\
                                /*CY_SCB_UART_RX_FULL         |   */\
                                CY_SCB_UART_RX_OVERFLOW     |   \
                                CY_SCB_UART_RX_UNDERFLOW    |   \
                                CY_SCB_UART_RX_ERR_FRAME    |   \
                                CY_SCB_UART_RX_ERR_PARITY   |   \
                                CY_SCB_UART_RX_BREAK_DETECT |   \
                                0                               \
                                )

#define E_UART_TX_INTR_FACTER   (                               \
                                CY_SCB_UART_TX_TRIGGER      |   \
                                /*CY_SCB_UART_TX_NOT_FULL     |   */\
                                /*CY_SCB_UART_TX_EMPTY        |   */\
                                CY_SCB_UART_TX_OVERFLOW     |   \
                                /*CY_SCB_UART_TX_UNDERFLOW    |   */\
                                CY_SCB_UART_TX_DONE         |   \
                                /*CY_SCB_UART_TX_NACK         |   */\
                                /*CY_SCB_UART_TX_ARB_LOST     |   */\
                                0                               \
                                )

#define DW1_CHANNEL_0   0
#define DW1_CHANNEL_9   9
#define DMA_BPTR        DW1

#define QUEUE_LENGTH    100
#define DMA_BUFFER_SIZE 19

/*==============================================================================

                      LOCAL DEFINITIONS AND TYPES : ENUMS

==============================================================================*/

/*==============================================================================

                    LOCAL DEFINITIONS AND TYPES : STRUCTURES

==============================================================================*/

typedef struct{
    uint8_t stx;
    uint32_t time_stamp;
    uint8_t dlc;
    uint32_t can_id;
    uint8_t data[8];
    uint8_t etx;
} __attribute__((packed)) uart_frame_t;

typedef struct {
    uint8_t buffer[QUEUE_LENGTH][DMA_BUFFER_SIZE];
    uint8_t head;
    uint8_t tail;
    uint8_t count;
}circular_dma_buffer;

/*==============================================================================

                            LOCAL FUNCTION PROTOTYPES

==============================================================================*/

void DW1_CH9_Receive_IntrISR(void);

void __per_uart_peripheral_init();
void __per_uart_dma_init();

/*==============================================================================

                        LOCAL AND EXTERNAL DEFINITIONS

==============================================================================*/

/* volatile global variables ***************** */

/* global variables ************************** */

cy_stc_scb_uart_context_t   g_stc_uart_context;

uint8_t send_xfer[DMA_BUFFER_SIZE];
uint8_t data_buf[DMA_BUFFER_SIZE] = {0};    // buffer for UART RX API

uint16_t uart_dma_enq_fail = 0, uart_can_msg_enq_fail = 0, uart_enq_msg_count=0;
uint16_t int_counter = 0;

circular_queue_t *uart_txd_q, *uart_rxd_q;
circular_dma_buffer uart_rx_dma_buffer;

/* static variables ************************** */

static cy_stc_pdma_descr_t tx_stcDescr;
static cy_stc_pdma_descr_t rx_stcDescr;
static en_trig_output_pdma1_tr_t trig_output_en;

/* SCB - UART Configuration */
static cy_stc_scb_uart_config_t g_stc_uart_config = {
                                                    .uartMode                   = CY_SCB_UART_STANDARD,
                                                    .oversample                 = 8,
                                                    .dataWidth                  = 8,
                                                    .enableMsbFirst             = false,
                                                    .stopBits                   = CY_SCB_UART_STOP_BITS_1,
                                                    .parity                     = CY_SCB_UART_PARITY_NONE,
                                                    .enableInputFilter          = false,
                                                    .dropOnParityError          = false,
                                                    .dropOnFrameError           = false,
                                                    .enableMutliProcessorMode   = false,
                                                    .receiverAddress            = 0,
                                                    .receiverAddressMask        = 0,
                                                    .acceptAddrInFifo           = false,
                                                    .irdaInvertRx               = false,
                                                    .irdaEnableLowPowerReceiver = false,
                                                    .smartCardRetryOnNack       = false,
                                                    .enableCts                  = false,
                                                    .ctsPolarity                = CY_SCB_UART_ACTIVE_LOW,
                                                    .rtsRxFifoLevel             = 0,
                                                    .rtsPolarity                = CY_SCB_UART_ACTIVE_LOW,
                                                    .breakWidth                 = 0,
                                                    .rxFifoTriggerLevel         = DMA_BUFFER_SIZE,
                                                    .rxFifoIntEnableMask        = E_UART_RX_INTR_FACTER,
                                                    .txFifoTriggerLevel         = 0,
                                                    .txFifoIntEnableMask        = E_UART_TX_INTR_FACTER
                                                    };

const cy_stc_pdma_chnl_config_t chnl0Config = {
    /* CURR_PTR                          */ .PDMA_Descriptor = &tx_stcDescr,
    /* CH_CTL          PREEMPTABLE       */ .preemptable = 0u,
    /* CH_CTL          PRIO              */ .priority = 0u,
    /* CH_CTL          ENABLED           */ .enable = 1u, /* enabled after initialization */
};
const cy_stc_pdma_chnl_config_t rx_chnl9Config = {
    /* CURR_PTR                          */ .PDMA_Descriptor = &rx_stcDescr,
    /* CH_CTL          PREEMPTABLE       */ .preemptable = 0u,
    /* CH_CTL          PRIO              */ .priority = 0u,
    /* CH_CTL          ENABLED           */ .enable = 1u, /* enabled after initialization */
};

static cy_stc_pdma_descr_config_t tx_stcDw1DescrConfig = {
    /* DESCR_CTL       WAIT_FOR_DEACT    */ .deact = 0u,
    /* DESCR_CTL       INTR_TYPE         */ .intrType = CY_PDMA_INTR_X_LOOP_CMPLT,
    /* DESCR_CTL       TR_OUT_TYPE       */ .trigoutType = CY_PDMA_INTR_X_LOOP_CMPLT,
    /* DESCR_CTL       CH_DISABLE        */ .chStateAtCmplt = CY_PDMA_CH_ENABLED,
    /* DESCR_CTL       TR_IN_TYPE        */ .triginType = CY_PDMA_TRIGIN_DESCR,
    /* DESCR_CTL       DATA_SIZE         */ .dataSize = CY_PDMA_BYTE,
    /* DESCR_CTL       SRC_TRANSFER_SIZE */ .srcTxfrSize = 0u,
    /* DESCR_CTL       DST_TRANSFER_SIZE */ .destTxfrSize = 1u,
    /* DESCR_CTL       DESCR_TYPE        */ .descrType = CY_PDMA_1D_TRANSFER,
    /* DESCR_SRC                         */ .srcAddr  = &send_xfer[0],
    /* DESCR_DST                         */ .destAddr = (uint32_t *)&ACX_SCB_UART_TYPE->unTX_FIFO_WR.u32Register,
    /* DESCR_X_CTL     SRC_X_INCR        */ .srcXincr = 1u,
    /* DESCR_X_CTL     DST_X_INCR        */ .destXincr = 0u,
    /* DESCR_X_CTL     X_COUNT           */ .xCount = DMA_BUFFER_SIZE,
    /* DESCR_Y_CTL     SRC_Y_INCR        */ .srcYincr = 0u,
    /* DESCR_Y_CTL     DST_Y_INCR        */ .destYincr = 0u,
    /* DESCR_Y_CTL     Y_COUNT           */ .yCount = 0u,
    /* DESCR_NEXT_PTR                    */ .descrNext = &tx_stcDescr
};

static cy_stc_pdma_descr_config_t rx_stcDw1DescrConfig = {
    /* DESCR_CTL       WAIT_FOR_DEACT    */ .deact = 0u,
    /* DESCR_CTL       INTR_TYPE         */ .intrType = CY_PDMA_INTR_X_LOOP_CMPLT,
    /* DESCR_CTL       TR_OUT_TYPE       */ .trigoutType = CY_PDMA_INTR_X_LOOP_CMPLT,
    /* DESCR_CTL       CH_DISABLE        */ .chStateAtCmplt = CY_PDMA_CH_ENABLED, // CY_PDMA_CH_DISABLED,
    /* DESCR_CTL       TR_IN_TYPE        */ .triginType = CY_PDMA_TRIGIN_XLOOP,
    /* DESCR_CTL       DATA_SIZE         */ .dataSize = CY_PDMA_BYTE,
    /* DESCR_CTL       SRC_TRANSFER_SIZE */ .srcTxfrSize = 1u,
    /* DESCR_CTL       DST_TRANSFER_SIZE */ .destTxfrSize = 0u,
    /* DESCR_CTL       DESCR_TYPE        */ .descrType = CY_PDMA_1D_TRANSFER,
    /* DESCR_SRC                         */ .srcAddr = (uint32_t*)&ACX_SCB_UART_TYPE->unRX_FIFO_RD.u32Register,
    /* DESCR_DST                         */ .destAddr = uart_rx_dma_buffer.buffer[0],
    /* DESCR_X_CTL     SRC_X_INCR        */ .srcXincr = 0u,
    /* DESCR_X_CTL     DST_X_INCR        */ .destXincr = 1u,
    /* DESCR_X_CTL     X_COUNT           */ .xCount = DMA_BUFFER_SIZE,
    /* DESCR_Y_CTL     SRC_Y_INCR        */ .srcYincr = 0u,
    /* DESCR_Y_CTL     DST_Y_INCR        */ .destYincr = 0u,
    /* DESCR_Y_CTL     Y_COUNT           */ .yCount = 0u,
    /* DESCR_NEXT_PTR                    */ .descrNext = &rx_stcDescr
};

/*==============================================================================

                            LOCAL FUNCTION DEFINITIONS

==============================================================================*/

void per_uart_init(circular_queue_t *uart_queue_tx, circular_queue_t *uart_queue_rx)
{
    /* Initialise UART pinmux & enable the peripheral with configured settings */
    __per_uart_peripheral_init();

    /* Initialise DMA for UART + DMA Interrupt for RX */
    __per_uart_dma_init();

    /* Initialise buffers */
    uart_rxd_q = uart_queue_rx;             // UART_RX_Q : data from UART to CAN
    uart_txd_q = uart_queue_tx;             // UART_TX_Q : data from CAN to UART

    uart_rx_dma_buffer.head = 0;
    uart_rx_dma_buffer.tail = 0;
    uart_rx_dma_buffer.count = 0;
}

void per_uart_send_iteration()
{
    uint8_t status = 0;

    static uart_frame_t txd_frame = {.stx=0xAA,
                                    .time_stamp = 0,
                                    .etx=0xBB};

    /* Dequeue from CAN RX buffer to txFrame */
    status = dequeue_msg(uart_txd_q, (can_msg_t*) &txd_frame.dlc);
    if (!status)
    {
        txd_frame.time_stamp = per_timer_get_cur_tick();
        memcpy(send_xfer, (uint8_t*) &txd_frame, DMA_BUFFER_SIZE);
        status = Cy_TrigMux_SwTrigger(trig_output_en, TRIGGER_TYPE_CPUSS_DW1_TR_IN__EDGE, 1u);
    }
}

uint8_t per_uart_parse_frame()
{
    static uart_frame_t last_rxd_frame = {0};
    static can_msg_t can_msg = {0};
    uint8_t status = 0;

    if(uart_rx_dma_buffer.count == 0)
    {
        uart_rx_dma_buffer.head = 0;
        uart_rx_dma_buffer.tail = 0;
        return 1;
    }

    memcpy((uint8_t*) &last_rxd_frame, uart_rx_dma_buffer.buffer[uart_rx_dma_buffer.head], DMA_BUFFER_SIZE);
    uart_rx_dma_buffer.head = (uart_rx_dma_buffer.head + 1) % QUEUE_LENGTH;
    uart_rx_dma_buffer.count--;

    if(last_rxd_frame.stx == 0xAA && last_rxd_frame.etx == 0xBB)
    {
        app_sm_update_last_rx_msg_time_f();
        can_msg.can_id = last_rxd_frame.can_id;
        can_msg.dlc = last_rxd_frame.dlc;
        memcpy(can_msg.data, last_rxd_frame.data, 8);
        
        uart_enq_msg_count++;
        status = enqueue_msg(uart_rxd_q, can_msg);
        if(status)
        {
            return 1;
        }
    }
    else
    {
        uart_can_msg_enq_fail++;
        // TODO : error handling - re init uart
        return 1;
    }

    return 0;

}

//////////////////////////////////////////////////////////////// Private Functions

void __per_uart_peripheral_init()
{
    cy_stc_gpio_pin_config_t    stc_port_pin_cfg_uart = {0};

    stc_port_pin_cfg_uart.driveMode = CY_GPIO_DM_HIGHZ;
    stc_port_pin_cfg_uart.hsiom     = ACX_SCB_UART_RX_PIN_MUX;
    Cy_GPIO_Pin_Init(ACX_SCB_UART_RX_PORT, ACX_SCB_UART_RX_PIN, &stc_port_pin_cfg_uart);

    stc_port_pin_cfg_uart.driveMode = CY_GPIO_DM_STRONG_IN_OFF;
    stc_port_pin_cfg_uart.hsiom     = ACX_SCB_UART_TX_PIN_MUX;
    Cy_GPIO_Pin_Init(ACX_SCB_UART_TX_PORT, ACX_SCB_UART_TX_PIN, &stc_port_pin_cfg_uart);

    /* Assign a programmable divider */
    Cy_SysClk_PeriphAssignDivider(ACX_SCB_UART_PCLK, CY_SYSCLK_DIV_24_5_BIT, 0u);

    Cy_SysClk_PeriphSetFracDivider(CY_SYSCLK_DIV_24_5_BIT, 0u, 9u, 0u);

    /* Enable peripheral divider */
    Cy_SysClk_PeriphEnableDivider(CY_SYSCLK_DIV_24_5_BIT, 0u);
}

void __per_uart_dma_init()
{
    cy_stc_sysint_irq_t stc_sysint_irq_cfg;


    Cy_PDMA_Disable(DMA_BPTR);

    trig_output_en = TRIG_OUT_MUX_1_PDMA1_TR_IN0;

    Cy_PDMA_Descr_Init(&tx_stcDescr, &tx_stcDw1DescrConfig);
    Cy_PDMA_Chnl_Init(DMA_BPTR, DW1_CHANNEL_0, (const cy_stc_pdma_chnl_config_t *)&chnl0Config);
    Cy_PDMA_Chnl_SetInterruptMask(DMA_BPTR, DW1_CHANNEL_0);
    Cy_PDMA_Enable(DMA_BPTR);

    Cy_PDMA_Descr_Init(&rx_stcDescr, &rx_stcDw1DescrConfig);
    Cy_PDMA_Chnl_Init(DMA_BPTR, DW1_CHANNEL_9, (const cy_stc_pdma_chnl_config_t *)&rx_chnl9Config);
    Cy_PDMA_Chnl_SetInterruptMask(DMA_BPTR, DW1_CHANNEL_9);
    Cy_PDMA_Enable(DMA_BPTR);

    /*Interrupt configurations for the DMA in UART Transfer*/
    /* Int1 -> DW1-ch.9 */
    stc_sysint_irq_cfg.sysIntSrc = cpuss_interrupts_dw1_9_IRQn; //(cpuss_interrupts_dw1_0_IRQn + DW1_CHANNEL_9);
    stc_sysint_irq_cfg.intIdx = CPUIntIdx1_IRQn;
    stc_sysint_irq_cfg.isEnabled = true;

    Cy_SysInt_InitIRQ(&stc_sysint_irq_cfg);
    Cy_SysInt_SetSystemIrqVector(stc_sysint_irq_cfg.sysIntSrc, DW1_CH9_Receive_IntrISR);
    NVIC_SetPriority(stc_sysint_irq_cfg.intIdx, 1ul);

    /* Enable Interrrupt */
    NVIC_EnableIRQ(CPUIntIdx1_IRQn);

    Cy_SCB_UART_Init(ACX_SCB_UART_TYPE, &g_stc_uart_config, &g_stc_uart_context);
    Cy_SCB_UART_Enable(ACX_SCB_UART_TYPE);

    /* Call Receive once to start the UART RX */
    Cy_SCB_UART_Receive(ACX_SCB_UART_TYPE, data_buf, DMA_BUFFER_SIZE, &g_stc_uart_context);
    
    /* Trigger MUX for RX DMA */
    Cy_TrigMux_Connect1To1(TRIG_OUT_1TO1_8_SCB_RX_TO_PDMA10, 0u, TRIGGER_TYPE_CPUSS_DW1_TR_IN__EDGE, 0u);
}

void DW1_CH9_Receive_IntrISR(void)
{
    uint8_t DW_Channel_no = 0;
    uint32_t masked = 0;

    DW_Channel_no = Cy_PDMA_GetActiveChnl(DMA_BPTR);
    masked = Cy_PDMA_Chnl_GetInterruptStatusMasked(DMA_BPTR, DW_Channel_no);

    if ((masked & CY_PDMA_INTRCAUSE_COMPLETION) != 0u)
    {
        if(uart_rx_dma_buffer.count < QUEUE_LENGTH)
        {
            uart_rx_dma_buffer.tail = (uart_rx_dma_buffer.tail + 1) % QUEUE_LENGTH;
            uart_rx_dma_buffer.count++;
            rx_stcDw1DescrConfig.destAddr = (void *) uart_rx_dma_buffer.buffer[uart_rx_dma_buffer.tail];
        }
        else
        {
            uart_dma_enq_fail++;
        }

        Cy_PDMA_Chnl_ClearInterrupt(DMA_BPTR, DW1_CHANNEL_9);
        Cy_SCB_ClearRxInterrupt(ACX_SCB_UART_TYPE, Cy_SCB_GetRxInterruptMask(ACX_SCB_UART_TYPE));
    }
    int_counter++;
}
