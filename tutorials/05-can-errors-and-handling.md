# Tutorial 05: CAN Errors and Error Handling

## Overview

This tutorial provides a comprehensive guide to CAN bus errors, their causes, detection methods, and handling strategies. Understanding errors is crucial for building reliable CAN analyzers and debugging communication issues.

**Time Required:** 2 hours
**Difficulty:** Intermediate to Advanced
**Prerequisites:** CAN protocol understanding, basic electronics

---

## Table of Contents

1. [CAN Error Classification](#1-can-error-classification)
2. [Error Detection Mechanisms](#2-error-detection-mechanisms)
3. [Error States and Counters](#3-error-states-and-counters)
4. [Physical Layer Errors](#4-physical-layer-errors)
5. [Protocol Layer Errors](#5-protocol-layer-errors)
6. [Error Frame Analysis](#6-error-frame-analysis)
7. [Debugging Strategies](#7-debugging-strategies)
8. [Implementing Error Handling](#8-implementing-error-handling)

---

## 1. CAN Error Classification

### 1.1 Error Taxonomy

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                         CAN Error Classification                             │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                             │
│  Physical Layer Errors                Protocol Layer Errors                 │
│  ┌─────────────────────────┐          ┌─────────────────────────┐          │
│  │ • Termination issues    │          │ • Bit Error             │          │
│  │ • Cable faults          │          │ • Stuff Error           │          │
│  │ • EMI/noise             │          │ • CRC Error             │          │
│  │ • Ground loops          │          │ • Form Error            │          │
│  │ • Transceiver failure   │          │ • ACK Error             │          │
│  │ • Power supply issues   │          │                         │          │
│  │ • Impedance mismatch    │          │                         │          │
│  └─────────────────────────┘          └─────────────────────────┘          │
│           │                                     │                           │
│           └──────────────┬──────────────────────┘                           │
│                          │                                                  │
│                          ▼                                                  │
│              ┌─────────────────────────┐                                   │
│              │    CAN Controller       │                                   │
│              │    Error Handling       │                                   │
│              │                         │                                   │
│              │  • Error counters       │                                   │
│              │  • Error state machine  │                                   │
│              │  • Error frames         │                                   │
│              │  • Bus-off recovery     │                                   │
│              └─────────────────────────┘                                   │
│                          │                                                  │
│                          ▼                                                  │
│  Application Layer Effects                                                 │
│  ┌─────────────────────────────────────────────────────────────────────┐   │
│  │ • Message retransmission                                            │   │
│  │ • Communication timeout                                             │   │
│  │ • Data loss/corruption                                              │   │
│  │ • System malfunction                                                │   │
│  └─────────────────────────────────────────────────────────────────────┘   │
│                                                                             │
└─────────────────────────────────────────────────────────────────────────────┘
```

### 1.2 Error Severity Levels

| Level | Type | Symptoms | Impact |
|-------|------|----------|--------|
| **Minor** | Occasional bit errors | Sporadic retransmissions | Negligible |
| **Moderate** | Frequent errors | Error warning state | Reduced throughput |
| **Severe** | Persistent errors | Error passive state | Significant delay |
| **Critical** | Bus-off | Complete communication loss | System failure |

---

## 2. Error Detection Mechanisms

### 2.1 Bit Error Detection

The transmitter monitors the bus and compares transmitted bits to received bits:

```
Transmitter:    1  0  1  1  0  1  0  0
Bus (monitored): 1  0  1  0  0  1  0  0
                          ↑
                    Bit Error Detected!
                    (Sent 1, received 0)

Exception: During arbitration field, recessive→dominant is NOT an error
           (arbitration lost, not an error condition)
```

**Implementation in CAN Controller:**
```c
// Pseudo-code for bit error detection
void bit_monitor_callback(uint8_t tx_bit, uint8_t rx_bit)
{
    if (tx_state == ARBITRATION) {
        // During arbitration, only dominant→recessive is error
        if (tx_bit == DOMINANT && rx_bit == RECESSIVE) {
            signal_bit_error();
        }
    } else if (tx_state == DATA_PHASE) {
        // During data phase, any mismatch is error
        if (tx_bit != rx_bit) {
            signal_bit_error();
        }
    }
}
```

### 2.2 Stuff Error Detection

After 5 consecutive identical bits, a stuff bit of opposite polarity is expected:

```
Valid Stuffing:
  1 1 1 1 1 [0] 1 1 1 0 0 0 0 0 [1] 0
          ↑                    ↑
      Stuff bit             Stuff bit

Stuff Error:
  1 1 1 1 1 1 ...  ← 6 consecutive bits = STUFF ERROR!
```

**Detection Logic:**
```c
// Stuff error detection state machine
typedef struct {
    uint8_t last_bit;
    uint8_t consecutive_count;
    bool stuffing_enabled;
} stuff_detector_t;

void detect_stuff_error(stuff_detector_t* det, uint8_t bit)
{
    if (!det->stuffing_enabled) return;

    if (bit == det->last_bit) {
        det->consecutive_count++;
        if (det->consecutive_count >= 6) {
            signal_stuff_error();
            det->consecutive_count = 0;
        }
    } else {
        if (det->consecutive_count == 5) {
            // This was expected stuff bit - OK
        }
        det->consecutive_count = 1;
        det->last_bit = bit;
    }
}
```

### 2.3 CRC Error Detection

CAN uses CRC-15 polynomial for error detection:

```
Polynomial: x^15 + x^14 + x^10 + x^8 + x^7 + x^4 + x^3 + 1
            = 0x4599 (binary: 100 0101 1001 1001)

CRC Coverage: SOF + Arbitration + Control + Data
CRC Field:    15 bits transmitted after data

Detection:
  Calculated CRC: 0x3A7B
  Received CRC:   0x3A7B → No error
  Received CRC:   0x3A7C → CRC ERROR!
```

**CRC-15 Implementation:**
```c
uint16_t can_crc15(uint8_t* data, size_t bit_count)
{
    uint16_t crc = 0;
    const uint16_t poly = 0x4599;

    for (size_t i = 0; i < bit_count; i++) {
        uint8_t bit = (data[i / 8] >> (7 - (i % 8))) & 1;
        uint8_t crc_msb = (crc >> 14) & 1;

        crc <<= 1;

        if (bit ^ crc_msb) {
            crc ^= poly;
        }

        crc &= 0x7FFF;  // Keep 15 bits
    }

    return crc;
}

bool verify_crc(can_frame_t* frame)
{
    uint16_t calc_crc = can_crc15(frame->stuffed_bits, frame->bit_count);
    return (calc_crc == frame->received_crc);
}
```

### 2.4 Form Error Detection

Certain bit positions must have fixed values:

```
Fixed Format Fields:
┌─────────────────────────────────────────────────────────────────────────────┐
│  Field           │ Required Value │ Position                               │
├──────────────────┼────────────────┼────────────────────────────────────────┤
│  CRC Delimiter   │ RECESSIVE (1)  │ After CRC field                        │
│  ACK Delimiter   │ RECESSIVE (1)  │ After ACK slot                         │
│  EOF             │ RECESSIVE (7)  │ 7 bits after ACK delimiter             │
│  Intermission    │ RECESSIVE (3)  │ 3 bits after EOF (between frames)      │
│  Reserved bits   │ DOMINANT (0)   │ In control field                       │
└─────────────────────────────────────────────────────────────────────────────┘

Form Error Examples:
  CRC DEL = 0 (dominant)  → FORM ERROR
  EOF = 1110111           → FORM ERROR (bit 4 is dominant)
```

### 2.5 ACK Error Detection

The transmitter checks for acknowledgment from at least one receiver:

```
Transmitter sends:       ... CRC [1] ACK_SLOT [1] ACK_DEL [1] EOF ...
                                      ↑ Recessive
Expected from receivers:              [0] Dominant

ACK Error: ACK slot remains recessive (no receiver acknowledged)

Possible Causes:
  • No receivers on bus
  • All receivers filtered the message
  • Receivers detected errors
  • Timing/baudrate mismatch
```

---

## 3. Error States and Counters

### 3.1 Error Counter Rules

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                     Error Counter Increment/Decrement Rules                  │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                             │
│  TEC (Transmit Error Counter):                                              │
│  ┌─────────────────────────────────────────────────────────────────────┐   │
│  │ Condition                                          │ Change         │   │
│  ├────────────────────────────────────────────────────┼────────────────┤   │
│  │ Successful transmission                            │ TEC -= 1       │   │
│  │ Transmit error                                     │ TEC += 8       │   │
│  │ ACK error in error-active state                    │ TEC += 8       │   │
│  │ Error during arbitration (lost arbitration)        │ No change      │   │
│  │ Stuff error in arbitration field by transmitter    │ TEC += 8       │   │
│  └────────────────────────────────────────────────────┴────────────────┘   │
│                                                                             │
│  REC (Receive Error Counter):                                               │
│  ┌─────────────────────────────────────────────────────────────────────┐   │
│  │ Condition                                          │ Change         │   │
│  ├────────────────────────────────────────────────────┼────────────────┤   │
│  │ Successful reception                               │ REC -= 1       │   │
│  │ Receive error                                      │ REC += 1       │   │
│  │ Receive error while error-passive                  │ REC += 1       │   │
│  │ Dominant bit during passive error flag             │ REC += 8       │   │
│  │ BIT ERROR after sending error flag                 │ REC += 8       │   │
│  │ REC > 127 and successful reception                 │ REC = 127      │   │
│  └────────────────────────────────────────────────────┴────────────────┘   │
│                                                                             │
└─────────────────────────────────────────────────────────────────────────────┘
```

### 3.2 Error State Machine

```
                              System Reset
                                   │
                                   ▼
    ┌──────────────────────────────────────────────────────────────────────┐
    │                         ERROR ACTIVE                                 │
    │  • TEC < 128 AND REC < 128                                          │
    │  • Full bus participation                                           │
    │  • Transmits ACTIVE error flag (6 dominant bits)                    │
    │  • Can corrupt other nodes' messages to signal error                │
    └────────────────────────────┬─────────────────────────────────────────┘
                                 │
                                 │ TEC ≥ 128 OR REC ≥ 128
                                 │
                                 ▼
    ┌──────────────────────────────────────────────────────────────────────┐
    │                         ERROR PASSIVE                                │
    │  • TEC ≥ 128 OR REC ≥ 128                                           │
    │  • Still participates in bus communication                          │
    │  • Transmits PASSIVE error flag (6 recessive bits)                  │
    │  • Must wait 8 additional bits after TX before next TX              │
    │  • Cannot disrupt other transmissions                               │
    └────────────────────────────┬─────────────────────────────────────────┘
                                 │                           ▲
                                 │ TEC ≥ 256                 │
                                 ▼                           │
    ┌──────────────────────────────────────────────────────────────────────┐
    │                            BUS OFF                                   │
    │  • TEC ≥ 256                                                        │
    │  • Cannot transmit or receive                                       │
    │  • Monitors bus only                                                │
    │  • Recovery: 128 × 11 recessive bits (128 bus idle sequences)       │
    │  • After recovery: TEC = 0, REC = 0 → ERROR ACTIVE                  │
    └──────────────────────────────────────────────────────────────────────┘
```

### 3.3 Reading Error Counters

**With PCAN:**
```c
void read_error_counters(TPCANHandle channel)
{
    DWORD status;
    char text[256];

    // Get current status
    status = CAN_GetStatus(channel);

    printf("Error Status:\n");

    if (status == PCAN_ERROR_OK) {
        printf("  State: Error Active (healthy)\n");
    }
    else {
        if (status & PCAN_ERROR_BUSLIGHT)
            printf("  State: Error Warning (TEC or REC > 96)\n");
        if (status & PCAN_ERROR_BUSHEAVY)
            printf("  State: Error Passive (TEC or REC >= 128)\n");
        if (status & PCAN_ERROR_BUSOFF)
            printf("  State: BUS OFF (TEC >= 256)\n");
    }

    // Note: Direct counter access varies by hardware
    // PCAN provides status flags, not raw counters
}
```

**With Firmware (ACAN):**
```c
// In firmware, access CAN controller registers directly
typedef struct {
    uint8_t tec;       // Transmit Error Counter
    uint8_t rec;       // Receive Error Counter
    uint8_t status;    // Error state flags
} can_error_state_t;

can_error_state_t get_can_error_state(void)
{
    can_error_state_t state;

    // Read from CAN controller registers (MCU specific)
    state.tec = CAN_REGS->TEC;
    state.rec = CAN_REGS->REC;
    state.status = CAN_REGS->ESR;

    return state;
}

void report_error_state(can_error_state_t* state)
{
    printf("TEC: %d, REC: %d\n", state->tec, state->rec);

    if (state->tec >= 256)
        printf("State: BUS OFF\n");
    else if (state->tec >= 128 || state->rec >= 128)
        printf("State: ERROR PASSIVE\n");
    else if (state->tec >= 96 || state->rec >= 96)
        printf("State: ERROR WARNING\n");
    else
        printf("State: ERROR ACTIVE\n");
}
```

---

## 4. Physical Layer Errors

### 4.1 Termination Issues

```
Proper Termination (120Ω each end):
═══════╤═══════════════════════════════════════╤═══════
      120Ω                                    120Ω
       │                                        │
       ├──[Node 1]──[Node 2]──[Node 3]──────────┤
       │                                        │
═══════╧═══════════════════════════════════════╧═══════
      Total: 60Ω between CAN_H and CAN_L


Common Issues:
┌───────────────────────────────────────────────────────────────────────────┐
│ Problem          │ Symptom              │ Diagnosis                      │
├──────────────────┼──────────────────────┼────────────────────────────────┤
│ No termination   │ No communication     │ Measure >1kΩ between H/L      │
│ Single term.     │ Intermittent errors  │ Measure ~120Ω                  │
│ Wrong value      │ High error rate      │ Check against 120Ω spec       │
│ Stub too long    │ Reflections/errors   │ Keep stubs <30cm              │
└──────────────────┴──────────────────────┴────────────────────────────────┘
```

**Diagnostic Procedure:**
```
1. Disconnect all nodes
2. Measure resistance between CAN_H and CAN_L
   - Should read 60Ω (two 120Ω in parallel)
   - >120Ω: Missing or disconnected terminator
   - <60Ω: Extra termination or short

3. Check each terminator individually
   - Disconnect one end: should read 120Ω
   - Disconnect other end: should also read 120Ω

4. Check for shorts
   - CAN_H to GND: should be open (>1MΩ)
   - CAN_L to GND: should be open (>1MΩ)
```

### 4.2 Signal Integrity Issues

**Oscilloscope Analysis:**
```
Good Signal (500 kbps):
    V
  5.0│     ╭──────╮
    │     │      │           CAN_H
  4.0│─────╯      ╰───────────────
    │
  3.0│
  2.5│═════════════════════════════ (idle)
  2.0│
    │
  1.0│─────╮      ╭───────────────
    │     │      │           CAN_L
  0.5│     ╰──────╯
    └────────────────────────────► t
           ◄─2µs─►

Bad Signal (Ringing):
    V
  5.5│  ∼∼╭──∼∼──╮
    │   ╱│      │╲           Overshoot/ringing
  4.0│──╱ │      │ ╲──────────────
    │
  3.0│
  2.5│════════════════════════════
    │
  0.5│  ∼∼╰──∼∼──╯            Undershoot
    └────────────────────────────► t
```

**Common Signal Issues:**
| Issue | Cause | Solution |
|-------|-------|----------|
| Ringing | Missing termination | Add proper termination |
| Overshoot | Impedance mismatch | Check cable/connectors |
| Slow edges | High capacitance | Reduce stub length |
| Ground shift | Ground loop | Use isolated transceiver |
| Noise | EMI | Shield cables, add filtering |

### 4.3 EMI and Noise

```
EMI Sources in CAN Systems:
┌─────────────────────────────────────────────────────────────────────────────┐
│                                                                             │
│  Common Sources:              Coupling Mechanisms:                          │
│  • Motor drives               • Capacitive (electric field)                │
│  • Switch-mode PSU            • Inductive (magnetic field)                 │
│  • Relay coils                • Conductive (shared ground)                 │
│  • Ignition systems           • Radiated (EMI)                             │
│  • ESD events                                                              │
│                                                                             │
│  Mitigation Strategies:                                                     │
│  ┌─────────────────────────────────────────────────────────────────────┐   │
│  │ 1. Twisted pair cable (CAN_H + CAN_L twisted together)             │   │
│  │ 2. Shielded cable with shield connected to GND at ONE end          │   │
│  │ 3. Common mode choke on CAN lines                                  │   │
│  │ 4. ESD protection diodes (TVS)                                     │   │
│  │ 5. RC filter on transceiver inputs                                 │   │
│  │ 6. Proper grounding and star-ground topology                       │   │
│  └─────────────────────────────────────────────────────────────────────┘   │
│                                                                             │
└─────────────────────────────────────────────────────────────────────────────┘
```

**EMI Filter Circuit:**
```
                  Common Mode Choke
                      ╭───╮
  CAN_H ──────────────┤   ├──────────────── CAN_H (to bus)
                      │   │
                      │ ╭─┼─╮
                      │ │ │ │
                      │ ╰─┼─╯
                      │   │
  CAN_L ──────────────┤   ├──────────────── CAN_L (to bus)
                      ╰───╯
                        │
                       ═╧═ Shield (optional)

  TVS Protection:
                    ┌───┐
  CAN_H ────────────┤ ◄─├──┬── to bus
                    └───┘  │
                           │
                    ┌───┐  │
  GND ──────────────┤ ◄─├──┤
                    └───┘  │
                           │
                    ┌───┐  │
  CAN_L ────────────┤ ◄─├──┘
                    └───┘
```

---

## 5. Protocol Layer Errors

### 5.1 Bit Timing Errors

```
Correct Bit Timing:
              Sample Point (87.5%)
                    ↓
  ┌────┬────────────────────────┬──────┐
  │SYNC│    PROP + PHASE1       │PHASE2│
  └────┴────────────────────────┴──────┘
  │◄──────── Bit Time ─────────────────►│

Timing Error - Sample Too Early:
              Sample Point (75%)
                ↓
  ┌────┬─────────────────┬─────────────┐
  │SYNC│  PROP + PHASE1  │   PHASE2    │
  └────┴─────────────────┴─────────────┘
  │◄──────── Bit Time ────────────────►│
       May sample during transition!

Timing Error - Baudrate Mismatch:
  Node A (500 kbps):  │──│──│──│──│──│──│──│──│
  Node B (250 kbps):  │────│────│────│────│────│
                      ↑ Sampling misalignment causes errors
```

**Diagnosing Bit Timing Issues:**
```c
// Calculate bit timing from register values
typedef struct {
    uint32_t clock_hz;     // CAN clock frequency
    uint16_t prescaler;    // Baud rate prescaler
    uint8_t sync_seg;      // Always 1
    uint8_t prop_seg;      // Propagation segment
    uint8_t phase_seg1;    // Phase segment 1
    uint8_t phase_seg2;    // Phase segment 2
    uint8_t sjw;           // Synchronization jump width
} bit_timing_t;

void analyze_bit_timing(bit_timing_t* bt)
{
    uint32_t tq = bt->prescaler;
    uint32_t total_tq = bt->sync_seg + bt->prop_seg +
                        bt->phase_seg1 + bt->phase_seg2;

    uint32_t bitrate = bt->clock_hz / (tq * total_tq);

    float sample_point = (float)(bt->sync_seg + bt->prop_seg +
                                  bt->phase_seg1) / total_tq * 100;

    printf("Calculated bitrate: %u bps\n", bitrate);
    printf("Sample point: %.1f%%\n", sample_point);
    printf("Total TQ: %u\n", total_tq);

    // Recommendations
    if (sample_point < 75 || sample_point > 90) {
        printf("WARNING: Sample point outside 75-90%% range\n");
    }
    if (bt->sjw > bt->phase_seg1 || bt->sjw > bt->phase_seg2) {
        printf("WARNING: SJW exceeds phase segments\n");
    }
}
```

### 5.2 Error Frame Types

```
Active Error Frame (from Error-Active node):
┌────────────────────────────────────────────────────────────────┐
│         Active Error Flag        │    Error Delimiter          │
│  6 DOMINANT bits (can be more    │    8 RECESSIVE bits        │
│  if other nodes also error)      │                             │
└────────────────────────────────────────────────────────────────┘
• Destroys current frame
• Forces all nodes to detect error
• Triggers retransmission by original transmitter


Passive Error Frame (from Error-Passive node):
┌────────────────────────────────────────────────────────────────┐
│        Passive Error Flag        │    Error Delimiter          │
│  6 RECESSIVE bits                │    8 RECESSIVE bits        │
│  (may be overwritten)            │                             │
└────────────────────────────────────────────────────────────────┘
• Does NOT destroy frame (recessive bits)
• Other nodes may not notice
• Limits impact of faulty node
```

### 5.3 Error Analysis Matrix

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                     Error Type Analysis Matrix                               │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                             │
│  Error Type   │ Detected By  │ Common Cause        │ Action               │
│ ──────────────┼──────────────┼─────────────────────┼────────────────────── │
│ Bit Error     │ Transmitter  │ EMI, ground issues  │ Check shielding     │
│               │              │ Termination         │ Verify termination   │
│ ──────────────┼──────────────┼─────────────────────┼────────────────────── │
│ Stuff Error   │ All nodes    │ Bit timing drift    │ Check clock sources  │
│               │              │ EMI corruption      │ Reduce bus speed     │
│ ──────────────┼──────────────┼─────────────────────┼────────────────────── │
│ CRC Error     │ Receivers    │ Data corruption     │ Check signal quality │
│               │              │ EMI                 │ Add filtering        │
│ ──────────────┼──────────────┼─────────────────────┼────────────────────── │
│ Form Error    │ All nodes    │ Severe corruption   │ Check hardware      │
│               │              │ Faulty controller   │ Replace node        │
│ ──────────────┼──────────────┼─────────────────────┼────────────────────── │
│ ACK Error     │ Transmitter  │ No receivers        │ Check connections    │
│               │              │ Filter config       │ Verify filters       │
│               │              │ Baudrate mismatch   │ Check all nodes      │
│                                                                             │
└─────────────────────────────────────────────────────────────────────────────┘
```

---

## 6. Error Frame Analysis

### 6.1 Capturing Error Frames

**With PCAN:**
```c
void enable_error_frame_reception(TPCANHandle channel)
{
    // Enable error frame reception
    DWORD value = PCAN_PARAMETER_ON;
    CAN_SetValue(channel, PCAN_ALLOW_ERROR_FRAMES, &value, sizeof(value));
}

void process_received_frame(TPCANMsg* msg)
{
    if (msg->MSGTYPE & PCAN_MESSAGE_ERRFRAME) {
        // This is an error frame
        analyze_error_frame(msg);
    }
    else if (msg->MSGTYPE & PCAN_MESSAGE_STATUS) {
        // This is a status message
        analyze_status(msg);
    }
    else {
        // Normal CAN message
        process_can_message(msg);
    }
}

void analyze_error_frame(TPCANMsg* msg)
{
    // Error frame data contains error details
    // Format varies by hardware

    uint8_t error_type = msg->DATA[0];
    uint8_t rx_errors = msg->DATA[1];
    uint8_t tx_errors = msg->DATA[2];

    printf("ERROR FRAME:\n");
    printf("  Type: ");

    switch (error_type & 0x07) {
        case 0: printf("Bit Error\n"); break;
        case 1: printf("Form Error\n"); break;
        case 2: printf("Stuff Error\n"); break;
        case 3: printf("Other Error\n"); break;
        case 4: printf("CRC Error\n"); break;
        case 5: printf("ACK Error\n"); break;
        default: printf("Unknown (0x%02X)\n", error_type);
    }

    printf("  RX Error Count: %d\n", rx_errors);
    printf("  TX Error Count: %d\n", tx_errors);
}
```

### 6.2 Error Statistics Collection

```c
typedef struct {
    uint32_t bit_errors;
    uint32_t stuff_errors;
    uint32_t crc_errors;
    uint32_t form_errors;
    uint32_t ack_errors;
    uint32_t total_errors;
    uint32_t bus_off_count;
    uint32_t successful_tx;
    uint32_t successful_rx;
    uint64_t start_time;
} can_error_stats_t;

static can_error_stats_t stats;

void init_error_stats(void)
{
    memset(&stats, 0, sizeof(stats));
    stats.start_time = get_timestamp_ms();
}

void update_error_stats(uint8_t error_type)
{
    stats.total_errors++;

    switch (error_type) {
        case ERROR_BIT:   stats.bit_errors++; break;
        case ERROR_STUFF: stats.stuff_errors++; break;
        case ERROR_CRC:   stats.crc_errors++; break;
        case ERROR_FORM:  stats.form_errors++; break;
        case ERROR_ACK:   stats.ack_errors++; break;
    }
}

void print_error_report(void)
{
    uint64_t elapsed_ms = get_timestamp_ms() - stats.start_time;
    float elapsed_s = elapsed_ms / 1000.0f;

    printf("\n=== CAN Error Report ===\n");
    printf("Duration: %.1f seconds\n\n", elapsed_s);

    printf("Error Counts:\n");
    printf("  Bit Errors:   %u (%.2f/s)\n",
           stats.bit_errors, stats.bit_errors / elapsed_s);
    printf("  Stuff Errors: %u (%.2f/s)\n",
           stats.stuff_errors, stats.stuff_errors / elapsed_s);
    printf("  CRC Errors:   %u (%.2f/s)\n",
           stats.crc_errors, stats.crc_errors / elapsed_s);
    printf("  Form Errors:  %u (%.2f/s)\n",
           stats.form_errors, stats.form_errors / elapsed_s);
    printf("  ACK Errors:   %u (%.2f/s)\n",
           stats.ack_errors, stats.ack_errors / elapsed_s);
    printf("  TOTAL:        %u (%.2f/s)\n",
           stats.total_errors, stats.total_errors / elapsed_s);

    printf("\nBus Off Events: %u\n", stats.bus_off_count);

    printf("\nSuccess Rate:\n");
    uint32_t total_frames = stats.successful_tx + stats.successful_rx + stats.total_errors;
    float success_rate = (total_frames > 0) ?
        (100.0f * (stats.successful_tx + stats.successful_rx) / total_frames) : 0;
    printf("  %.2f%% (%u successful / %u total)\n",
           success_rate, stats.successful_tx + stats.successful_rx, total_frames);
}
```

---

## 7. Debugging Strategies

### 7.1 Systematic Debug Approach

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                    CAN Bus Debugging Flowchart                               │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                             │
│                         ┌──────────────────┐                                │
│                         │  Communication   │                                │
│                         │  Problem?        │                                │
│                         └────────┬─────────┘                                │
│                                  │                                          │
│                                  ▼                                          │
│                    ┌─────────────────────────┐                              │
│                    │ Step 1: Physical Layer  │                              │
│                    │ • Check power supply    │                              │
│                    │ • Measure termination   │                              │
│                    │ • Inspect connections   │                              │
│                    │ • Check cable integrity │                              │
│                    └───────────┬─────────────┘                              │
│                         OK?    │    No                                      │
│                    ┌───────────┴───────────┐                                │
│                    ▼                       ▼                                │
│         ┌─────────────────┐        ┌─────────────────┐                     │
│         │ Step 2: Signal  │        │ Fix Physical    │                     │
│         │ Quality         │        │ Issues          │                     │
│         │ • Oscilloscope  │        └─────────────────┘                     │
│         │ • Check levels  │                                                 │
│         │ • Check timing  │                                                 │
│         └────────┬────────┘                                                 │
│               OK?│    No                                                    │
│         ┌───────┴───────┐                                                   │
│         ▼               ▼                                                   │
│  ┌─────────────┐  ┌─────────────────┐                                      │
│  │ Step 3:     │  │ Fix Signal      │                                      │
│  │ Protocol    │  │ Issues          │                                      │
│  │ • Analyzer  │  │ • EMI filtering │                                      │
│  │ • Error logs│  │ • Termination   │                                      │
│  │ • Counters  │  └─────────────────┘                                      │
│  └─────────────┘                                                            │
│                                                                             │
└─────────────────────────────────────────────────────────────────────────────┘
```

### 7.2 Common Issues and Solutions

| Symptom | Possible Causes | Diagnostic Steps | Solutions |
|---------|----------------|------------------|-----------|
| No communication | Termination missing | Measure bus impedance | Add 120Ω terminators |
| | Wrong baudrate | Compare all nodes | Standardize baudrate |
| | Transceiver fault | Check TXD/RXD signals | Replace transceiver |
| Intermittent errors | EMI interference | Monitor error rate | Add shielding/filtering |
| | Loose connections | Wiggle test | Secure connectors |
| | Clock drift | Compare bit timing | Calibrate oscillators |
| High error rate | Impedance mismatch | TDR measurement | Fix cable/stubs |
| | Long stubs | Check topology | Shorten stubs |
| | Ground potential | Measure ground diff | Use isolated transceivers |
| Bus-off events | Severe noise | Error frame analysis | Major rework needed |
| | Faulty node | Isolate nodes | Replace faulty node |
| | Protocol violation | Capture traffic | Debug offending node |

### 7.3 Debug Tools Setup

```bash
# Linux: Monitor CAN errors with SocketCAN
ip link set can0 up type can bitrate 500000
candump can0,#FFFFFFFF  # Show all including errors

# Count errors over time
candump -e can0 | grep "error" | while read line; do
    echo "$(date '+%H:%M:%S') $line"
done

# CAN statistics
cat /sys/class/net/can0/statistics/*

# Using ACAN with error monitoring
python3 << 'EOF'
import socket
import struct

sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
sock.bind(('127.0.0.1', 12000))

errors = {'bit': 0, 'stuff': 0, 'crc': 0, 'form': 0, 'ack': 0}

while True:
    data, addr = sock.recvfrom(1024)
    if len(data) == 19 and data[0] == 0xAA:
        # Check for error indicator (implementation specific)
        pass  # Process as normal or error frame
EOF
```

---

## 8. Implementing Error Handling

### 8.1 ACAN Error Handling Implementation

```c
// per_can.c - Error handling in ACAN firmware

#define ERROR_LOG_SIZE 64

typedef struct {
    uint32_t timestamp;
    uint8_t error_type;
    uint8_t tec;
    uint8_t rec;
    uint8_t details;
} error_log_entry_t;

static error_log_entry_t error_log[ERROR_LOG_SIZE];
static uint8_t error_log_head = 0;
static uint32_t total_errors = 0;

// Error types
#define ERR_TYPE_BIT    0x01
#define ERR_TYPE_STUFF  0x02
#define ERR_TYPE_CRC    0x03
#define ERR_TYPE_FORM   0x04
#define ERR_TYPE_ACK    0x05
#define ERR_TYPE_BUSOFF 0x06

void can_error_callback(asdk_can_error_t error)
{
    error_log_entry_t entry;
    entry.timestamp = per_timer_get_cur_tick();
    entry.tec = asdk_can_get_tec(CAN_CHANNEL);
    entry.rec = asdk_can_get_rec(CAN_CHANNEL);
    entry.details = error;

    // Classify error type
    switch (error) {
        case ASDK_CAN_ERROR_BIT:
            entry.error_type = ERR_TYPE_BIT;
            break;
        case ASDK_CAN_ERROR_STUFF:
            entry.error_type = ERR_TYPE_STUFF;
            break;
        case ASDK_CAN_ERROR_CRC:
            entry.error_type = ERR_TYPE_CRC;
            break;
        case ASDK_CAN_ERROR_FORM:
            entry.error_type = ERR_TYPE_FORM;
            break;
        case ASDK_CAN_ERROR_ACK:
            entry.error_type = ERR_TYPE_ACK;
            break;
        case ASDK_CAN_ERROR_BUS_OFF:
            entry.error_type = ERR_TYPE_BUSOFF;
            handle_bus_off();
            break;
        default:
            entry.error_type = 0xFF;
    }

    // Add to circular log
    error_log[error_log_head] = entry;
    error_log_head = (error_log_head + 1) % ERROR_LOG_SIZE;
    total_errors++;

    // Update state machine if needed
    if (entry.tec >= 128 || entry.rec >= 128) {
        app_sm_set_state_fault();
    }
}

void handle_bus_off(void)
{
    // Log event
    // ...

    // Attempt automatic recovery
    asdk_can_bus_off_recovery(CAN_CHANNEL);

    // Set fault state
    app_sm_set_state_fault();

    // Schedule recovery check
    // (handled in state machine routine)
}

// Send error log over UART
void send_error_report(void)
{
    uint8_t report[64];

    report[0] = 0xEE;  // Error report marker
    report[1] = error_log_head;
    report[2] = (total_errors >> 0) & 0xFF;
    report[3] = (total_errors >> 8) & 0xFF;
    report[4] = (total_errors >> 16) & 0xFF;
    report[5] = (total_errors >> 24) & 0xFF;

    // Current state
    report[6] = asdk_can_get_tec(CAN_CHANNEL);
    report[7] = asdk_can_get_rec(CAN_CHANNEL);
    report[8] = (asdk_can_get_state(CAN_CHANNEL) >> 0) & 0xFF;

    // Last few errors
    for (int i = 0; i < 8; i++) {
        int idx = (error_log_head - 1 - i + ERROR_LOG_SIZE) % ERROR_LOG_SIZE;
        report[9 + i*4 + 0] = error_log[idx].error_type;
        report[9 + i*4 + 1] = error_log[idx].tec;
        report[9 + i*4 + 2] = error_log[idx].rec;
        report[9 + i*4 + 3] = error_log[idx].details;
    }

    report[41] = 0xEF;  // End marker

    asdk_uart_transmit(UART_CHANNEL, report, 42);
}
```

### 8.2 Host-Side Error Monitoring

```python
#!/usr/bin/env python3
"""
can_error_monitor.py - Monitor and analyze CAN errors
"""

import socket
import struct
import time
from collections import defaultdict
from datetime import datetime

class CANErrorMonitor:
    def __init__(self, host='127.0.0.1', port=12000):
        self.sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self.sock.bind((host, port))
        self.sock.settimeout(1.0)

        self.errors = defaultdict(int)
        self.error_history = []
        self.start_time = time.time()

    def parse_error_report(self, data):
        """Parse error report from ACAN"""
        if len(data) < 42 or data[0] != 0xEE:
            return None

        report = {
            'log_head': data[1],
            'total_errors': struct.unpack('<I', data[2:6])[0],
            'tec': data[6],
            'rec': data[7],
            'state': data[8],
            'recent_errors': []
        }

        for i in range(8):
            offset = 9 + i * 4
            err = {
                'type': data[offset],
                'tec': data[offset + 1],
                'rec': data[offset + 2],
                'details': data[offset + 3]
            }
            if err['type'] != 0:
                report['recent_errors'].append(err)

        return report

    def get_error_name(self, error_type):
        names = {
            0x01: 'BIT',
            0x02: 'STUFF',
            0x03: 'CRC',
            0x04: 'FORM',
            0x05: 'ACK',
            0x06: 'BUS_OFF'
        }
        return names.get(error_type, f'UNKNOWN({error_type:#x})')

    def get_state_name(self, state):
        if state & 0x04:
            return 'BUS_OFF'
        elif state & 0x02:
            return 'ERROR_PASSIVE'
        elif state & 0x01:
            return 'ERROR_WARNING'
        else:
            return 'ERROR_ACTIVE'

    def monitor(self):
        """Main monitoring loop"""
        print("CAN Error Monitor Started")
        print("=" * 60)

        last_report = time.time()

        try:
            while True:
                try:
                    data, addr = self.sock.recvfrom(1024)
                except socket.timeout:
                    continue

                # Check if this is an error report
                if len(data) >= 42 and data[0] == 0xEE:
                    report = self.parse_error_report(data)
                    if report:
                        self.display_report(report)

                # Periodic summary
                if time.time() - last_report > 30:
                    self.print_summary()
                    last_report = time.time()

        except KeyboardInterrupt:
            print("\n\nFinal Summary:")
            self.print_summary()

    def display_report(self, report):
        """Display an error report"""
        timestamp = datetime.now().strftime('%H:%M:%S.%f')[:-3]

        state = self.get_state_name(report['state'])
        print(f"\n[{timestamp}] State: {state} | TEC: {report['tec']} | REC: {report['rec']}")

        if report['recent_errors']:
            print("  Recent Errors:")
            for err in report['recent_errors']:
                err_name = self.get_error_name(err['type'])
                print(f"    - {err_name}: TEC={err['tec']}, REC={err['rec']}")
                self.errors[err_name] += 1

    def print_summary(self):
        """Print error summary"""
        elapsed = time.time() - self.start_time
        print("\n" + "=" * 60)
        print(f"Error Summary (elapsed: {elapsed:.1f}s)")
        print("-" * 40)

        total = sum(self.errors.values())
        for err_type, count in sorted(self.errors.items()):
            rate = count / elapsed if elapsed > 0 else 0
            print(f"  {err_type:12s}: {count:6d} ({rate:.2f}/s)")

        print("-" * 40)
        print(f"  {'TOTAL':12s}: {total:6d} ({total/elapsed:.2f}/s)")
        print("=" * 60)


if __name__ == '__main__':
    monitor = CANErrorMonitor()
    monitor.monitor()
```

---

## Summary

This tutorial covered CAN error handling comprehensively:

1. **Error classification** - Physical vs protocol layer errors
2. **Detection mechanisms** - How each error type is detected
3. **Error states** - Error counters and state transitions
4. **Physical layer issues** - Termination, EMI, signal quality
5. **Protocol errors** - Bit timing, error frames
6. **Error analysis** - Capturing and interpreting errors
7. **Debugging strategies** - Systematic approach to problems
8. **Implementation** - Error handling in firmware and host software

**Key Takeaways:**

- Most CAN errors trace back to physical layer issues
- Error counters provide valuable diagnostic information
- Proper termination solves many problems
- Systematic debugging saves time
- Log and monitor errors for pattern analysis

---

**Next:** [06 - Busmaster Integration](./06-busmaster-integration.md)
