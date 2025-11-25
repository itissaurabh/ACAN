# Tutorial 07: Building a PCAN-like Device from Scratch

## Overview

This comprehensive tutorial guides you through designing and building your own CAN analyzer from the ground up. Using the ACAN project as a reference, you'll learn the hardware and firmware design considerations for creating a professional-grade CAN interface.

**Time Required:** 4-6 hours (reading), weeks (implementation)
**Difficulty:** Advanced
**Prerequisites:** Electronics design, embedded C, PCB design basics

---

## Table of Contents

1. [System Architecture Design](#1-system-architecture-design)
2. [Microcontroller Selection](#2-microcontroller-selection)
3. [CAN Transceiver Design](#3-can-transceiver-design)
4. [USB Interface Options](#4-usb-interface-options)
5. [Power Supply Design](#5-power-supply-design)
6. [PCB Design Guidelines](#6-pcb-design-guidelines)
7. [Firmware Architecture](#7-firmware-architecture)
8. [Protocol Design](#8-protocol-design)
9. [Testing and Validation](#9-testing-and-validation)
10. [Production Considerations](#10-production-considerations)

---

## 1. System Architecture Design

### 1.1 High-Level Block Diagram

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                     CAN Analyzer System Architecture                         │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                             │
│  ┌─────────────────────────────────────────────────────────────────────┐   │
│  │                        HOST COMPUTER                                 │   │
│  │  ┌─────────────────────────────────────────────────────────────┐   │   │
│  │  │  Application Software (Busmaster, custom tools)             │   │   │
│  │  └──────────────────────────────┬──────────────────────────────┘   │   │
│  │                                 │ USB                              │   │
│  └─────────────────────────────────┼───────────────────────────────────┘   │
│                                    │                                        │
│  ┌─────────────────────────────────┼───────────────────────────────────┐   │
│  │                                 │   CAN ANALYZER HARDWARE           │   │
│  │                                 │                                    │   │
│  │  ┌──────────────────┐    ┌─────▼─────┐    ┌──────────────────┐     │   │
│  │  │   ESD/EMI        │    │   USB     │    │   Voltage        │     │   │
│  │  │   Protection     │    │   Port    │    │   Regulators     │     │   │
│  │  │                  │    │           │    │   5V→3.3V→1.2V   │     │   │
│  │  └────────┬─────────┘    └─────┬─────┘    └────────┬─────────┘     │   │
│  │           │                    │                    │               │   │
│  │           │    ┌───────────────┴───────────────────┐│               │   │
│  │           │    │                                   ││               │   │
│  │           │    │     MICROCONTROLLER               ││               │   │
│  │           │    │     ┌─────────────────────────┐  ││               │   │
│  │           │    │     │  ARM Cortex-M4/M0+      │  ││               │   │
│  │           │    │     │                         │  ││               │   │
│  │           │    │     │  ┌─────┐  ┌─────────┐  │  ││               │   │
│  │           │    │     │  │ CAN │  │  USB    │  │  ││               │   │
│  │           │    │     │  │Cont.│  │  Device │  │◄─┴┘               │   │
│  │           │    │     │  └──┬──┘  └────┬────┘  │                    │   │
│  │           │    │     │     │          │       │                    │   │
│  │           │    │     │  ┌──┴──────────┴───┐   │                    │   │
│  │           │    │     │  │    DMA/FIFO     │   │                    │   │
│  │           │    │     │  └─────────────────┘   │                    │   │
│  │           │    │     │                        │                    │   │
│  │           │    │     │  ┌──────┐  ┌───────┐  │                    │   │
│  │           │    │     │  │ GPIO │  │ Timer │  │                    │   │
│  │           │    │     │  │ LEDs │  │ TS    │  │                    │   │
│  │           │    │     │  └──┬───┘  └───────┘  │                    │   │
│  │           │    │     └─────┼──────────┬──────┘                    │   │
│  │           │    │           │          │                            │   │
│  │           │    └───────────┼──────────┼────────────────────────────┘   │
│  │           │                │          │                                 │
│  │  ┌────────▼────────┐  ┌────▼────┐  ┌──▼───┐                           │   │
│  │  │  CAN Transceiver │  │  LED   │  │ Cryst│                           │   │
│  │  │  TJA1051/MCP2562│  │ Driver │  │ 8MHz │                           │   │
│  │  └────────┬────────┘  └─────────┘  └──────┘                           │   │
│  │           │                                                            │   │
│  │  ┌────────▼────────┐                                                  │   │
│  │  │  DB9 Connector  │                                                  │   │
│  │  │  (CAN_H, CAN_L) │                                                  │   │
│  │  └─────────────────┘                                                  │   │
│  │                                                                        │   │
│  └────────────────────────────────────────────────────────────────────────┘   │
│                                    │                                        │
│                        ┌───────────▼───────────┐                           │
│                        │      CAN BUS          │                           │
│                        │  (Vehicle Network)    │                           │
│                        └───────────────────────┘                           │
│                                                                             │
└─────────────────────────────────────────────────────────────────────────────┘
```

### 1.2 Design Requirements

| Requirement | Target | Notes |
|-------------|--------|-------|
| CAN Standard | CAN 2.0B, optional CAN FD | Extended IDs required |
| Baudrate | 10 kbps - 1 Mbps | CAN FD: up to 8 Mbps |
| USB Speed | Full Speed (12 Mbps) | High Speed for better performance |
| Timestamp | ≤1 µs resolution | Hardware capture preferred |
| Buffer | ≥1000 messages | Handle bus at full load |
| Latency | <5 ms end-to-end | USB polling interval limits |
| Power | USB bus powered | <500 mA from USB 2.0 |
| Isolation | Optional galvanic | For automotive safety |
| Temperature | -20°C to +70°C | Industrial grade optional |

### 1.3 Design Trade-offs

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                        Design Trade-off Analysis                             │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                             │
│  Cost vs Performance:                                                       │
│  ┌─────────────────────────────────────────────────────────────────────┐   │
│  │                                                                      │   │
│  │     High │    ○ Custom ASIC           ○ High-end FPGA              │   │
│  │          │                                                          │   │
│  │ Perform. │         ○ MCU + Native USB                              │   │
│  │          │              (ACAN, PCAN)                                │   │
│  │          │                     ○ MCU + USB bridge                   │   │
│  │          │                          (Budget designs)                │   │
│  │     Low  │                                  ○ Arduino + MCP2515    │   │
│  │          └──────────────────────────────────────────────────────── │   │
│  │               Low                Cost                  High        │   │
│  └─────────────────────────────────────────────────────────────────────┘   │
│                                                                             │
│  Complexity vs Features:                                                    │
│  • More features = more testing required                                   │
│  • Start simple, add features incrementally                                │
│  • CAN FD requires significantly more complex timing                       │
│                                                                             │
└─────────────────────────────────────────────────────────────────────────────┘
```

---

## 2. Microcontroller Selection

### 2.1 Selection Criteria

| Criterion | Weight | Requirements |
|-----------|--------|--------------|
| CAN Controller | High | Built-in, ideally MCAN for CAN FD |
| USB Support | High | Device mode, ideally native |
| Clock Speed | Medium | ≥48 MHz for USB, ≥80 MHz for performance |
| RAM | Medium | ≥16 KB for buffers |
| Flash | Low | ≥64 KB for firmware |
| DMA | Medium | For efficient data movement |
| Price | Medium | $3-15 for hobbyist, lower for production |
| Availability | High | Multiple sources, long-term supply |

### 2.2 Recommended Microcontrollers

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                    Microcontroller Comparison Matrix                         │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                             │
│  Entry Level ($3-5):                                                        │
│  ┌─────────────────────────────────────────────────────────────────────┐   │
│  │  STM32F042                                                          │   │
│  │  • Cortex-M0, 48 MHz                                               │   │
│  │  • bxCAN (basic CAN)                                               │   │
│  │  • USB device (crystal-less)                                       │   │
│  │  • 6 KB RAM, 32 KB Flash                                           │   │
│  │  • Good for simple monitor                                         │   │
│  │  ─────────────────────────────────────────────────────────────────  │   │
│  │  STM32F072                                                          │   │
│  │  • Cortex-M0, 48 MHz                                               │   │
│  │  • bxCAN                                                           │   │
│  │  • USB device                                                       │   │
│  │  • 16 KB RAM, 128 KB Flash                                         │   │
│  │  • Popular choice (CANable uses this)                              │   │
│  └─────────────────────────────────────────────────────────────────────┘   │
│                                                                             │
│  Mid Range ($5-10):                                                         │
│  ┌─────────────────────────────────────────────────────────────────────┐   │
│  │  STM32F446                                                          │   │
│  │  • Cortex-M4, 180 MHz                                              │   │
│  │  • 2× bxCAN                                                        │   │
│  │  • USB OTG FS/HS                                                   │   │
│  │  • 128 KB RAM, 512 KB Flash                                        │   │
│  │  • Good for high-performance                                        │   │
│  │  ─────────────────────────────────────────────────────────────────  │   │
│  │  STM32G474                                                          │   │
│  │  • Cortex-M4, 170 MHz                                              │   │
│  │  • FDCAN (CAN FD support!)                                         │   │
│  │  • USB device FS                                                   │   │
│  │  • 128 KB RAM, 512 KB Flash                                        │   │
│  │  • Excellent for CAN FD projects                                   │   │
│  └─────────────────────────────────────────────────────────────────────┘   │
│                                                                             │
│  High Performance ($10-20):                                                 │
│  ┌─────────────────────────────────────────────────────────────────────┐   │
│  │  Infineon CYT2B75 (ACAN uses this)                                  │   │
│  │  • Cortex-M4 + M0+, 160 MHz                                        │   │
│  │  • MCAN (Bosch MCAN IP)                                            │   │
│  │  • Requires external USB bridge                                     │   │
│  │  • 256 KB RAM, 1 MB Flash                                          │   │
│  │  • Automotive qualified                                             │   │
│  │  ─────────────────────────────────────────────────────────────────  │   │
│  │  NXP S32K144                                                        │   │
│  │  • Cortex-M4, 112 MHz                                              │   │
│  │  • FlexCAN (CAN FD)                                                │   │
│  │  • No USB (needs bridge)                                           │   │
│  │  • Automotive focused                                               │   │
│  └─────────────────────────────────────────────────────────────────────┘   │
│                                                                             │
└─────────────────────────────────────────────────────────────────────────────┘
```

### 2.3 STM32G474 Reference Design

For this tutorial, we'll focus on STM32G474 as it offers the best balance:

```
STM32G474 Key Features:
• ARM Cortex-M4F @ 170 MHz
• 128 KB SRAM
• 512 KB Flash
• 3× FDCAN (CAN FD up to 8 Mbps)
• USB 2.0 Full Speed
• 12-bit ADC, DAC
• DMA controller
• Operating: -40°C to +105°C
• Package: LQFP64 (0.5mm pitch)

Pin Assignment Example:
┌──────────────────────────────────────────────┐
│  Function          │ Pin    │ Notes          │
├────────────────────┼────────┼────────────────┤
│  FDCAN1_TX         │ PD1    │ To transceiver │
│  FDCAN1_RX         │ PD0    │ To transceiver │
│  USB_DM            │ PA11   │ USB D-         │
│  USB_DP            │ PA12   │ USB D+         │
│  LED_GREEN         │ PC13   │ Status LED     │
│  LED_RED           │ PC14   │ Error LED      │
│  HSE_IN            │ PF0    │ 8 MHz crystal  │
│  HSE_OUT           │ PF1    │ 8 MHz crystal  │
│  BOOT0             │ BOOT0  │ Boot mode sel  │
│  NRST              │ NRST   │ Reset          │
└──────────────────────────────────────────────┘
```

---

## 3. CAN Transceiver Design

### 3.1 Transceiver Selection

| Transceiver | Speed | Features | Price |
|-------------|-------|----------|-------|
| **TJA1050** | 1 Mbps | Basic, reliable | $0.50 |
| **TJA1051** | 1 Mbps | Silent mode, lower EMC | $0.80 |
| **MCP2551** | 1 Mbps | 5V tolerant, automotive | $0.70 |
| **MCP2562** | 1 Mbps | 3.3V/5V compatible | $1.00 |
| **TJA1042** | 5 Mbps | CAN FD capable | $1.50 |
| **TJA1044** | 5 Mbps | Low power sleep mode | $1.50 |
| **MCP2542** | 8 Mbps | CAN FD, fast edges | $1.80 |
| **ADM3055E** | 25 Mbps | Isolated, CAN FD | $10.00 |

### 3.2 Basic Transceiver Circuit

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                    TJA1050 Application Circuit                               │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                             │
│                           VCC (5V)                                          │
│                              │                                              │
│                              │                                              │
│                         ┌────┴────┐                                         │
│                         │  100nF  │                                         │
│                         └────┬────┘                                         │
│                              │                                              │
│                         ┌────┴────────────────────────────────┐            │
│                         │                                      │            │
│     MCU                 │         TJA1050                      │            │
│   ┌──────┐              │    ┌───────────────┐                │            │
│   │      │              │    │               │                │            │
│   │  TXD ├──────────────┼────┤ 1 TXD    VCC 3├────────────────┤            │
│   │      │              │    │               │                             │
│   │  RXD ├──────────────┼────┤ 4 RXD    GND 2├────────────────┐            │
│   │      │              │    │               │                │            │
│   └──────┘              │    │  CANH 7 ├──┬──┤                │            │
│                         │    │               │  │              │            │
│                         │    │  CANL 6 ├──┬─┴──┤              │            │
│                         │    │               │  │   │          │            │
│                         │    │   Vref 5 ├────┘  │   │          │            │
│                         │    │               │      │   │      │            │
│                         │    │   Rs   8 ├────┘      │   │      │            │
│                         │    │               │          │   │  │            │
│                         │    └───────────────┘          │   │  │            │
│                         │                               │   │  │            │
│                         └───────────────────────────────┴───┴──┘            │
│                                                         │   │               │
│                                                        GND  │               │
│                                                             │               │
│                                              To CAN Bus ────┘               │
│                                              (DB9 connector)                │
│                                                                             │
│  Note: Rs pin can be:                                                      │
│  - Connected to GND: High-speed mode (slope control off)                   │
│  - Through resistor: Slope control (reduces EMI)                           │
│  - To VCC: Standby mode                                                    │
│                                                                             │
└─────────────────────────────────────────────────────────────────────────────┘
```

### 3.3 ESD Protection

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                        CAN Bus ESD Protection                                │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                             │
│  Basic Protection:                                                          │
│                                                                             │
│                          CAN Bus Connector                                  │
│                               ┌───┐                                         │
│   CANH ──────────────────────┤   ├─────┬────────────────── To Transceiver  │
│                               │   │     │                                   │
│                               │ D │   ┌─┴─┐                                 │
│                               │ B │   │TVS│ PESD2CAN                       │
│                               │ 9 │   └─┬─┘ (bidirectional)                │
│                               │   │     │                                   │
│   CANL ──────────────────────┤   ├─────┼────────────────── To Transceiver  │
│                               │   │     │                                   │
│   GND  ──────────────────────┤   ├─────┴────────────────── GND             │
│                               └───┘                                         │
│                                                                             │
│  Enhanced Protection (Common Mode + ESD):                                   │
│                                                                             │
│                          ┌──────────────────────────────────┐              │
│                          │       Common Mode Choke          │              │
│   CANH ──┬──────────────┤ ╭───────╮                        │              │
│          │               │ │       │                        │              │
│        ┌─┴─┐            │ │  CMC  │                        │              │
│        │TVS│            │ │       │                        ├─── To XCVR   │
│        └─┬─┘            │ │       │                        │              │
│          │               │ ╰───────╯                        │              │
│   CANL ──┼──────────────┤                                  │              │
│          │               └──────────────────────────────────┘              │
│        ┌─┴─┐                                                               │
│        │TVS│                                                               │
│        └─┬─┘                                                               │
│          │                                                                  │
│   GND ───┴────────────────────────────────────────────────────────         │
│                                                                             │
│  Recommended TVS: PESD2CAN, SMAJ58A, or similar                            │
│  - Breakdown voltage: 58V (matches ISO 11898-2)                            │
│  - Peak current: >10A                                                      │
│  - Bidirectional for CAN                                                   │
│                                                                             │
└─────────────────────────────────────────────────────────────────────────────┘
```

### 3.4 Galvanic Isolation (Optional)

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                     Galvanic Isolation Design                                │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                             │
│  USB Side                  │ Isolation │           CAN Side                │
│  (Host GND)                │  Barrier  │        (Vehicle GND)              │
│                            │           │                                    │
│                            │           │                                    │
│    MCU                     │           │      CAN Transceiver              │
│  ┌──────┐                  │           │        ┌──────┐                   │
│  │      │                  │           │        │      │                   │
│  │  TXD ├──────────────────┼───ISO─────┼────────┤ TXD  │                   │
│  │      │   (digital       │  COUPLER  │        │      │                   │
│  │  RXD ├──────────────────┼───ISO─────┼────────┤ RXD  │                   │
│  │      │    isolator)     │  COUPLER  │        │      │                   │
│  └──────┘                  │           │        └──┬───┘                   │
│                            │           │           │                        │
│    5V ─────────────────────┼───ISO─────┼───────────┴───── 5V_ISO           │
│    USB                     │   DC/DC   │                  (CAN side)        │
│                            │           │                                    │
│    GND ────────────────────┼─────X─────┼───────────────── GND_ISO          │
│    USB                     │           │                  (CAN side)        │
│                            │           │                                    │
│                            │           │                                    │
│  Isolation Options:                                                         │
│  ┌─────────────────────────────────────────────────────────────────────┐   │
│  │  Component           │ Channels │ Speed    │ Isolation │ Price      │   │
│  ├──────────────────────┼──────────┼──────────┼───────────┼────────────┤   │
│  │  ISO7721 (TI)        │ 2        │ 100 Mbps │ 5 kV      │ $2.00      │   │
│  │  ADUM1201 (ADI)      │ 2        │ 25 Mbps  │ 2.5 kV    │ $2.50      │   │
│  │  Si8621 (Skyworks)   │ 2        │ 150 Mbps │ 5 kV      │ $2.00      │   │
│  │  ADM3055E (ADI)      │ Integrated CAN + ISO │ 5 kV     │ $10.00     │   │
│  └─────────────────────────────────────────────────────────────────────┘   │
│                                                                             │
│  Isolated DC/DC:                                                            │
│  • SN6505A + transformer (DIY)                                             │
│  • NME0505SC (C&D Technologies)                                            │
│  • B0505S-1W (Mornsun)                                                      │
│                                                                             │
└─────────────────────────────────────────────────────────────────────────────┘
```

---

## 4. USB Interface Options

### 4.1 Interface Comparison

| Option | Complexity | Performance | Cost | Notes |
|--------|------------|-------------|------|-------|
| USB-UART Bridge (FTDI, CP2102) | Low | Medium | $1-3 | Easy, well-supported |
| MCU Native USB | Medium | High | $0 | Requires USB stack |
| USB-UART CDC | Medium | Medium | $0 | Uses MCU USB as virtual COM |
| Custom USB HID | High | High | $0 | No driver needed |
| Custom USB Vendor | High | Highest | $0 | Requires custom driver |

### 4.2 USB-UART Bridge Circuit

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                      CP2102N USB-UART Bridge                                 │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                             │
│                                                                             │
│                              VCC (3.3V)                                     │
│                                  │                                          │
│                             ┌────┴────┐                                     │
│                             │ 4.7µF   │                                     │
│                             │ + 100nF │                                     │
│                             └────┬────┘                                     │
│                                  │                                          │
│  USB                    ┌────────┴────────┐           MCU                   │
│  ┌───┐                  │                 │        ┌──────┐                 │
│  │   │  ┌────┐         │    CP2102N      │        │      │                 │
│  │ D+├──┤47Ω ├─────────┤ D+          TXD ├────────┤ RXD  │                 │
│  │   │  └────┘         │                 │        │      │                 │
│  │   │  ┌────┐         │                 │        │      │                 │
│  │ D-├──┤47Ω ├─────────┤ D-          RXD ├────────┤ TXD  │                 │
│  │   │  └────┘         │                 │        │      │                 │
│  │   │                  │                 │        │      │                 │
│  │GND├──────────────────┤ GND       /RTS ├────────┤/RST  │ (optional)      │
│  │   │                  │                 │        │      │                 │
│  │VCC├──────────────────┤ VIO        VCC ├────────┤ VCC  │                 │
│  │   │                  │                 │        │      │                 │
│  └───┘                  └─────────────────┘        └──────┘                 │
│                                                                             │
│  Notes:                                                                     │
│  • 47Ω series resistors for EMI/ESD protection                             │
│  • VIO sets I/O voltage level                                              │
│  • /RTS can reset MCU for bootloader access                                │
│  • Maximum 1 Mbps UART (limitation for high-speed CAN)                     │
│                                                                             │
└─────────────────────────────────────────────────────────────────────────────┘
```

### 4.3 Native USB Implementation (STM32)

```c
// USB Device Configuration for STM32
// Using USB CDC (Virtual COM Port)

#include "usbd_cdc.h"
#include "usbd_desc.h"

USBD_HandleTypeDef hUsbDeviceFS;

void USB_Init(void)
{
    // Initialize USB device
    USBD_Init(&hUsbDeviceFS, &FS_Desc, DEVICE_FS);
    USBD_RegisterClass(&hUsbDeviceFS, &USBD_CDC);
    USBD_CDC_RegisterInterface(&hUsbDeviceFS, &USBD_Interface_fops_FS);
    USBD_Start(&hUsbDeviceFS);
}

// CDC Receive Callback
static int8_t CDC_Receive_FS(uint8_t* Buf, uint32_t *Len)
{
    // Process received USB data
    process_usb_rx(Buf, *Len);

    // Prepare for next reception
    USBD_CDC_SetRxBuffer(&hUsbDeviceFS, &Buf[0]);
    USBD_CDC_ReceivePacket(&hUsbDeviceFS);

    return USBD_OK;
}

// Transmit CAN message over USB
void USB_SendCANMessage(can_msg_t* msg)
{
    uint8_t buffer[19];

    // Build frame (ACAN protocol)
    buffer[0] = 0xAA;  // STX
    // ... timestamp, dlc, id, data ...
    buffer[18] = 0xBB;  // ETX

    CDC_Transmit_FS(buffer, 19);
}
```

---

## 5. Power Supply Design

### 5.1 Power Architecture

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                        Power Supply Architecture                             │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                             │
│  USB VBUS (5V, 500mA max)                                                   │
│        │                                                                    │
│        │                                                                    │
│   ┌────┴────┐                                                              │
│   │  Fuse   │ Polyfuse 500mA (MF-MSMF050)                                  │
│   │  + TVS  │ TVS diode for ESD (SMBJ5.0A)                                 │
│   └────┬────┘                                                              │
│        │                                                                    │
│   ┌────┴────┐    5V Rail (USB-UART, Transceiver if 5V)                     │
│   │         ├──────────────────────────────────────────────────────        │
│   │         │                                                               │
│   │   LDO   │    3.3V Rail (MCU, digital logic)                            │
│   │ AMS1117 ├──────────────────────────────────────────────────────        │
│   │  -3.3   │         │                                                    │
│   │         │    ┌────┴────┐                                               │
│   └─────────┘    │  LDO    │  1.2V Rail (MCU core, optional)               │
│                  │ MIC5205 ├────────────────────────────────               │
│                  │  -1.2   │                                               │
│                  └─────────┘                                               │
│                                                                             │
│  Power Budget Example:                                                      │
│  ┌─────────────────────────────────────────────────────────────────────┐   │
│  │  Component              │ Voltage │ Current (typ) │ Current (max)  │   │
│  ├─────────────────────────┼─────────┼───────────────┼────────────────┤   │
│  │  STM32G474              │ 3.3V    │ 30 mA         │ 100 mA         │   │
│  │  USB Bridge (CP2102N)   │ 3.3V    │ 10 mA         │ 20 mA          │   │
│  │  CAN Transceiver        │ 5V      │ 10 mA         │ 75 mA          │   │
│  │  LEDs (2×)              │ 3.3V    │ 10 mA         │ 20 mA          │   │
│  │  LDO Quiescent          │ -       │ 5 mA          │ 10 mA          │   │
│  ├─────────────────────────┼─────────┼───────────────┼────────────────┤   │
│  │  TOTAL                  │ 5V      │ ~65 mA        │ ~225 mA        │   │
│  └─────────────────────────┴─────────┴───────────────┴────────────────┘   │
│                                                                             │
│  ✓ Well within USB 500mA limit                                             │
│                                                                             │
└─────────────────────────────────────────────────────────────────────────────┘
```

### 5.2 LDO Circuit

```
                     VIN (5V)
                        │
                   ┌────┴────┐
                   │  10µF   │
                   │ ceramic │
                   └────┬────┘
                        │
               ┌────────┴────────┐
               │                 │
               │    AMS1117-3.3  │
               │  ┌───────────┐  │
          VIN ─┤  │ 1   3.3V │  ├─ VOUT (3.3V)
               │  │     LDO   │  │
          GND ─┤  │ 2     ADJ │  │
               │  └───────────┘  │
               │        │        │
               └────────┼────────┘
                        │
                   ┌────┴────┐
                   │  22µF   │
                   │ ceramic │
                   └────┬────┘
                        │
                       GND

Notes:
• Input cap: 10µF ceramic, low ESR
• Output cap: 22µF ceramic for stability
• Dropout: ~1.3V at max load
• Output current: up to 800mA
• Add thermal pad on PCB for heat dissipation
```

---

## 6. PCB Design Guidelines

### 6.1 Layer Stackup

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                     Recommended 4-Layer Stackup                              │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                             │
│  Layer 1 (Top):     Signal + Components                                    │
│  ════════════════════════════════════════                                  │
│  • MCU, USB connector, CAN transceiver                                     │
│  • High-speed traces (USB, CAN)                                            │
│                                                                             │
│  Layer 2 (Inner 1): Ground Plane                                           │
│  ════════════════════════════════════════                                  │
│  • Solid GND pour (reference for signals)                                  │
│  • Minimal cuts/vias through this layer                                    │
│                                                                             │
│  Layer 3 (Inner 2): Power Plane                                            │
│  ════════════════════════════════════════                                  │
│  • 3.3V and 5V power distribution                                          │
│  • Can split for different voltage domains                                 │
│                                                                             │
│  Layer 4 (Bottom):  Signal + Components                                    │
│  ════════════════════════════════════════                                  │
│  • Passive components                                                      │
│  • Additional routing                                                      │
│                                                                             │
│  2-Layer Alternative (budget option):                                      │
│  • Top: Signals + components                                               │
│  • Bottom: Ground pour + some signals                                      │
│  • More careful routing required                                           │
│                                                                             │
└─────────────────────────────────────────────────────────────────────────────┘
```

### 6.2 Critical Layout Rules

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                        PCB Layout Guidelines                                 │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                             │
│  USB Routing:                                                               │
│  ─────────────                                                              │
│  • D+/D- differential pair, 90Ω impedance                                  │
│  • Length match within 2mm                                                 │
│  • Keep traces short (<50mm)                                               │
│  • Guard traces or ground pour around USB                                  │
│  • 45° or curved corners, no 90° bends                                     │
│                                                                             │
│                    ┌─────────────────────┐                                 │
│    USB             │         MCU         │                                 │
│   ┌───┐    ≈≈≈≈≈≈≈≈│   D+               │                                 │
│   │D+ ├════════════│←──────────         │                                 │
│   │D- ├════════════│←───────── D-       │                                 │
│   │   │    ≈≈≈≈≈≈≈≈│                    │                                 │
│   └───┘            └─────────────────────┘                                 │
│          ↑                                                                  │
│     Ground pour underneath                                                  │
│                                                                             │
│  CAN Bus Routing:                                                           │
│  ────────────────                                                           │
│  • CAN_H and CAN_L parallel, close together                                │
│  • Keep away from noisy signals                                            │
│  • Short traces between MCU and transceiver                                │
│  • Ground guard around CAN traces                                          │
│                                                                             │
│      MCU        Transceiver     Connector                                  │
│    ┌─────┐        ┌─────┐        ┌───┐                                     │
│    │     │  TXD   │     │  CAN_H │   │                                     │
│    │ CAN ├────────┤     ├════════┤DB9│                                     │
│    │     │  RXD   │     │  CAN_L │   │                                     │
│    │     ├────────┤     ├════════┤   │                                     │
│    └─────┘        └─────┘        └───┘                                     │
│                    ↑   ↑                                                    │
│            Place decoupling caps here                                       │
│                                                                             │
│  Crystal Routing:                                                           │
│  ────────────────                                                           │
│  • Place crystal as close to MCU as possible (<5mm)                        │
│  • Ground guard ring around crystal                                         │
│  • Avoid routing other signals near crystal                                │
│  • Load capacitors close to crystal                                         │
│                                                                             │
│  Decoupling:                                                                │
│  ───────────                                                                │
│  • 100nF ceramic cap at each VCC/GND pin pair                              │
│  • 10µF bulk cap near power input                                          │
│  • Place caps on same layer as IC, shortest path to GND                    │
│                                                                             │
└─────────────────────────────────────────────────────────────────────────────┘
```

### 6.3 Component Placement

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                     Example Board Layout (Top View)                          │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                             │
│    ┌──────────────────────────────────────────────────────────────────┐    │
│    │                                                                  │    │
│    │   ┌───┐                                              ┌───┐      │    │
│    │   │USB│                                              │DB9│      │    │
│    │   │   │                                              │CAN│      │    │
│    │   └─┬─┘                                              └─┬─┘      │    │
│    │     │                                                  │        │    │
│    │   ┌─┴───────────────────────────────────────────────┬─┴─┐      │    │
│    │   │                                                  │   │      │    │
│    │   │  ┌────────┐    ┌──────────────────┐    ┌──────┐│TVS│      │    │
│    │   │  │CP2102N │    │                  │    │TJA   ││ESD│      │    │
│    │   │  │ USB    │    │                  │    │1050  │└───┘      │    │
│    │   │  │ Bridge │    │   STM32G474      │    │Trans.│           │    │
│    │   │  └────────┘    │                  │    └──────┘           │    │
│    │   │                │   ┌────┐         │                       │    │
│    │   │                │   │XTAL│         │    ┌──┐ ┌──┐         │    │
│    │   │                │   │8MHz│         │    │G │ │R │ LEDs    │    │
│    │   │                │   └────┘         │    └──┘ └──┘         │    │
│    │   │                │                  │                       │    │
│    │   │                └──────────────────┘                       │    │
│    │   │                                                           │    │
│    │   │   ┌─────┐  ┌─────┐  ┌─────┐                              │    │
│    │   │   │LDO  │  │LDO  │  │Caps │  Power Section               │    │
│    │   │   │5→3.3│  │3.3→1│  │     │                              │    │
│    │   │   └─────┘  └─────┘  └─────┘                              │    │
│    │   │                                                           │    │
│    │   └───────────────────────────────────────────────────────────┘    │
│    │                                                                  │    │
│    │   [BOOT]  [RESET]                           Mounting Holes      │    │
│    │     ○       ○                                 ○         ○       │    │
│    │                                                                  │    │
│    └──────────────────────────────────────────────────────────────────┘    │
│                                                                             │
│    Board size: ~50mm × 30mm (typical)                                      │
│                                                                             │
└─────────────────────────────────────────────────────────────────────────────┘
```

---

## 7. Firmware Architecture

### 7.1 Software Architecture

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                        Firmware Architecture                                 │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                             │
│  ┌─────────────────────────────────────────────────────────────────────┐   │
│  │                      Application Layer                               │   │
│  │  ┌────────────────┐  ┌────────────────┐  ┌────────────────┐        │   │
│  │  │  USB Protocol  │  │  CAN Manager   │  │  State Machine │        │   │
│  │  │  Handler       │  │                │  │                │        │   │
│  │  │  • Parse cmds  │  │  • TX queue    │  │  • INIT        │        │   │
│  │  │  • Build resp  │  │  • RX handler  │  │  • WAIT        │        │   │
│  │  │  • Error report│  │  • Filtering   │  │  • COMM        │        │   │
│  │  └────────────────┘  └────────────────┘  │  • FAULT       │        │   │
│  │                                          └────────────────┘        │   │
│  └──────────────────────────────┬──────────────────────────────────────┘   │
│                                 │                                          │
│  ┌──────────────────────────────┴──────────────────────────────────────┐   │
│  │                       Service Layer                                  │   │
│  │  ┌────────────────┐  ┌────────────────┐  ┌────────────────┐        │   │
│  │  │  Message Queue │  │  Timer Service │  │  Config Store  │        │   │
│  │  │  (FIFO)        │  │  (Timestamps)  │  │  (EEPROM/Flash)│        │   │
│  │  └────────────────┘  └────────────────┘  └────────────────┘        │   │
│  └──────────────────────────────┬──────────────────────────────────────┘   │
│                                 │                                          │
│  ┌──────────────────────────────┴──────────────────────────────────────┐   │
│  │                       Driver Layer                                   │   │
│  │  ┌─────────┐  ┌─────────┐  ┌─────────┐  ┌─────────┐  ┌─────────┐   │   │
│  │  │  FDCAN  │  │   USB   │  │  GPIO   │  │  Timer  │  │   WDT   │   │   │
│  │  │ Driver  │  │ Driver  │  │ Driver  │  │ Driver  │  │ Driver  │   │   │
│  │  └─────────┘  └─────────┘  └─────────┘  └─────────┘  └─────────┘   │   │
│  └──────────────────────────────┬──────────────────────────────────────┘   │
│                                 │                                          │
│  ┌──────────────────────────────┴──────────────────────────────────────┐   │
│  │                    Hardware Abstraction Layer (HAL)                  │   │
│  │                    (STM32 HAL or LL drivers)                         │   │
│  └─────────────────────────────────────────────────────────────────────┘   │
│                                                                             │
└─────────────────────────────────────────────────────────────────────────────┘
```

### 7.2 Main Program Flow

```c
// main.c - Entry point and main loop

#include "stm32g4xx_hal.h"
#include "usbd_cdc.h"
#include "fdcan.h"
#include "can_manager.h"
#include "usb_protocol.h"
#include "state_machine.h"

int main(void)
{
    // 1. Hardware Initialization
    HAL_Init();
    SystemClock_Config();  // 170 MHz from 8 MHz HSE

    // 2. Peripheral Initialization
    GPIO_Init();           // LEDs, buttons
    Timer_Init();          // Timestamp counter (1 µs resolution)
    FDCAN_Init();          // CAN controller
    USB_Device_Init();     // USB CDC

    // 3. Application Initialization
    msg_queue_init(&can_rx_queue);
    msg_queue_init(&can_tx_queue);
    state_machine_init();

    // 4. Start peripherals
    HAL_FDCAN_Start(&hfdcan1);
    HAL_FDCAN_ActivateNotification(&hfdcan1, FDCAN_IT_RX_FIFO0_NEW_MESSAGE, 0);

    // 5. Main loop
    while (1)
    {
        // Process USB commands
        usb_protocol_process();

        // Process CAN TX queue (USB → CAN)
        can_manager_tx_process();

        // Process CAN RX queue (CAN → USB)
        can_manager_rx_process();

        // State machine update
        state_machine_run();

        // Refresh watchdog
        HAL_IWDG_Refresh(&hiwdg);
    }
}
```

### 7.3 CAN Driver Implementation

```c
// fdcan_driver.c - FDCAN driver for STM32G4

#include "stm32g4xx_hal.h"
#include "can_manager.h"

FDCAN_HandleTypeDef hfdcan1;

void FDCAN_Init(uint32_t baudrate)
{
    // Calculate bit timing for requested baudrate
    // Assuming 170 MHz FDCAN clock

    hfdcan1.Instance = FDCAN1;
    hfdcan1.Init.ClockDivider = FDCAN_CLOCK_DIV1;
    hfdcan1.Init.FrameFormat = FDCAN_FRAME_CLASSIC;  // or FDCAN_FRAME_FD_BRS
    hfdcan1.Init.Mode = FDCAN_MODE_NORMAL;
    hfdcan1.Init.AutoRetransmission = ENABLE;
    hfdcan1.Init.TransmitPause = DISABLE;
    hfdcan1.Init.ProtocolException = DISABLE;

    // Bit timing for 500 kbps (example)
    // Prescaler=17, NominalTimeSeg1=13, NominalTimeSeg2=2, NominalSyncJumpWidth=1
    // Sample point = (1+13)/(1+13+2) = 87.5%
    hfdcan1.Init.NominalPrescaler = 17;
    hfdcan1.Init.NominalSyncJumpWidth = 1;
    hfdcan1.Init.NominalTimeSeg1 = 13;
    hfdcan1.Init.NominalTimeSeg2 = 2;

    // Data bit timing (for CAN FD)
    hfdcan1.Init.DataPrescaler = 17;
    hfdcan1.Init.DataSyncJumpWidth = 1;
    hfdcan1.Init.DataTimeSeg1 = 13;
    hfdcan1.Init.DataTimeSeg2 = 2;

    // Message RAM configuration
    hfdcan1.Init.StdFiltersNbr = 28;
    hfdcan1.Init.ExtFiltersNbr = 8;
    hfdcan1.Init.TxFifoQueueMode = FDCAN_TX_FIFO_OPERATION;
    hfdcan1.Init.TxFifoQueueElmtsNbr = 3;
    hfdcan1.Init.TxBuffersNbr = 0;
    hfdcan1.Init.TxEventsNbr = 0;
    hfdcan1.Init.RxFifo0ElmtsNbr = 64;
    hfdcan1.Init.RxFifo1ElmtsNbr = 0;
    hfdcan1.Init.RxBuffersNbr = 0;

    if (HAL_FDCAN_Init(&hfdcan1) != HAL_OK)
    {
        Error_Handler();
    }

    // Configure global filter (accept all)
    HAL_FDCAN_ConfigGlobalFilter(&hfdcan1,
        FDCAN_ACCEPT_IN_RX_FIFO0,  // Non-matching std
        FDCAN_ACCEPT_IN_RX_FIFO0,  // Non-matching ext
        FDCAN_FILTER_REMOTE,       // Reject remote std
        FDCAN_FILTER_REMOTE);      // Reject remote ext
}

// CAN RX Interrupt Handler
void HAL_FDCAN_RxFifo0Callback(FDCAN_HandleTypeDef *hfdcan,
                                uint32_t RxFifo0ITs)
{
    FDCAN_RxHeaderTypeDef rxHeader;
    uint8_t rxData[64];

    while (HAL_FDCAN_GetRxFifoFillLevel(hfdcan, FDCAN_RX_FIFO0) > 0)
    {
        HAL_FDCAN_GetRxMessage(hfdcan, FDCAN_RX_FIFO0, &rxHeader, rxData);

        // Build message for queue
        can_msg_t msg;
        msg.timestamp = get_timestamp_us();
        msg.id = rxHeader.Identifier;
        msg.is_extended = (rxHeader.IdType == FDCAN_EXTENDED_ID);
        msg.is_fd = (rxHeader.FDFormat == FDCAN_FD_CAN);
        msg.dlc = DLCtoBytes(rxHeader.DataLength);
        memcpy(msg.data, rxData, msg.dlc);

        // Add to RX queue
        msg_queue_push(&can_rx_queue, &msg);

        // Update state machine
        state_machine_message_received();
    }
}

// Transmit CAN message
HAL_StatusTypeDef CAN_Transmit(can_msg_t *msg)
{
    FDCAN_TxHeaderTypeDef txHeader;
    uint8_t txData[64];

    txHeader.Identifier = msg->id;
    txHeader.IdType = msg->is_extended ? FDCAN_EXTENDED_ID : FDCAN_STANDARD_ID;
    txHeader.TxFrameType = FDCAN_DATA_FRAME;
    txHeader.DataLength = BytesToDLC(msg->dlc);
    txHeader.ErrorStateIndicator = FDCAN_ESI_ACTIVE;
    txHeader.BitRateSwitch = FDCAN_BRS_OFF;
    txHeader.FDFormat = FDCAN_CLASSIC_CAN;
    txHeader.TxEventFifoControl = FDCAN_NO_TX_EVENTS;
    txHeader.MessageMarker = 0;

    memcpy(txData, msg->data, msg->dlc);

    return HAL_FDCAN_AddMessageToTxFifoQ(&hfdcan1, &txHeader, txData);
}
```

---

## 8. Protocol Design

### 8.1 USB Protocol Options

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                         Protocol Design Options                              │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                             │
│  Option 1: Simple Frame Protocol (ACAN style)                               │
│  ─────────────────────────────────────────────                              │
│  Fixed 19-byte frames, easy to implement                                    │
│                                                                             │
│  ┌─────┬───────────┬─────┬────────┬──────────┬─────┐                       │
│  │ STX │ Timestamp │ DLC │ CAN ID │   Data   │ ETX │                       │
│  │ AA  │  4 bytes  │  1  │   4    │  8 bytes │ BB  │                       │
│  └─────┴───────────┴─────┴────────┴──────────┴─────┘                       │
│                                                                             │
│  Option 2: SLCAN (Serial-Line CAN) Protocol                                │
│  ─────────────────────────────────────────────                              │
│  ASCII-based, widely compatible                                             │
│                                                                             │
│  Commands:                                                                  │
│  t<id><dlc><data>\r     - Transmit standard frame                          │
│  T<id><dlc><data>\r     - Transmit extended frame                          │
│  r<id><dlc>\r           - Transmit remote frame                            │
│  S<n>\r                 - Set baudrate (n=0-8)                              │
│  O\r                    - Open channel                                      │
│  C\r                    - Close channel                                     │
│  F\r                    - Read status flags                                 │
│                                                                             │
│  Example: t100801020304050607080\r                                         │
│           (ID=0x100, DLC=8, Data=01 02 03 04 05 06 07 08)                  │
│                                                                             │
│  Option 3: Custom Binary Protocol                                           │
│  ─────────────────────────────────                                          │
│  Maximum flexibility and efficiency                                         │
│                                                                             │
│  Frame structure:                                                           │
│  ┌─────┬─────┬─────────┬─────────────────────────────────┬─────┐           │
│  │SYNC │ CMD │ LENGTH  │           PAYLOAD               │ CRC │           │
│  │ 1B  │ 1B  │   2B    │        Variable                 │ 2B  │           │
│  └─────┴─────┴─────────┴─────────────────────────────────┴─────┘           │
│                                                                             │
│  Commands:                                                                  │
│  0x01 - CAN Message (TX/RX)                                                │
│  0x02 - Configuration                                                      │
│  0x03 - Status request                                                     │
│  0x04 - Error report                                                       │
│  0x05 - Filter configuration                                               │
│  0x06 - Firmware info                                                      │
│                                                                             │
└─────────────────────────────────────────────────────────────────────────────┘
```

### 8.2 SLCAN Implementation Example

```c
// slcan.c - SLCAN protocol implementation

#include <string.h>
#include <stdio.h>
#include "can_manager.h"

// Parse SLCAN command
void slcan_parse_command(char *cmd, size_t len)
{
    if (len < 1) return;

    switch (cmd[0])
    {
        case 'O':  // Open channel
            CAN_Start();
            send_response("\r");
            break;

        case 'C':  // Close channel
            CAN_Stop();
            send_response("\r");
            break;

        case 'S':  // Set baudrate
            if (len >= 2) {
                uint8_t speed = cmd[1] - '0';
                slcan_set_baudrate(speed);
                send_response("\r");
            }
            break;

        case 't':  // Transmit standard frame
            slcan_tx_standard(cmd + 1, len - 1);
            break;

        case 'T':  // Transmit extended frame
            slcan_tx_extended(cmd + 1, len - 1);
            break;

        case 'r':  // Transmit remote frame
            slcan_tx_remote_std(cmd + 1, len - 1);
            break;

        case 'R':  // Transmit extended remote frame
            slcan_tx_remote_ext(cmd + 1, len - 1);
            break;

        case 'F':  // Read status flags
            slcan_send_status();
            break;

        case 'V':  // Version
            send_response("V1010\r");  // Version 1.0
            break;

        case 'N':  // Serial number
            send_response("NA123\r");
            break;

        default:
            send_response("\a");  // Bell (error)
            break;
    }
}

// Transmit standard frame: tiiildd...
void slcan_tx_standard(char *cmd, size_t len)
{
    if (len < 4) return;  // Minimum: iii l

    can_msg_t msg = {0};

    // Parse ID (3 hex digits)
    char id_str[4] = {cmd[0], cmd[1], cmd[2], '\0'};
    msg.id = strtoul(id_str, NULL, 16);
    msg.is_extended = false;

    // Parse DLC (1 digit)
    msg.dlc = cmd[3] - '0';
    if (msg.dlc > 8) msg.dlc = 8;

    // Parse data bytes
    for (int i = 0; i < msg.dlc && (4 + i*2 + 1) < len; i++) {
        char byte_str[3] = {cmd[4 + i*2], cmd[4 + i*2 + 1], '\0'};
        msg.data[i] = strtoul(byte_str, NULL, 16);
    }

    // Transmit
    if (CAN_Transmit(&msg) == HAL_OK) {
        send_response("z\r");  // Success
    } else {
        send_response("\a");   // Error
    }
}

// Format received CAN message for SLCAN output
void slcan_format_rx_message(can_msg_t *msg, char *buffer)
{
    int pos = 0;

    if (msg->is_extended) {
        // Extended frame: Tiiiiiiiiildd...\r
        buffer[pos++] = 'T';
        pos += sprintf(&buffer[pos], "%08lX", msg->id);
    } else {
        // Standard frame: tiiildd...\r
        buffer[pos++] = 't';
        pos += sprintf(&buffer[pos], "%03lX", msg->id);
    }

    // DLC
    buffer[pos++] = '0' + msg->dlc;

    // Data bytes
    for (int i = 0; i < msg->dlc; i++) {
        pos += sprintf(&buffer[pos], "%02X", msg->data[i]);
    }

    // Optional: timestamp
    // pos += sprintf(&buffer[pos], "%04X", msg->timestamp & 0xFFFF);

    buffer[pos++] = '\r';
    buffer[pos] = '\0';
}
```

---

## 9. Testing and Validation

### 9.1 Test Plan

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                            Test Plan                                         │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                             │
│  Phase 1: Hardware Verification                                             │
│  ─────────────────────────────────                                          │
│  □ Power supply voltages (3.3V ±3%, 5V ±5%)                                │
│  □ Current consumption (idle and active)                                   │
│  □ Crystal oscillator startup and stability                                │
│  □ USB enumeration                                                         │
│  □ CAN transceiver signals (TXD, RXD, CAN_H, CAN_L)                       │
│  □ LED functionality                                                       │
│  □ ESD protection (if testable)                                           │
│                                                                             │
│  Phase 2: Firmware Unit Tests                                               │
│  ─────────────────────────────                                              │
│  □ Message queue operations (push, pop, overflow)                          │
│  □ Protocol parsing (valid and invalid commands)                           │
│  □ Bit timing calculations                                                 │
│  □ Timestamp counter accuracy                                              │
│  □ State machine transitions                                               │
│                                                                             │
│  Phase 3: Integration Tests                                                 │
│  ──────────────────────────                                                 │
│  □ USB communication (TX/RX at various rates)                              │
│  □ CAN communication (TX/RX with known good device)                        │
│  □ End-to-end latency measurement                                          │
│  □ Buffer stress test (high message rate)                                  │
│  □ Error handling (bus-off recovery, disconnection)                        │
│                                                                             │
│  Phase 4: Compliance Tests                                                  │
│  ─────────────────────────                                                  │
│  □ Baudrate accuracy (all supported rates)                                 │
│  □ CAN frame format (standard, extended, RTR)                              │
│  □ CAN timing (bit timing, sample point)                                   │
│  □ USB compliance (if required for certification)                          │
│  □ EMC pre-compliance (radiated, conducted)                                │
│                                                                             │
│  Phase 5: Environmental Tests (if applicable)                               │
│  ────────────────────────────────────────────                               │
│  □ Temperature cycling (-20°C to +70°C)                                    │
│  □ Humidity exposure                                                       │
│  □ Vibration test                                                          │
│                                                                             │
└─────────────────────────────────────────────────────────────────────────────┘
```

### 9.2 Test Setup

```
Test Equipment Needed:
─────────────────────

Basic:
• Digital multimeter
• USB protocol analyzer (Wireshark sufficient for CDC)
• Known-good CAN interface (PCAN-USB recommended)
• CAN bus termination resistors (2× 120Ω)

Intermediate:
• Oscilloscope (≥100 MHz, 2+ channels)
• Logic analyzer (for timing measurements)
• CAN bus simulator/load generator

Advanced:
• Vector CANoe/CANalyzer or similar
• EMC test equipment (spectrum analyzer, LISN)
• Temperature chamber


Test Jig Wiring:
───────────────

    Device Under Test          Reference Device
    ┌─────────────┐            ┌─────────────┐
    │   ACAN      │            │  PCAN-USB   │
    │             │            │             │
    │  CAN_H  ────┼────────────┼── CAN_H     │
    │             │     │      │             │
    │  CAN_L  ────┼─────┼──────┼── CAN_L     │
    │             │     │  │   │             │
    │  GND   ─────┼─────┼──┼───┼── GND       │
    │             │     │  │   │             │
    └──────┬──────┘   ┌─┴──┴─┐ └──────┬──────┘
           │          │ 120Ω │        │
         USB          │      │      USB
           │          │ 120Ω │        │
           │          └──────┘        │
    ┌──────┴──────┐            ┌──────┴──────┐
    │    PC 1     │            │    PC 2     │
    │  (Test SW)  │            │  (Monitor)  │
    └─────────────┘            └─────────────┘
```

---

## 10. Production Considerations

### 10.1 Design for Manufacturing (DFM)

```
PCB Manufacturing Guidelines:
─────────────────────────────
• Minimum trace width: 0.15mm (6 mil) for signals
• Minimum via size: 0.3mm drill, 0.6mm pad
• Soldermask opening: 0.05mm larger than pad
• Silkscreen text: ≥0.8mm height, 0.15mm line width
• Panel utilization: optimize for standard panel sizes

Assembly Guidelines:
───────────────────
• Use standard 0402/0603/0805 components where possible
• Ensure adequate pad-to-pad spacing for wave/reflow
• Group components by package type for pick-and-place
• Provide fiducials for automated assembly
• Test points accessible for bed-of-nails testing

Quality Considerations:
─────────────────────
• Include test pads for critical signals
• Design for ICT (In-Circuit Test) access
• Consider conformal coating for harsh environments
• Document manufacturing instructions clearly
```

### 10.2 Bill of Materials (Example)

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                        Bill of Materials (Example)                           │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                             │
│  Designator │ Description              │ Part Number    │ Qty │ Price     │
│  ───────────┼──────────────────────────┼────────────────┼─────┼────────── │
│  U1         │ MCU STM32G474RET6        │ STM32G474RET6  │  1  │ $8.00     │
│  U2         │ USB-UART CP2102N         │ CP2102N-A02    │  1  │ $2.50     │
│  U3         │ CAN Transceiver          │ TJA1050T/CM    │  1  │ $0.70     │
│  U4         │ LDO 3.3V 800mA           │ AMS1117-3.3    │  1  │ $0.30     │
│  U5         │ ESD Protection           │ PESD2CAN       │  1  │ $0.50     │
│  Y1         │ Crystal 8MHz             │ ABLS-8.0-B2    │  1  │ $0.40     │
│  J1         │ USB Type-B Connector     │ USB-B-SMD      │  1  │ $0.60     │
│  J2         │ DB9 Male Connector       │ DB9-M-PCB      │  1  │ $0.80     │
│  LED1,2     │ LED 0603 Green/Red       │ LTST-C191KGKT  │  2  │ $0.10     │
│  C1-C10     │ Cap 100nF 0603 16V       │ GRM188R71C104  │ 10  │ $0.02     │
│  C11-C12    │ Cap 22µF 0805 10V        │ GRM21BR61A226  │  2  │ $0.15     │
│  C13-C14    │ Cap 18pF 0603 NPO        │ GRM1885C1H180  │  2  │ $0.05     │
│  R1-R4      │ Res 10K 0603 1%          │ RC0603FR-10K   │  4  │ $0.01     │
│  R5-R6      │ Res 330R 0603 5%         │ RC0603JR-330R  │  2  │ $0.01     │
│  R7-R8      │ Res 47R 0603 5%          │ RC0603JR-47R   │  2  │ $0.01     │
│  R9         │ Res 120R 0805 1%         │ RC0805FR-120R  │  1  │ $0.02     │
│  SW1-SW2    │ Tactile Switch 6mm       │ PTS645SM50     │  2  │ $0.15     │
│  PCB        │ 4-layer 50×30mm          │ Custom         │  1  │ $2.00     │
│  ───────────┼──────────────────────────┼────────────────┼─────┼────────── │
│  TOTAL (approx)                                               │ ~$17.00   │
│                                                                             │
│  Note: Prices are approximate and vary with quantity                        │
│  At 1000+ units, component costs typically drop 30-50%                     │
│                                                                             │
└─────────────────────────────────────────────────────────────────────────────┘
```

---

## Summary

This tutorial covered building a PCAN-like device:

1. **System architecture** - Overall design and requirements
2. **MCU selection** - STM32G474 as recommended choice
3. **CAN transceiver** - Circuit design and protection
4. **USB interface** - Native vs bridge options
5. **Power supply** - USB-powered design
6. **PCB design** - Layout guidelines and considerations
7. **Firmware architecture** - Layered software design
8. **Protocol design** - SLCAN and custom options
9. **Testing** - Comprehensive test plan
10. **Production** - DFM and BOM considerations

**Key Takeaways:**

- Start with a proven reference design (like ACAN)
- Focus on robust hardware design (ESD, EMC)
- Use proven protocols (SLCAN) for compatibility
- Test thoroughly at each stage
- Document everything for reproducibility

---

**Next:** [08 - Contributing Guide](./08-contributing-guide.md)
