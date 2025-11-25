# Tutorial 01: ACAN Code Deep Dive

## Overview

This tutorial provides a comprehensive walkthrough of the ACAN repository. By the end, you'll understand the entire codebase structure, firmware architecture, and how all components interact.

**Time Required:** 2-3 hours
**Difficulty:** Intermediate
**Prerequisites:** C programming, embedded systems basics, Python fundamentals

---

## Table of Contents

1. [Repository Architecture](#1-repository-architecture)
2. [Firmware Deep Dive](#2-firmware-deep-dive)
3. [Peripheral Drivers Analysis](#3-peripheral-drivers-analysis)
4. [State Machine Implementation](#4-state-machine-implementation)
5. [Message Queue System](#5-message-queue-system)
6. [Host Utilities Analysis](#6-host-utilities-analysis)
7. [Build System](#7-build-system)
8. [Data Flow Analysis](#8-data-flow-analysis)

---

## 1. Repository Architecture

### 1.1 Directory Structure Overview

```
ACAN/
├── Firmware/                    # Embedded firmware (C)
│   ├── app/                     # Application code
│   │   ├── main.c              # Entry point
│   │   ├── config/             # Build configurations
│   │   ├── linker_files/       # Memory layout scripts
│   │   ├── src_m0plus/         # Cortex-M0+ core code
│   │   └── src_m4/             # Cortex-M4 core code (main logic)
│   ├── asdk/                   # SDK submodule
│   ├── version/                # Version info
│   ├── CMakeLists.txt          # CMake configuration
│   └── build.py                # Build automation
│
├── Utilities/                   # Host-side tools (Python)
│   ├── universal/              # Cross-platform scripts
│   └── linux/                  # Linux-specific (SocketCAN)
│
├── Hardware/                    # Design files
│   ├── 1. Schematic/           # Circuit diagrams
│   ├── 2. Board/               # PCB layout
│   └── 3. Gerber and Assembly/ # Manufacturing files
│
└── README.md                    # Project documentation
```

### 1.2 Technology Stack

| Layer | Technology | Purpose |
|-------|------------|---------|
| **Hardware** | Infineon CYT2B75CAE | Dual-core ARM MCU (M4 + M0+) |
| **Firmware** | C with ASDK | Real-time CAN/UART handling |
| **Host Software** | Python 3 | Serial-to-UDP bridge, utilities |
| **Build System** | CMake + Ninja | Cross-platform compilation |

### 1.3 Design Principles

The ACAN project follows several key design principles:

1. **Separation of Concerns:** Peripheral drivers are isolated from application logic
2. **Low Latency:** Static scheduling with independent UART/CAN operations
3. **Cross-Platform:** Python utilities work on Windows, Linux, and macOS
4. **Fault Tolerance:** Watchdog timer and automatic CAN bus recovery

---

## 2. Firmware Deep Dive

### 2.1 Entry Point (main.c)

The firmware entry point is minimal and delegates to the application layer:

```c
// Firmware/app/main.c
#include "asdk_app.h"

int main(void)
{
    asdk_app_init();   // Initialize all peripherals
    asdk_app_loop();   // Enter main event loop (never returns)
    return 0;          // Never reached
}
```

**Design Decision:** The main function is intentionally minimal. This allows:
- Easy unit testing of initialization code
- Clear separation between startup and runtime
- Consistent entry point for bootloader handoff

### 2.2 Application Initialization (asdk_app.c)

The initialization sequence follows a specific order to ensure proper hardware setup:

```c
// Firmware/app/src_m4/asdk_app.c

void asdk_app_init(void)
{
    // 1. System Clock Configuration
    // Set up PLL to achieve 160 MHz from 24 MHz crystal
    SystemInit();  // ASDK function

    // 2. Enable Global Interrupts
    __enable_irq();

    // 3. Initialize Message Queues (must be before peripheral init)
    can_msg_queue_init(&uart_rx_queue);  // UART → CAN queue
    can_msg_queue_init(&can_rx_queue);   // CAN → UART queue

    // 4. Initialize Peripherals (order matters!)
    per_gpio_init();    // LEDs first for status indication
    per_timer_init();   // Timer for scheduling
    per_can_init();     // CAN controller
    per_uart_init();    // UART for USB communication

    // 5. Initialize State Machine
    app_sm_init();      // Start in INIT state, LEDs both ON

    // 6. Start Task Scheduler
    task_scheduler_init();  // 1ms tick, 100ms routine

    // 7. Initialize Watchdog (must be last)
    per_wdt_init();     // Start watchdog timer

    // 8. Transition to WAIT State
    app_sm_set_state_wait();  // Ready for communication
}
```

**Critical Order Rationale:**

1. **Clock first:** All peripherals depend on stable clock
2. **Queues before peripherals:** Prevents null pointer access in ISRs
3. **GPIO early:** Allows visual feedback during init
4. **Timer before CAN/UART:** Timing functions needed for message timestamping
5. **Watchdog last:** Ensures system is fully initialized before timeout starts

### 2.3 Main Event Loop

The main loop implements a cooperative multitasking model:

```c
void asdk_app_loop(void)
{
    while (1)
    {
        // Task 1: Run scheduler (triggers state machine every 100ms)
        task_scheduler_iteration();

        // Task 2: Parse incoming UART frames
        per_uart_parse_frame();

        // Task 3: Send queued messages over UART
        per_uart_send_iteration();

        // Task 4: Process CAN bus operations
        per_can_iteration();

        // Watchdog is refreshed in scheduler
    }
}
```

**Loop Characteristics:**
- **Non-blocking:** Each function returns quickly
- **Polling-based:** No task switching overhead
- **Deterministic:** Fixed execution order ensures predictable timing
- **Interrupt-cooperative:** ISRs handle data arrival, loop handles processing

### 2.4 Task Scheduler (scheduler.c)

The scheduler provides a simple, deterministic timing mechanism:

```c
// Firmware/app/src_m4/scheduler/scheduler.c

#define SCHEDULER_TICK_MS       1      // 1ms tick resolution
#define STATE_ROUTINE_PERIOD_MS 100    // 100ms = 10Hz

static uint32_t tick_counter = 0;
static uint32_t last_routine_tick = 0;

void task_scheduler_init(void)
{
    tick_counter = 0;
    last_routine_tick = 0;
}

void task_scheduler_iteration(void)
{
    uint32_t current_tick = per_timer_get_cur_tick();

    // Check if 1ms has passed (scheduler tick)
    if (current_tick > tick_counter)
    {
        tick_counter = current_tick;

        // Check if 100ms has passed (state routine)
        if ((current_tick - last_routine_tick) >= STATE_ROUTINE_PERIOD_MS)
        {
            last_routine_tick = current_tick;

            // Execute state machine routine
            app_sm_routine_f();

            // Refresh watchdog
            per_wdt_refresh();
        }
    }
}
```

**Scheduler Design Notes:**

- **Static scheduling:** No dynamic task priority or preemption
- **Fixed period:** 100ms routine period chosen for human-perceptible LED blink rates
- **Watchdog integration:** Refresh in scheduler ensures system health monitoring

---

## 3. Peripheral Drivers Analysis

### 3.1 CAN Driver (per_can.c)

The CAN driver interfaces with the Infineon MCAN (Modular CAN) controller:

```c
// Firmware/app/src_m4/peripherals/per_can/per_can.c

// CAN Configuration Constants
#define CAN_BAUDRATE          500000    // 500 kbps
#define CAN_CHANNEL           4         // MCAN channel 4
#define CAN_MAX_DLC           8         // Standard CAN frame

// Bit Timing Parameters (87.5% sampling point)
#define CAN_PROP_SEG          29
#define CAN_PHASE_SEG1        5
#define CAN_PHASE_SEG2        5
#define CAN_SJW               5

void per_can_init(void)
{
    asdk_can_config_t can_cfg = {
        .channel = CAN_CHANNEL,
        .mode = ASDK_CAN_MODE_NORMAL,
        .baudrate = CAN_BAUDRATE,
        .prop_seg = CAN_PROP_SEG,
        .phase_seg1 = CAN_PHASE_SEG1,
        .phase_seg2 = CAN_PHASE_SEG2,
        .sjw = CAN_SJW,
        .rx_callback = can_rx_callback,
        .error_callback = can_error_callback
    };

    asdk_can_init(&can_cfg);
}
```

**CAN RX Callback (Interrupt Context):**

```c
static void can_rx_callback(asdk_can_msg_t *msg)
{
    can_msg_t queue_msg;

    // Populate message structure
    queue_msg.id = msg->arb_id;
    queue_msg.dlc = msg->dlc;
    queue_msg.timestamp = per_timer_get_cur_tick();
    memcpy(queue_msg.data, msg->data, 8);

    // Enqueue for UART transmission
    can_msg_queue_push(&can_rx_queue, &queue_msg);

    // Update last RX time (for state machine)
    app_sm_update_rx_time(queue_msg.timestamp);
}
```

**CAN TX Function:**

```c
void per_can_send(can_msg_t *msg)
{
    asdk_can_msg_t can_msg = {
        .arb_id = msg->id,
        .id_type = ASDK_CAN_ID_EXTENDED,  // 29-bit IDs
        .dlc = msg->dlc,
        .data = {0}
    };
    memcpy(can_msg.data, msg->data, msg->dlc);

    asdk_can_transmit(CAN_CHANNEL, &can_msg);
}

void per_can_iteration(void)
{
    can_msg_t msg;

    // Process one message per iteration (non-blocking)
    if (can_msg_queue_pop(&uart_rx_queue, &msg))
    {
        per_can_send(&msg);
    }
}
```

**Error Callback:**

```c
static void can_error_callback(asdk_can_error_t error)
{
    switch (error)
    {
        case ASDK_CAN_ERROR_BUS_OFF:
            // Set fault state, LED indication
            app_sm_set_state_fault();
            // Attempt automatic recovery
            asdk_can_bus_off_recovery(CAN_CHANNEL);
            break;

        case ASDK_CAN_ERROR_WARNING:
            // Log warning, continue operation
            break;

        case ASDK_CAN_ERROR_PASSIVE:
            // Enter error passive mode
            break;
    }
}
```

### 3.2 UART Driver (per_uart.c)

The UART driver implements DMA-based reception and interrupt-driven transmission:

```c
// Firmware/app/src_m4/peripherals/per_uart/per_uart.c

// UART Configuration
#define UART_BAUDRATE       1000000   // 1 Mbps
#define UART_CHANNEL        0         // SCB0
#define UART_FRAME_SIZE     19        // Bytes per frame
#define DMA_RX_CHANNEL      9
#define DMA_TX_CHANNEL      0

// Frame Protocol Constants
#define FRAME_STX           0xAA      // Start byte
#define FRAME_ETX           0xBB      // End byte

// DMA receive buffer
static uint8_t dma_rx_buffer[UART_FRAME_SIZE];
```

**Frame Format (19 bytes):**

```
┌──────┬───────────┬─────┬────────┬──────────┬──────┐
│ STX  │ Timestamp │ DLC │ CAN ID │   Data   │ ETX  │
│ 0xAA │  4 bytes  │ 1B  │ 4 bytes│ 8 bytes  │ 0xBB │
└──────┴───────────┴─────┴────────┴──────────┴──────┘
 Byte 0   1-4        5      6-9     10-17      18
```

**UART Initialization:**

```c
void per_uart_init(void)
{
    asdk_uart_config_t uart_cfg = {
        .channel = UART_CHANNEL,
        .baudrate = UART_BAUDRATE,
        .data_bits = 8,
        .stop_bits = 1,
        .parity = ASDK_UART_PARITY_NONE,
        .rx_pin = {.port = 0, .pin = 0},
        .tx_pin = {.port = 0, .pin = 1}
    };

    asdk_uart_init(&uart_cfg);

    // Configure DMA for RX
    asdk_dma_config_t dma_rx_cfg = {
        .channel = DMA_RX_CHANNEL,
        .src = (uint32_t)&SCB0->RX_FIFO_RD,
        .dst = (uint32_t)dma_rx_buffer,
        .count = UART_FRAME_SIZE,
        .callback = uart_dma_rx_callback
    };

    asdk_dma_init(&dma_rx_cfg);
    asdk_dma_start(DMA_RX_CHANNEL);
}
```

**Frame Parser:**

```c
void per_uart_parse_frame(void)
{
    // Check if DMA transfer complete
    if (!dma_rx_complete) return;

    // Validate frame markers
    if (dma_rx_buffer[0] != FRAME_STX ||
        dma_rx_buffer[18] != FRAME_ETX)
    {
        // Invalid frame, discard and restart DMA
        asdk_dma_start(DMA_RX_CHANNEL);
        return;
    }

    // Parse frame fields
    can_msg_t msg;

    // Timestamp (bytes 1-4, little-endian)
    msg.timestamp = dma_rx_buffer[1] |
                    (dma_rx_buffer[2] << 8) |
                    (dma_rx_buffer[3] << 16) |
                    (dma_rx_buffer[4] << 24);

    // DLC (byte 5)
    msg.dlc = dma_rx_buffer[5];
    if (msg.dlc > 8) msg.dlc = 8;  // Clamp to max

    // CAN ID (bytes 6-9, little-endian)
    msg.id = dma_rx_buffer[6] |
             (dma_rx_buffer[7] << 8) |
             (dma_rx_buffer[8] << 16) |
             (dma_rx_buffer[9] << 24);

    // Data (bytes 10-17)
    memcpy(msg.data, &dma_rx_buffer[10], 8);

    // Enqueue for CAN transmission
    can_msg_queue_push(&uart_rx_queue, &msg);

    // Update RX time for state machine
    app_sm_update_rx_time(per_timer_get_cur_tick());

    // Restart DMA for next frame
    asdk_dma_start(DMA_RX_CHANNEL);
}
```

**Frame Transmitter:**

```c
void per_uart_send_frame(can_msg_t *msg)
{
    uint8_t frame[UART_FRAME_SIZE];

    // Build frame
    frame[0] = FRAME_STX;

    // Timestamp (little-endian)
    frame[1] = (msg->timestamp >> 0) & 0xFF;
    frame[2] = (msg->timestamp >> 8) & 0xFF;
    frame[3] = (msg->timestamp >> 16) & 0xFF;
    frame[4] = (msg->timestamp >> 24) & 0xFF;

    // DLC
    frame[5] = msg->dlc;

    // CAN ID (little-endian)
    frame[6] = (msg->id >> 0) & 0xFF;
    frame[7] = (msg->id >> 8) & 0xFF;
    frame[8] = (msg->id >> 16) & 0xFF;
    frame[9] = (msg->id >> 24) & 0xFF;

    // Data
    memcpy(&frame[10], msg->data, 8);

    frame[18] = FRAME_ETX;

    // Transmit via UART
    asdk_uart_transmit(UART_CHANNEL, frame, UART_FRAME_SIZE);
}

void per_uart_send_iteration(void)
{
    can_msg_t msg;

    // Send one message per iteration
    if (can_msg_queue_pop(&can_rx_queue, &msg))
    {
        per_uart_send_frame(&msg);
    }
}
```

### 3.3 GPIO Driver (per_gpio.c)

The GPIO driver manages LEDs and user input:

```c
// Firmware/app/src_m4/peripherals/per_gpio/per_gpio.c

typedef enum {
    LED_RED = 0,
    LED_GREEN = 1
} led_t;

// Pin Definitions
#define LED_RED_PORT    X
#define LED_RED_PIN     Y
#define LED_GREEN_PORT  X
#define LED_GREEN_PIN   Z
#define USER_BUTTON_PORT A
#define USER_BUTTON_PIN  B

void per_gpio_init(void)
{
    // Configure LED pins as output
    asdk_gpio_config_t led_cfg = {
        .mode = ASDK_GPIO_MODE_OUTPUT,
        .pull = ASDK_GPIO_PULL_NONE,
        .drive = ASDK_GPIO_DRIVE_STRONG
    };

    asdk_gpio_init(LED_RED_PORT, LED_RED_PIN, &led_cfg);
    asdk_gpio_init(LED_GREEN_PORT, LED_GREEN_PIN, &led_cfg);

    // Configure button as input with pull-up
    asdk_gpio_config_t btn_cfg = {
        .mode = ASDK_GPIO_MODE_INPUT,
        .pull = ASDK_GPIO_PULL_UP,
        .drive = ASDK_GPIO_DRIVE_NONE
    };

    asdk_gpio_init(USER_BUTTON_PORT, USER_BUTTON_PIN, &btn_cfg);
}

void per_gpio_set_led(led_t led, bool state)
{
    if (led == LED_RED)
        asdk_gpio_write(LED_RED_PORT, LED_RED_PIN, state);
    else
        asdk_gpio_write(LED_GREEN_PORT, LED_GREEN_PIN, state);
}

void per_gpio_toggle_status_led(led_t led)
{
    if (led == LED_RED)
        asdk_gpio_toggle(LED_RED_PORT, LED_RED_PIN);
    else
        asdk_gpio_toggle(LED_GREEN_PORT, LED_GREEN_PIN);
}
```

### 3.4 Timer Driver (per_timer.c)

The timer driver provides system tick functionality:

```c
// Firmware/app/src_m4/peripherals/per_timer/per_timer.c

static volatile uint32_t system_tick = 0;

void per_timer_init(void)
{
    // Configure SysTick for 1ms interrupt
    asdk_systick_config_t tick_cfg = {
        .period_us = 1000,  // 1ms
        .callback = systick_callback
    };

    asdk_systick_init(&tick_cfg);
    asdk_systick_start();
}

static void systick_callback(void)
{
    system_tick++;
}

uint32_t per_timer_get_cur_tick(void)
{
    return system_tick;
}

// Calculate time difference (handles overflow)
uint32_t per_timer_get_elapsed(uint32_t start_tick)
{
    uint32_t current = system_tick;
    if (current >= start_tick)
        return current - start_tick;
    else
        return (0xFFFFFFFF - start_tick) + current + 1;
}
```

### 3.5 Watchdog Driver (per_wdt.c)

The watchdog ensures system recovery from hangs:

```c
// Firmware/app/src_m4/peripherals/per_wdt/per_wdt.c

#define WDT_TIMEOUT_MS  1000  // 1 second timeout

void per_wdt_init(void)
{
    asdk_wdt_config_t wdt_cfg = {
        .timeout_ms = WDT_TIMEOUT_MS,
        .mode = ASDK_WDT_MODE_RESET  // Reset MCU on timeout
    };

    asdk_wdt_init(&wdt_cfg);
    asdk_wdt_start();
}

void per_wdt_refresh(void)
{
    asdk_wdt_refresh();  // Must be called within 1 second
}
```

---

## 4. State Machine Implementation

### 4.1 State Definitions

```c
// Firmware/app/src_m4/state_machine/state_machine.h

typedef enum {
    ACAN_SM_STATE_INIT = 0,   // Initialization phase
    ACAN_SM_STATE_WAIT = 1,   // Idle, waiting for messages
    ACAN_SM_STATE_COMM = 2,   // Active communication
    ACAN_SM_STATE_FAULT = 3   // Error condition
} acan_sm_state_t;
```

### 4.2 State Behavior

| State | LED Red | LED Green | Condition |
|-------|---------|-----------|-----------|
| INIT | ON | ON | System initializing |
| WAIT | OFF | Blink 1Hz | No recent messages |
| COMM | OFF | Blink 3.3Hz | Active communication |
| FAULT | ON | OFF | CAN bus error |

### 4.3 State Machine Implementation

```c
// Firmware/app/src_m4/state_machine/state_machine.c

static acan_sm_state_t current_state = ACAN_SM_STATE_INIT;
static uint32_t last_rx_msg_tick_time = 0;

// Timing constants
#define COMM_ENTRY_THRESHOLD_MS   500   // Enter COMM if msg within 500ms
#define COMM_EXIT_THRESHOLD_MS    2000  // Exit COMM after 2s silence

void app_sm_init(void)
{
    current_state = ACAN_SM_STATE_INIT;
    last_rx_msg_tick_time = 0;

    // Both LEDs ON during init
    per_gpio_set_led(LED_RED, true);
    per_gpio_set_led(LED_GREEN, true);
}

void app_sm_update_rx_time(uint32_t tick)
{
    last_rx_msg_tick_time = tick;
}

void app_sm_set_state_wait(void)
{
    current_state = ACAN_SM_STATE_WAIT;
    per_gpio_set_led(LED_RED, false);
    // Green LED controlled by routine
}

void app_sm_set_state_comm(void)
{
    current_state = ACAN_SM_STATE_COMM;
    per_gpio_set_led(LED_RED, false);
    // Green LED controlled by routine (faster blink)
}

void app_sm_set_state_fault(void)
{
    current_state = ACAN_SM_STATE_FAULT;
    per_gpio_set_led(LED_RED, true);
    per_gpio_set_led(LED_GREEN, false);
}

// Called every 100ms by scheduler
void app_sm_routine_f(void)
{
    uint32_t current_tick = per_timer_get_cur_tick();
    uint32_t time_since_rx = current_tick - last_rx_msg_tick_time;

    switch (current_state)
    {
        case ACAN_SM_STATE_INIT:
            // Should not be here during normal operation
            break;

        case ACAN_SM_STATE_WAIT:
            // Check for recent activity
            if (time_since_rx < COMM_ENTRY_THRESHOLD_MS)
            {
                app_sm_set_state_comm();
            }
            else
            {
                // Blink green LED at 1Hz (toggle every 500ms)
                // Since routine runs at 100ms, toggle every 5th call
                static uint8_t wait_counter = 0;
                if (++wait_counter >= 5)
                {
                    wait_counter = 0;
                    per_gpio_toggle_status_led(LED_GREEN);
                }
            }
            break;

        case ACAN_SM_STATE_COMM:
            // Check for communication timeout
            if (time_since_rx > COMM_EXIT_THRESHOLD_MS)
            {
                app_sm_set_state_wait();
            }
            else
            {
                // Blink green LED at 3.3Hz (toggle every 150ms)
                // Since routine runs at 100ms, toggle every 1.5 calls
                // Approximate with alternating 1-2 counts
                static uint8_t comm_counter = 0;
                static uint8_t comm_threshold = 2;
                if (++comm_counter >= comm_threshold)
                {
                    comm_counter = 0;
                    comm_threshold = (comm_threshold == 2) ? 1 : 2;
                    per_gpio_toggle_status_led(LED_GREEN);
                }
            }
            break;

        case ACAN_SM_STATE_FAULT:
            // Attempt automatic recovery
            static uint8_t fault_counter = 0;
            if (++fault_counter >= 10)  // Every 1 second
            {
                fault_counter = 0;

                // Check if CAN bus recovered
                if (per_can_is_bus_active())
                {
                    app_sm_set_state_wait();
                }
            }
            break;
    }
}
```

### 4.4 State Transition Diagram

```
                         ┌──────────────────────────────────┐
                         │                                  │
                         ▼                                  │
┌──────────────┐    ┌──────────────┐    ┌──────────────┐   │
│    INIT      │───►│    WAIT      │◄──►│    COMM      │   │
│  (Both LEDs  │    │ (Green blink │    │ (Green blink │   │
│     ON)      │    │    1Hz)      │    │   3.3Hz)     │   │
└──────────────┘    └──────┬───────┘    └──────┬───────┘   │
       │                   │                   │           │
       │                   ▼                   ▼           │
       │            ┌──────────────┐                       │
       └───────────►│    FAULT     │───────────────────────┘
                    │  (Red LED ON)│    (auto-recovery)
                    └──────────────┘
```

---

## 5. Message Queue System

### 5.1 Queue Structure

```c
// Firmware/app/src_m4/utilities/can_msg_queue.h

#define CAN_MSG_QUEUE_SIZE  256  // Power of 2 for efficient modulo

typedef struct {
    uint32_t id;        // CAN arbitration ID
    uint8_t dlc;        // Data length code (0-8)
    uint32_t timestamp; // System tick when received
    uint8_t data[8];    // CAN data payload
} can_msg_t;

typedef struct {
    can_msg_t buffer[CAN_MSG_QUEUE_SIZE];
    volatile uint16_t head;  // Write index
    volatile uint16_t tail;  // Read index
} can_msg_queue_t;
```

### 5.2 Queue Implementation

```c
// Firmware/app/src_m4/utilities/can_msg_queue.c

void can_msg_queue_init(can_msg_queue_t *queue)
{
    queue->head = 0;
    queue->tail = 0;
    memset(queue->buffer, 0, sizeof(queue->buffer));
}

bool can_msg_queue_is_empty(can_msg_queue_t *queue)
{
    return (queue->head == queue->tail);
}

bool can_msg_queue_is_full(can_msg_queue_t *queue)
{
    uint16_t next_head = (queue->head + 1) & (CAN_MSG_QUEUE_SIZE - 1);
    return (next_head == queue->tail);
}

uint16_t can_msg_queue_count(can_msg_queue_t *queue)
{
    if (queue->head >= queue->tail)
        return queue->head - queue->tail;
    else
        return CAN_MSG_QUEUE_SIZE - queue->tail + queue->head;
}

bool can_msg_queue_push(can_msg_queue_t *queue, can_msg_t *msg)
{
    if (can_msg_queue_is_full(queue))
    {
        // Queue full, drop oldest message (overwrite tail)
        queue->tail = (queue->tail + 1) & (CAN_MSG_QUEUE_SIZE - 1);
    }

    // Copy message to queue
    memcpy(&queue->buffer[queue->head], msg, sizeof(can_msg_t));

    // Advance head
    queue->head = (queue->head + 1) & (CAN_MSG_QUEUE_SIZE - 1);

    return true;
}

bool can_msg_queue_pop(can_msg_queue_t *queue, can_msg_t *msg)
{
    if (can_msg_queue_is_empty(queue))
        return false;

    // Copy message from queue
    memcpy(msg, &queue->buffer[queue->tail], sizeof(can_msg_t));

    // Advance tail
    queue->tail = (queue->tail + 1) & (CAN_MSG_QUEUE_SIZE - 1);

    return true;
}

bool can_msg_queue_peek(can_msg_queue_t *queue, can_msg_t *msg)
{
    if (can_msg_queue_is_empty(queue))
        return false;

    memcpy(msg, &queue->buffer[queue->tail], sizeof(can_msg_t));
    return true;  // Don't advance tail
}
```

### 5.3 Queue Usage Pattern

```
CAN Bus                           USB/UART
   │                                  │
   ▼                                  ▼
┌─────────┐                    ┌─────────────┐
│ CAN RX  │──────────────────► │ UART TX     │
│ ISR     │    can_rx_queue    │ (main loop) │
└─────────┘                    └─────────────┘

┌─────────────┐                    ┌─────────┐
│ UART RX     │──────────────────► │ CAN TX  │
│ (DMA)       │   uart_rx_queue    │ (main   │
└─────────────┘                    │  loop)  │
                                   └─────────┘
```

---

## 6. Host Utilities Analysis

### 6.1 ACAN Server (acan_server.py)

The server bridges serial (USB-UART) to UDP for client applications:

```python
# Utilities/universal/acan_server.py

import socket
import serial
import threading
import struct

# Configuration
UDP_PORT = 12000
SERIAL_BAUDRATE = 1000000
BUFFER_SIZE = 1024

class ACANServer:
    def __init__(self, serial_port):
        # Initialize serial connection
        self.serial = serial.Serial(
            port=serial_port,
            baudrate=SERIAL_BAUDRATE,
            bytesize=8,
            parity='N',
            stopbits=1,
            timeout=0.1
        )

        # Initialize UDP socket
        self.udp_socket = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self.udp_socket.bind(('127.0.0.1', UDP_PORT))

        # Client tracking
        self.clients = set()

    def start(self):
        # Start receiver threads
        serial_thread = threading.Thread(target=self.serial_rx_loop)
        udp_thread = threading.Thread(target=self.udp_rx_loop)

        serial_thread.daemon = True
        udp_thread.daemon = True

        serial_thread.start()
        udp_thread.start()

    def serial_rx_loop(self):
        """Read from serial, broadcast to UDP clients"""
        while True:
            data = self.serial.read(19)  # Frame size
            if len(data) == 19:
                # Broadcast to all registered clients
                for client in self.clients:
                    self.udp_socket.sendto(data, client)

    def udp_rx_loop(self):
        """Read from UDP clients, forward to serial"""
        while True:
            data, addr = self.udp_socket.recvfrom(BUFFER_SIZE)

            # Register client
            self.clients.add(addr)

            # Forward to serial
            if len(data) == 19:
                self.serial.write(data)
```

### 6.2 Message Sender (acan_send.py)

```python
# Utilities/universal/acan_send.py

import socket
import struct
import sys
import time

UDP_SERVER = ('127.0.0.1', 12000)

def create_frame(can_id, data_bytes):
    """Create a 19-byte ACAN frame"""
    frame = bytearray(19)

    # Start marker
    frame[0] = 0xAA

    # Timestamp (current time in ms, truncated to 32-bit)
    timestamp = int(time.time() * 1000) & 0xFFFFFFFF
    struct.pack_into('<I', frame, 1, timestamp)

    # DLC
    dlc = len(data_bytes)
    if dlc > 8:
        dlc = 8
    frame[5] = dlc

    # CAN ID
    struct.pack_into('<I', frame, 6, can_id)

    # Data (padded to 8 bytes)
    for i, b in enumerate(data_bytes[:8]):
        frame[10 + i] = b

    # End marker
    frame[18] = 0xBB

    return frame

def send_message(can_id, data):
    """Send a CAN message via ACAN server"""
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    frame = create_frame(can_id, data)
    sock.sendto(frame, UDP_SERVER)
    sock.close()
    print(f"Sent: ID=0x{can_id:08X} Data={data.hex()}")

# Usage: python acan_send.py 0x19C 01 02 03 04 05 06
if __name__ == '__main__':
    can_id = int(sys.argv[1], 16)
    data = bytes([int(x, 16) for x in sys.argv[2:]])
    send_message(can_id, data)
```

### 6.3 Message Receiver (acan_recv.py)

```python
# Utilities/universal/acan_recv.py

import socket
import struct

UDP_PORT = 12000

def parse_frame(data):
    """Parse a 19-byte ACAN frame"""
    if len(data) != 19:
        return None
    if data[0] != 0xAA or data[18] != 0xBB:
        return None

    timestamp = struct.unpack_from('<I', data, 1)[0]
    dlc = data[5]
    can_id = struct.unpack_from('<I', data, 6)[0]
    payload = data[10:10+dlc]

    return {
        'timestamp': timestamp,
        'id': can_id,
        'dlc': dlc,
        'data': payload
    }

def receive_messages(filter_id=None):
    """Receive and display CAN messages"""
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.bind(('127.0.0.1', UDP_PORT))

    # Send dummy packet to register with server
    sock.sendto(b'', ('127.0.0.1', UDP_PORT))

    print("Listening for CAN messages...")
    while True:
        data, addr = sock.recvfrom(1024)
        msg = parse_frame(data)

        if msg:
            if filter_id is None or msg['id'] == filter_id:
                print(f"[{msg['timestamp']:08X}] "
                      f"ID: 0x{msg['id']:08X} "
                      f"DLC: {msg['dlc']} "
                      f"Data: {msg['data'].hex()}")

if __name__ == '__main__':
    receive_messages()
```

### 6.4 DBC Decoder (acan_decode.py)

```python
# Utilities/universal/acan_decode.py

import socket
import struct
import cantools  # DBC parser library

def decode_with_dbc(dbc_file, filter_id=None):
    """Decode CAN messages using DBC file"""

    # Load DBC database
    db = cantools.database.load_file(dbc_file)

    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.bind(('127.0.0.1', 12001))  # Different port for decoder
    sock.sendto(b'', ('127.0.0.1', 12000))  # Register with server

    print(f"Decoding with {dbc_file}...")

    while True:
        data, addr = sock.recvfrom(1024)
        msg = parse_frame(data)

        if msg:
            try:
                # Find message definition in DBC
                dbc_msg = db.get_message_by_frame_id(msg['id'])

                # Decode signals
                decoded = dbc_msg.decode(msg['data'])

                print(f"[{msg['timestamp']:08X}] {dbc_msg.name}:")
                for signal_name, value in decoded.items():
                    print(f"  {signal_name}: {value}")

            except KeyError:
                # Message not in DBC
                print(f"[{msg['timestamp']:08X}] Unknown ID: 0x{msg['id']:08X}")
```

### 6.5 Linux SocketCAN Bridge (uart_to_can.py)

```python
# Utilities/linux/uart_to_can.py

import serial
import can
import struct
import threading

SERIAL_PORT = '/dev/ttyUSB0'
CAN_INTERFACE = 'vcan0'

class UARTtoCANBridge:
    def __init__(self):
        # Serial port
        self.serial = serial.Serial(
            port=SERIAL_PORT,
            baudrate=1000000,
            timeout=0.1
        )

        # SocketCAN interface
        self.can_bus = can.interface.Bus(
            channel=CAN_INTERFACE,
            bustype='socketcan'
        )

    def uart_to_can(self):
        """Read UART frames, send to CAN"""
        while True:
            frame = self.serial.read(19)
            if len(frame) == 19 and frame[0] == 0xAA and frame[18] == 0xBB:
                can_id = struct.unpack_from('<I', frame, 6)[0]
                dlc = frame[5]
                data = frame[10:10+dlc]

                msg = can.Message(
                    arbitration_id=can_id,
                    is_extended_id=True,
                    data=data
                )
                self.can_bus.send(msg)

    def can_to_uart(self):
        """Read CAN messages, send to UART"""
        while True:
            msg = self.can_bus.recv(timeout=0.1)
            if msg:
                frame = bytearray(19)
                frame[0] = 0xAA
                struct.pack_into('<I', frame, 1, 0)  # Timestamp
                frame[5] = msg.dlc
                struct.pack_into('<I', frame, 6, msg.arbitration_id)
                for i, b in enumerate(msg.data):
                    frame[10 + i] = b
                frame[18] = 0xBB

                self.serial.write(frame)

    def start(self):
        threading.Thread(target=self.uart_to_can, daemon=True).start()
        threading.Thread(target=self.can_to_uart, daemon=True).start()
```

---

## 7. Build System

### 7.1 CMake Structure

```cmake
# Firmware/CMakeLists.txt

cmake_minimum_required(VERSION 3.16)

project(ACAN_APP C ASM)

# Include ASDK build system
add_subdirectory(asdk)

# Include application configuration
include(app/config/app_config.cmake)

# Set version from file
file(READ version/version.txt VERSION_STRING)
string(STRIP "${VERSION_STRING}" VERSION_STRING)

# Configure targets
if(TARGET_CORE STREQUAL "m4")
    include(app/config/app_m4_config.cmake)
elseif(TARGET_CORE STREQUAL "m0plus")
    include(app/config/app_m0plus_config.cmake)
endif()

# Build executable
add_executable(${PROJECT_NAME}
    ${APP_SOURCES}
)

target_include_directories(${PROJECT_NAME} PRIVATE
    ${APP_INCLUDES}
)

target_link_libraries(${PROJECT_NAME}
    asdk
)

# Generate output formats
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O srec $<TARGET_FILE:${PROJECT_NAME}>
            ${PROJECT_NAME}_${VERSION_STRING}.srec
    COMMAND ${CMAKE_OBJCOPY} -O ihex $<TARGET_FILE:${PROJECT_NAME}>
            ${PROJECT_NAME}.hex
)
```

### 7.2 Build Script (build.py)

```python
#!/usr/bin/env python3
# Firmware/build.py

import subprocess
import argparse
import os

BUILD_DIR = 'build'

def build(config='debug', core='m4', clean=False):
    """Build the ACAN firmware"""

    build_path = os.path.join(BUILD_DIR, config)

    if clean and os.path.exists(build_path):
        import shutil
        shutil.rmtree(build_path)

    os.makedirs(build_path, exist_ok=True)

    # Configure
    cmake_args = [
        'cmake',
        '-G', 'Ninja',
        f'-DCMAKE_BUILD_TYPE={config}',
        f'-DTARGET_CORE={core}',
        '-DCMAKE_TOOLCHAIN_FILE=asdk/toolchain/arm-none-eabi.cmake',
        '../..'
    ]

    subprocess.run(cmake_args, cwd=build_path, check=True)

    # Build
    subprocess.run(['ninja'], cwd=build_path, check=True)

if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--config', choices=['debug', 'release'], default='debug')
    parser.add_argument('--core', choices=['m4', 'm0plus'], default='m4')
    parser.add_argument('--clean', action='store_true')
    args = parser.parse_args()

    build(args.config, args.core, args.clean)
```

### 7.3 Build Commands

```bash
# Debug build for M4 core
python3 build.py --config debug --core m4

# Release build
python3 build.py --config release --core m4

# Clean and rebuild
python3 build.py --clean --config debug --core m4

# Build artifacts
ls build/debug/
# ACAN_APP_6.2.0.0.srec  (for JTAG flashing)
# ACAN_APP.hex           (Intel HEX format)
# ACAN_APP.elf           (ELF executable)
```

---

## 8. Data Flow Analysis

### 8.1 CAN to Host Flow

```
┌─────────────────────────────────────────────────────────────────┐
│                         FIRMWARE                                 │
├─────────────────────────────────────────────────────────────────┤
│                                                                 │
│  CAN Bus ──► MCAN RX ──► ISR Callback ──► can_rx_queue         │
│              (HW)        (Interrupt)       (FIFO Buffer)        │
│                                                                 │
│                                            │                    │
│                                            ▼                    │
│                                                                 │
│  per_uart_send_iteration() ◄── main loop polling               │
│              │                                                  │
│              ▼                                                  │
│  Build Frame ──► UART TX ──► USB-UART Bridge                   │
│  (19 bytes)      (1Mbaud)                                       │
│                                                                 │
└─────────────────────────────────────────────────────────────────┘
                              │
                              ▼
┌─────────────────────────────────────────────────────────────────┐
│                         HOST SOFTWARE                           │
├─────────────────────────────────────────────────────────────────┤
│                                                                 │
│  USB Serial ──► acan_server.py ──► UDP Broadcast               │
│  (/dev/ttyUSB0)  (Bridge)          (port 12000)                │
│                                                                 │
│                                      │                          │
│                                      ▼                          │
│                         ┌────────────┬────────────┐            │
│                         │            │            │            │
│                         ▼            ▼            ▼            │
│                   acan_recv.py  acan_decode.py  Custom App     │
│                   (Display)     (DBC decode)    (Your code)    │
│                                                                 │
└─────────────────────────────────────────────────────────────────┘
```

### 8.2 Host to CAN Flow

```
┌─────────────────────────────────────────────────────────────────┐
│                         HOST SOFTWARE                           │
├─────────────────────────────────────────────────────────────────┤
│                                                                 │
│  acan_send.py ──► UDP packet ──► acan_server.py                │
│  (Build frame)    (19 bytes)     (Forward)                     │
│                                                                 │
│                                      │                          │
│                                      ▼                          │
│                                  USB Serial                     │
│                                  (1Mbaud)                       │
│                                                                 │
└─────────────────────────────────────────────────────────────────┘
                              │
                              ▼
┌─────────────────────────────────────────────────────────────────┐
│                         FIRMWARE                                 │
├─────────────────────────────────────────────────────────────────┤
│                                                                 │
│  USB-UART Bridge ──► UART RX ──► DMA Buffer                    │
│                      (SCB0)       (19 bytes)                    │
│                                                                 │
│                                      │                          │
│                                      ▼                          │
│                                                                 │
│  per_uart_parse_frame() ◄── main loop polling                  │
│              │                                                  │
│              ▼                                                  │
│  Validate Frame ──► uart_rx_queue ──► per_can_iteration()      │
│  (STX/ETX check)    (FIFO Buffer)      (main loop)             │
│                                            │                    │
│                                            ▼                    │
│                                        MCAN TX ──► CAN Bus     │
│                                        (HW)                     │
│                                                                 │
└─────────────────────────────────────────────────────────────────┘
```

### 8.3 Timing Analysis

| Stage | Latency | Notes |
|-------|---------|-------|
| CAN RX → ISR | ~1 µs | Hardware interrupt |
| ISR → Queue | ~5 µs | Memory copy |
| Queue → UART TX | ≤1 ms | Main loop iteration |
| UART TX (19 bytes @ 1Mbps) | ~190 µs | Serial transmission |
| USB Transfer | ~1 ms | USB poll interval |
| **Total CAN→Host** | **~2-3 ms** | Typical latency |

---

## Summary

This deep dive covered:

1. **Repository structure** - Clear separation of firmware, utilities, and hardware
2. **Firmware architecture** - Main loop, scheduler, state machine
3. **Peripheral drivers** - CAN, UART, GPIO, Timer, Watchdog
4. **Message queuing** - Lock-free FIFO for inter-task communication
5. **Host utilities** - Python server and client applications
6. **Build system** - CMake-based cross-compilation

**Key Takeaways:**
- The design prioritizes low latency through polling-based main loop
- Interrupt handlers are minimal - just queue messages
- State machine provides visual feedback and fault recovery
- Frame protocol is simple but effective (19-byte fixed format)

---

**Next:** [02 - CAN Fundamentals Review](./02-can-fundamentals-review.md)
