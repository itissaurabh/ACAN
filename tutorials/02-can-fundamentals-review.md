# Tutorial 02: CAN Fundamentals Review

## Overview

This tutorial provides an advanced review of CAN bus concepts specifically relevant to CAN analyzer development. While you likely know CAN basics from your STM32 experience, this tutorial covers nuances essential for building monitoring tools.

**Time Required:** 1 hour
**Difficulty:** Intermediate
**Prerequisites:** Basic CAN knowledge, bit-level understanding

---

## Table of Contents

1. [CAN Protocol Layers](#1-can-protocol-layers)
2. [Frame Formats Deep Dive](#2-frame-formats-deep-dive)
3. [Bit Timing and Synchronization](#3-bit-timing-and-synchronization)
4. [Arbitration Mechanics](#4-arbitration-mechanics)
5. [Error Detection and Handling](#5-error-detection-and-handling)
6. [CAN Controller Architecture](#6-can-controller-architecture)
7. [Physical Layer Considerations](#7-physical-layer-considerations)
8. [CAN FD Extension](#8-can-fd-extension)

---

## 1. CAN Protocol Layers

### 1.1 OSI Model Mapping

CAN maps to the lower layers of the OSI model:

```
┌───────────────────────────────────────────────────────────────┐
│ Application Layer (7)     │ Your application logic           │
├───────────────────────────────────────────────────────────────┤
│ Presentation/Session (6,5)│ Not applicable in CAN           │
├───────────────────────────────────────────────────────────────┤
│ Transport Layer (4)       │ Higher-level protocols           │
│                           │ (CANopen, J1939, ISO-TP)         │
├───────────────────────────────────────────────────────────────┤
│ Network Layer (3)         │ Not typically used               │
├───────────────────────────────────────────────────────────────┤
│ Data Link Layer (2)       │ ┌─────────────────────────────┐ │
│                           │ │ LLC - Logical Link Control  │ │
│                           │ │ • Acceptance filtering      │ │
│                           │ │ • Overload notification     │ │
│                           │ │ • Recovery management       │ │
│                           │ ├─────────────────────────────┤ │
│                           │ │ MAC - Medium Access Control │ │
│                           │ │ • Frame encapsulation       │ │
│                           │ │ • Arbitration               │ │
│                           │ │ • Error detection           │ │
│                           │ │ • Error signaling           │ │
│                           │ │ • Serialization             │ │
│                           │ └─────────────────────────────┘ │
├───────────────────────────────────────────────────────────────┤
│ Physical Layer (1)        │ • Bit encoding (NRZ)             │
│                           │ • Bit timing                     │
│                           │ • Synchronization               │
│                           │ • Transceiver interface         │
└───────────────────────────────────────────────────────────────┘
```

### 1.2 Why This Matters for Analyzers

As a CAN analyzer developer, you need to understand:

| Layer | Analyzer Concern |
|-------|------------------|
| Physical | Signal quality, termination issues |
| MAC | Arbitration conflicts, error detection |
| LLC | Filter configuration, message acceptance |
| Transport | Protocol decoding (DBC, J1939) |
| Application | Signal interpretation, diagnostics |

---

## 2. Frame Formats Deep Dive

### 2.1 Standard CAN Frame (CAN 2.0A)

```
Bit Position (from SOF):
0        1-11      12   13    14-17   18-X      X+1-X+15  X+16-17  X+18-24  X+25-27
┌────┬──────────┬────┬────┬────────┬──────────┬─────────┬────────┬────────┬───────┐
│SOF │   ID     │RTR │IDE │  DLC   │   DATA   │   CRC   │CRC DEL │  ACK   │  EOF  │
│ 1  │  11-bit  │ 1  │ 1  │ 4-bit  │ 0-64 bit │  15-bit │   1    │  2-bit │ 7-bit │
└────┴──────────┴────┴────┴────────┴──────────┴─────────┴────────┴────────┴───────┘
                 │    │
                 │    └── IDE=0 for Standard
                 └────── RTR=0 for Data Frame
```

**Field Details:**

| Field | Bits | Description |
|-------|------|-------------|
| SOF | 1 | Start of Frame (dominant bit, synchronization) |
| Identifier | 11 | Message priority/type (lower = higher priority) |
| RTR | 1 | Remote Transmission Request (0=data, 1=remote) |
| IDE | 1 | Identifier Extension (0=standard, 1=extended) |
| r0 | 1 | Reserved bit (dominant) |
| DLC | 4 | Data Length Code (0-8 bytes) |
| Data | 0-64 | Payload (0-8 bytes × 8 bits) |
| CRC | 15 | Cyclic Redundancy Check |
| CRC DEL | 1 | CRC Delimiter (recessive) |
| ACK | 2 | Acknowledge slot + delimiter |
| EOF | 7 | End of Frame (7 recessive bits) |
| IFS | 3 | Inter-Frame Space (minimum 3 bits) |

### 2.2 Extended CAN Frame (CAN 2.0B)

```
0        1-11      12   13    14-31      32    33   34-37   38-X
┌────┬──────────┬────┬────┬───────────┬─────┬────┬────────┬──────────┬───────────┐
│SOF │ ID[28:18]│SRR │IDE │ ID[17:0]  │ RTR │ r1 │  DLC   │   DATA   │  CRC...   │
│ 1  │  11-bit  │ 1  │ 1  │  18-bit   │  1  │ 1  │ 4-bit  │ 0-64 bit │  ...      │
└────┴──────────┴────┴────┴───────────┴─────┴────┴────────┴──────────┴───────────┘
                 │    │
                 │    └── IDE=1 for Extended
                 └────── SRR=1 (Substitute Remote Request)
```

**29-bit ID Composition:**
```
Full 29-bit ID = (ID[28:18] << 18) | ID[17:0]

Example: ID = 0x18FEEE00
  ID[28:18] = 0x18F = 0b110_0011_1111  (11 bits)
  ID[17:0]  = 0x2EE00 = 0b10_1110_1110_0000_0000  (18 bits)
```

### 2.3 Remote Frame

Used to request data from another node (rarely used in modern systems):

```
┌────┬──────────┬────┬────┬────────┬─────────┬────────┬───────┐
│SOF │   ID     │RTR │IDE │  DLC   │   CRC   │  ACK   │  EOF  │
│ 1  │  11/29   │ 1  │0/1 │ 4-bit  │  15-bit │  2-bit │ 7-bit │
└────┴──────────┴────┴────┴────────┴─────────┴────────┴───────┘
                 │
                 └── RTR=1 (recessive) indicates Remote Frame
                     No DATA field present
```

### 2.4 Error Frame

Generated when any node detects an error:

```
┌──────────────────────────┬─────────────────┐
│    Error Flag            │  Error Delimiter │
│   6-12 dominant bits     │   8 recessive    │
└──────────────────────────┴─────────────────┘

Active Error Flag:  6 dominant bits (error-active node)
Passive Error Flag: 6 recessive bits (error-passive node)
```

### 2.5 Overload Frame

Requests extra delay between frames:

```
┌──────────────────────────┬─────────────────┐
│    Overload Flag         │ Overload Delim   │
│   6 dominant bits        │   8 recessive    │
└──────────────────────────┴─────────────────┘
```

---

## 3. Bit Timing and Synchronization

### 3.1 Bit Time Structure

Each CAN bit is divided into time segments:

```
                    ┌───────────────── Bit Time ─────────────────┐
                    │                                             │
                    ▼                                             ▼
┌──────────┬───────────────────┬────────────────┬────────────────┐
│   SYNC   │    PROP_SEG       │   PHASE_SEG1   │   PHASE_SEG2   │
│  1 TQ    │    1-8 TQ         │    1-8 TQ      │    1-8 TQ      │
└──────────┴───────────────────┴────────────────┴────────────────┘
     │                              │                  │
     │                              │                  │
     │                              ▼                  │
     │                        Sample Point            │
     │                                                │
     └── Synchronization      │◄─── Sample ───►│     │
         edge expected here        Window             │
                                                      │
                              │◄──── SJW ────►│      │
                              (Resync adjustment)
```

**Time Quantum (TQ):**
- Smallest time unit, derived from system clock
- TQ = (BRP + 1) / f_clk
- Where BRP = Baud Rate Prescaler

**Segment Functions:**

| Segment | Purpose | Typical Value |
|---------|---------|---------------|
| SYNC_SEG | Synchronization | Always 1 TQ |
| PROP_SEG | Signal propagation delay compensation | 1-8 TQ |
| PHASE_SEG1 | Before sample point | 1-8 TQ |
| PHASE_SEG2 | After sample point | 1-8 TQ |

### 3.2 Bit Timing Calculation

**Example: 500 kbps at 80 MHz clock**

```
Target: 500 kbps → Bit Time = 2 µs

Clock: 80 MHz → Period = 12.5 ns

Choose TQ = 125 ns (16 TQ per bit)
  BRP = (TQ × f_clk) - 1 = (125ns × 80MHz) - 1 = 9

Bit segments (total = 16 TQ):
  SYNC_SEG = 1 TQ
  PROP_SEG = 7 TQ
  PHASE_SEG1 = 4 TQ
  PHASE_SEG2 = 4 TQ

Sample point = (SYNC + PROP + PHASE1) / Total
             = (1 + 7 + 4) / 16 = 75%

SJW = min(PHASE1, PHASE2, 4) = 4 TQ
```

### 3.3 Sample Point Recommendations

| Application | Sample Point | Reason |
|-------------|--------------|--------|
| High-speed, short bus | 75% | Maximize margin |
| Automotive (ISO 11898) | 80% | Standard recommendation |
| Industrial, long bus | 87.5% | Compensate for propagation |
| Harsh EMC environment | 75-80% | Balance robustness |

**ACAN Configuration:**
```c
// 87.5% sample point for industrial applications
#define CAN_PROP_SEG    29
#define CAN_PHASE_SEG1  5
#define CAN_PHASE_SEG2  5
// Sample point = (1 + 29 + 5) / (1 + 29 + 5 + 5) = 35/40 = 87.5%
```

### 3.4 Synchronization Mechanisms

**Hard Synchronization:**
- Occurs only at SOF (Start of Frame)
- Resets bit timing to beginning of SYNC_SEG

**Resynchronization:**
- Occurs during frame transmission
- Adjusts phase segments by up to SJW
- Only on recessive-to-dominant edges

```
Phase error too early:                Phase error too late:
     Expected                              Expected
        ↓                                     ↓
────────┼────────                     ────────┼────────
        │   ↑                              ↑   │
        │   Actual edge                Actual │
        │   (early)                    edge   │
        │                              (late) │
        │                                     │
    Shorten PHASE_SEG1                Lengthen PHASE_SEG1
    by up to SJW                      by up to SJW
```

---

## 4. Arbitration Mechanics

### 4.1 Non-Destructive Arbitration

CAN uses CSMA/CD with non-destructive bitwise arbitration:

```
Time →
          SOF   ID10  ID9   ID8   ID7   ID6   ID5   ID4   ID3   ID2   ID1   ID0
Node A:    D     0     1     0     0     0     0     1     0     0     0     0
Node B:    D     0     1     0     0     0     0     1     0     0     1     -
Node C:    D     0     1     0     0     1     -     -     -     -     -     -
Bus:       D     0     1     0     0     0     0     1     0     0     0     0
                             │           │                       │
                             │           │                       │
                             │           │                       └── Node B loses
                             │           │                           (reads 0, sent 1)
                             │           └── Node C loses
                             │               (reads 0, sent 1)
                             │
                             └── All nodes monitoring bus

D = Dominant (logical 0)
R = Recessive (logical 1)
0, 1 = ID bit values
- = Node stopped transmitting
```

### 4.2 Priority Inversion

Lower ID numbers = higher priority. This can cause priority inversion:

```
Node Priority vs Message Priority:

High-priority node sending ID 0x700:  ████████░░░░░░░░░░░░
Low-priority node sending ID 0x100:   ████████████████████

Message 0x100 always wins, even from low-priority node!

Solution: Assign lower IDs to time-critical messages
```

### 4.3 Arbitration Field Differences

Standard vs Extended frame arbitration:

```
Standard Frame (ID = 0x7FF):
SOF │ 1 1 1 1 1 1 1 1 1 1 1 │ RTR=0 │ IDE=0 │ ...
    └─────── ID (11) ───────┘        │
                                     └── Standard indicator

Extended Frame (ID = 0x7FF_FFFF):
SOF │ Base ID (11) │ SRR=1 │ IDE=1 │ Extended ID (18) │ RTR │ ...
                     │        │
                     │        └── Extended indicator
                     └── Always recessive (loses to standard RTR=0)
```

**Key Point:** Standard frame with same base ID always wins over extended frame.

---

## 5. Error Detection and Handling

### 5.1 Error Detection Mechanisms

CAN has five error detection mechanisms:

| Mechanism | Description | Coverage |
|-----------|-------------|----------|
| Bit Error | Transmitted bit ≠ monitored bit | Single bit flip |
| Stuff Error | 6+ consecutive same bits | Stuffing violation |
| CRC Error | Received CRC ≠ calculated CRC | Burst errors |
| Form Error | Fixed bits have wrong value | Frame format |
| ACK Error | No ACK bit received | Node presence |

### 5.2 Bit Stuffing

After 5 consecutive identical bits, a stuff bit of opposite polarity is inserted:

```
Original data:     1 1 1 1 1 1 1 0 0 0 0 0 0 0 0
After stuffing:    1 1 1 1 1 [0] 1 1 0 0 0 0 0 [1] 0 0
                           ↑                  ↑
                        Stuff bits inserted

Stuff error: 6+ consecutive identical bits detected
```

**Stuffing applies to:** SOF through CRC (not CRC delimiter, ACK, EOF)

### 5.3 CRC Calculation

CAN uses CRC-15 polynomial: x¹⁵ + x¹⁴ + x¹⁰ + x⁸ + x⁷ + x⁴ + x³ + 1

```c
// CRC-15 implementation for CAN
uint16_t can_crc15(uint8_t *data, size_t bits)
{
    uint16_t crc = 0;
    const uint16_t poly = 0x4599;  // CRC-15-CAN polynomial

    for (size_t i = 0; i < bits; i++)
    {
        uint8_t bit = (data[i / 8] >> (7 - (i % 8))) & 1;
        uint8_t xor_bit = ((crc >> 14) ^ bit) & 1;

        crc <<= 1;
        if (xor_bit)
            crc ^= poly;
        crc &= 0x7FFF;  // 15-bit mask
    }

    return crc;
}
```

### 5.4 Error Counters and States

Each CAN node maintains two error counters:

```
┌─────────────────────────────────────────────────────────────────┐
│                    Error Counter Behavior                        │
├─────────────────────────────────────────────────────────────────┤
│                                                                 │
│  TEC (Transmit Error Counter):                                  │
│    - +8 on transmit error (except ACK error with TEC < 128)    │
│    - -1 on successful transmit                                  │
│                                                                 │
│  REC (Receive Error Counter):                                   │
│    - +1 on receive error (most cases)                           │
│    - +8 on dominant bit after error flag                        │
│    - -1 on successful receive                                   │
│    - Cannot exceed 127 in error-passive (capped at 128-1)       │
│                                                                 │
└─────────────────────────────────────────────────────────────────┘
```

**Node States:**

```
                         TEC < 128 AND REC < 128
                    ┌──────────────────────────────────┐
                    │                                  │
                    ▼                                  │
┌──────────────────────────────────────┐              │
│          ERROR ACTIVE                 │              │
│  • Can transmit active error flags   │              │
│  • Full bus participation            │              │
│  • Normal operation                  │              │
└────────────────┬─────────────────────┘              │
                 │                                     │
                 │ TEC ≥ 128 OR REC ≥ 128             │
                 ▼                                     │
┌──────────────────────────────────────┐              │
│          ERROR PASSIVE               │              │
│  • Only passive error flags          │───────────────┘
│  • Extra delay after transmission    │
│  • Still participates                │
└────────────────┬─────────────────────┘
                 │
                 │ TEC ≥ 256
                 ▼
┌──────────────────────────────────────┐
│           BUS OFF                    │
│  • Cannot transmit or receive        │
│  • Must wait 128 × 11 bit times     │
│  • Manual or automatic recovery      │
└──────────────────────────────────────┘
```

### 5.5 Error Frame Generation

When an error is detected:

```
                                   Error Detected
                                         │
                                         ▼
┌─────────────────────────────────────────────────────────────────┐
│  Frame being transmitted (now invalid)   │  Error Frame         │
├──────────────────────────────────────────┼──────────────────────┤
│  ... data bits ... [ERROR] ▓▓▓▓▓▓▓▓▓▓▓▓▓│░░░░░░▒▒▒▒▒▒▒▒       │
│                           │              │                      │
│                           │              │                      │
│                  Error flag (6+ dominant)│ Delimiter (8 recess) │
│                                          │                      │
│  ◄─── Original Frame ───►│◄── Error ───►│◄──── Recovery ─────► │
└──────────────────────────────────────────┴──────────────────────┘
```

---

## 6. CAN Controller Architecture

### 6.1 Generic CAN Controller Block Diagram

```
┌──────────────────────────────────────────────────────────────────────────┐
│                          CAN Controller                                   │
├──────────────────────────────────────────────────────────────────────────┤
│                                                                          │
│  ┌────────────────┐    ┌────────────────┐    ┌────────────────┐         │
│  │  Protocol      │    │  Bit Timing    │    │  Error         │         │
│  │  Engine        │◄──►│  Logic         │◄──►│  Management    │         │
│  │  • Frame FSM   │    │  • Sampling    │    │  • TEC/REC     │         │
│  │  • Arbitration │    │  • Sync        │    │  • State ctrl  │         │
│  │  • CRC         │    │  • Prescaler   │    │  • Error flags │         │
│  └───────┬────────┘    └────────────────┘    └────────┬───────┘         │
│          │                                            │                  │
│          │         ┌──────────────────┐               │                  │
│          └────────►│  TX/RX Handler   │◄──────────────┘                  │
│                    │  • TX buffers    │                                  │
│                    │  • RX FIFOs      │                                  │
│                    │  • Filtering     │                                  │
│                    └────────┬─────────┘                                  │
│                             │                                            │
│  ┌──────────────────────────┴──────────────────────────┐                │
│  │                  Register Interface                  │                │
│  │  • Control registers                                │                │
│  │  • Status registers                                 │                │
│  │  • Message buffers                                  │                │
│  │  • Interrupt control                                │                │
│  └──────────────────────────┬──────────────────────────┘                │
│                             │                                            │
└─────────────────────────────┼────────────────────────────────────────────┘
                              │
                              ▼
                    ┌──────────────────┐
                    │  MCU Interface   │
                    │  (APB/AHB/SPI)   │
                    └──────────────────┘
```

### 6.2 Message Filtering

Hardware message filtering reduces CPU overhead:

```
                              Incoming Message
                                    │
                                    ▼
                        ┌───────────────────────┐
                        │    Filter Bank 0      │
                        │  Mask: 0xFFFF0000    │
                        │  ID:   0x18FE0000    │
                        └───────────┬───────────┘
                                    │
                    Match? ─────────┼─────────── No Match
                      │             │                │
                      ▼             │                ▼
                ┌─────────┐        │          ┌───────────────┐
                │ FIFO 0  │        │          │ Filter Bank 1 │
                └─────────┘        │          └───────┬───────┘
                                   │                  │
                                   │             ... continue ...
                                   │                  │
                                   │                  ▼
                                   │          ┌───────────────┐
                                   │          │    Discard    │
                                   │          └───────────────┘
```

**Filter Modes:**

1. **Mask Mode:** `(RX_ID & MASK) == (FILTER_ID & MASK)`
2. **List Mode:** `RX_ID == FILTER_ID[0] || RX_ID == FILTER_ID[1] || ...`

**Example: Accept all J1939 PDU1 messages (PF < 240)**
```
Mask:   0x00FF0000  (check PF field only)
Filter: 0x00000000 to 0x00EF0000 (PF = 0x00 to 0xEF)
```

### 6.3 TX Priority and Mailboxes

Multiple TX mailboxes with priority scheduling:

```
┌─────────────────────────────────────────────────────────────┐
│                    TX Mailbox System                        │
├─────────────────────────────────────────────────────────────┤
│                                                             │
│  ┌───────────┐  ┌───────────┐  ┌───────────┐              │
│  │ Mailbox 0 │  │ Mailbox 1 │  │ Mailbox 2 │              │
│  │ ID: 0x100 │  │ ID: 0x200 │  │ ID: 0x150 │              │
│  │ Priority:1│  │ Priority:3│  │ Priority:2│              │
│  └─────┬─────┘  └─────┬─────┘  └─────┬─────┘              │
│        │              │              │                     │
│        └──────────────┼──────────────┘                     │
│                       │                                    │
│                       ▼                                    │
│              ┌─────────────────┐                          │
│              │ Priority Arbiter│                          │
│              │ (Lowest ID first)                          │
│              └────────┬────────┘                          │
│                       │                                    │
│                       ▼                                    │
│              ┌─────────────────┐                          │
│              │   TX Shift Reg   │ ──► CAN Bus             │
│              └─────────────────┘                          │
│                                                            │
└─────────────────────────────────────────────────────────────┘
```

---

## 7. Physical Layer Considerations

### 7.1 Voltage Levels (ISO 11898-2)

High-speed CAN differential signaling:

```
Voltage (V)
    │
  5 ┤
    │
4.5 ┤         ─────────────────────           CAN_H
    │        ╱                     ╲
  4 ┤       ╱                       ╲
    │      ╱                         ╲
3.5 ┤─────╱                           ╲─────  RECESSIVE
    │                                          (V_diff ≈ 0V)
  3 ┤
    │
2.5 ┤═════════════════════════════════════════ V_ref
    │
  2 ┤
    │
1.5 ┤─────╲                           ╱─────  DOMINANT
    │      ╲                         ╱        (V_diff ≈ 2V)
  1 ┤       ╲                       ╱          CAN_L
    │        ╲                     ╱
0.5 ┤         ─────────────────────
    │
  0 ┼──────────────────────────────────────── Time
```

**Threshold Levels:**
- Dominant: V_CAN_H - V_CAN_L > 0.9V
- Recessive: V_CAN_H - V_CAN_L < 0.5V

### 7.2 Bus Termination

```
         ┌──────────────────────────────────────────┐
         │                 CAN Bus                   │
         │                                          │
    ┌────┴────┐                              ┌────┴────┐
    │  120Ω   │                              │  120Ω   │
    │ Terminator                             │ Terminator
    └────┬────┘                              └────┬────┘
         │                                        │
         │    ┌─────┐   ┌─────┐   ┌─────┐        │
         ├────┤Node1├───┤Node2├───┤Node3├────────┤
         │    └─────┘   └─────┘   └─────┘        │
         │                                        │
         └────────────────────────────────────────┘

       Characteristic impedance: ~120Ω
       Total termination: 120Ω || 120Ω = 60Ω
```

**Common Termination Issues:**

| Symptom | Likely Cause |
|---------|--------------|
| No communication | Missing termination |
| Intermittent errors | Single terminator |
| High error rate | Wrong termination value |
| Signal ringing | Open stubs |

### 7.3 Cable Length vs Speed

| Baudrate | Max Length | Wire Gauge |
|----------|------------|------------|
| 1 Mbps | 25 m | AWG 22-24 |
| 500 kbps | 100 m | AWG 22-24 |
| 250 kbps | 250 m | AWG 22-24 |
| 125 kbps | 500 m | AWG 20-22 |
| 50 kbps | 1000 m | AWG 18-20 |

---

## 8. CAN FD Extension

### 8.1 CAN FD Frame Format

CAN FD (Flexible Data-rate) extends classical CAN:

```
Classical CAN:
┌────┬──────────┬────┬────┬────────┬──────────┬─────────┬───────────┐
│SOF │   ID     │RTR │IDE │  DLC   │ DATA     │   CRC   │ ACK | EOF │
│    │          │ r0 │    │ 4-bit  │ ≤8 bytes │  15-bit │           │
└────┴──────────┴────┴────┴────────┴──────────┴─────────┴───────────┘

CAN FD:
┌────┬──────────┬────┬────┬───┬───┬────────┬──────────┬─────────┬───────────┐
│SOF │   ID     │EDL │r0  │BRS│ESI│  DLC   │ DATA     │   CRC   │ ACK | EOF │
│    │          │=1  │    │   │   │ 4-bit  │ ≤64 bytes│ 17/21bit│           │
└────┴──────────┴────┴────┴───┴───┴────────┴──────────┴─────────┴───────────┘
                 │        │   │
                 │        │   └── Error State Indicator
                 │        └────── Bit Rate Switch
                 └───────────── Extended Data Length (FD indicator)
```

### 8.2 CAN FD DLC Mapping

| DLC | Classical CAN | CAN FD |
|-----|---------------|--------|
| 0-8 | 0-8 bytes | 0-8 bytes |
| 9 | N/A | 12 bytes |
| 10 | N/A | 16 bytes |
| 11 | N/A | 20 bytes |
| 12 | N/A | 24 bytes |
| 13 | N/A | 32 bytes |
| 14 | N/A | 48 bytes |
| 15 | N/A | 64 bytes |

### 8.3 Bit Rate Switching

CAN FD allows higher data rate during data phase:

```
Speed
  │
  │                    ┌───────────────────┐
Data│                    │   Data Phase      │
Rate│                    │   (up to 8 Mbps)  │
  │    ┌────────────────┤                   ├──────────────┐
  │    │  Arbitration   │                   │   CRC/ACK   │
Arb │    │  Phase         │                   │             │
Rate│────┤  (up to 1 Mbps)│                   │             │
  │    │                │                   │             │
  └────┴────────────────┴───────────────────┴─────────────┴──►
       │                │                   │             │
       SOF              BRS=1               BRS=0         EOF
                        (switch to          (switch back
                         high speed)         to arb speed)
```

---

## Summary

This review covered advanced CAN concepts essential for analyzer development:

1. **Protocol layers** - Understanding what each layer monitors
2. **Frame formats** - Detailed bit-level structure
3. **Bit timing** - Critical for reliable communication
4. **Arbitration** - How priority is determined
5. **Error handling** - Detection mechanisms and recovery
6. **Controller architecture** - Hardware filtering and buffering
7. **Physical layer** - Signaling and termination
8. **CAN FD** - Modern extensions

**Key Takeaways for Analyzer Development:**

- Accurate bit timing is crucial - use oscilloscope to verify
- Error counters provide diagnostic information
- Hardware filtering reduces software overhead
- Physical layer issues often masquerade as protocol errors

---

**Next:** [03 - PCAN and CAN Analyzers](./03-pcan-and-can-analyzers.md)
