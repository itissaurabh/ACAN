# Tutorial 06: Busmaster Integration

## Overview

This tutorial guides you through integrating CAN analyzers with Busmaster, an open-source bus analysis tool. You'll learn to connect PCAN, ACAN, and other devices to Busmaster for professional CAN analysis.

**Time Required:** 1-2 hours
**Difficulty:** Beginner to Intermediate
**Prerequisites:** CAN basics, Windows or Linux familiarity

---

## Table of Contents

1. [Busmaster Overview](#1-busmaster-overview)
2. [Installation and Setup](#2-installation-and-setup)
3. [Connecting CAN Hardware](#3-connecting-can-hardware)
4. [Basic Operations](#4-basic-operations)
5. [Message Database (DBC)](#5-message-database-dbc)
6. [Signal Monitoring](#6-signal-monitoring)
7. [Logging and Replay](#7-logging-and-replay)
8. [Scripting and Automation](#8-scripting-and-automation)

---

## 1. Busmaster Overview

### 1.1 What is Busmaster?

Busmaster is a free, open-source tool for analyzing vehicle bus communication. Originally developed by Robert Bosch Engineering and Business Solutions (RBEI), it's now maintained by the community.

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                        Busmaster Architecture                                │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                             │
│  ┌─────────────────────────────────────────────────────────────────────┐   │
│  │                      User Interface                                  │   │
│  │  ┌───────────┐ ┌───────────┐ ┌───────────┐ ┌───────────┐           │   │
│  │  │ Message   │ │ Signal    │ │  Trace    │ │  Graph    │           │   │
│  │  │ Window    │ │ Watch     │ │  Window   │ │  Window   │           │   │
│  │  └───────────┘ └───────────┘ └───────────┘ └───────────┘           │   │
│  └─────────────────────────────────────────────────────────────────────┘   │
│                                  │                                          │
│  ┌─────────────────────────────────────────────────────────────────────┐   │
│  │                    Application Core                                  │   │
│  │  • Message handler            • Logging engine                      │   │
│  │  • DBC parser                 • Replay engine                       │   │
│  │  • Signal decoder             • Scripting (Node simulation)         │   │
│  └─────────────────────────────────────────────────────────────────────┘   │
│                                  │                                          │
│  ┌─────────────────────────────────────────────────────────────────────┐   │
│  │                    Hardware Abstraction                              │   │
│  │  ┌─────────┐ ┌─────────┐ ┌─────────┐ ┌─────────┐ ┌─────────┐      │   │
│  │  │  PCAN   │ │ Vector  │ │ Kvaser  │ │ IXXAT   │ │ ES581   │      │   │
│  │  │  DIL    │ │  XL     │ │ CANlib  │ │ VCI    │ │ (ETAS)  │      │   │
│  │  └─────────┘ └─────────┘ └─────────┘ └─────────┘ └─────────┘      │   │
│  └─────────────────────────────────────────────────────────────────────┘   │
│                                                                             │
└─────────────────────────────────────────────────────────────────────────────┘
```

### 1.2 Key Features

| Feature | Description |
|---------|-------------|
| **Multi-channel** | Support for multiple CAN channels simultaneously |
| **DBC Support** | Import/export message databases |
| **Signal Analysis** | Real-time signal decoding and graphing |
| **Logging** | Binary and ASCII logging with triggers |
| **Replay** | Play back logged messages |
| **Node Simulation** | C-like scripting for ECU simulation |
| **Filters** | Hardware and software message filtering |
| **Open Source** | GPL licensed, community maintained |

### 1.3 Supported Hardware

- **Peak Systems**: PCAN-USB, PCAN-PCI, PCAN-USB Pro
- **Vector**: CANcardXL, CANcase XL
- **Kvaser**: Leaf, USBcan
- **IXXAT**: USB-to-CAN
- **ETAS**: ES581, ES582
- **Softing**: CANpro USB

---

## 2. Installation and Setup

### 2.1 Windows Installation

```powershell
# Option 1: Download from GitHub
# https://github.com/rbei-etas/busmaster/releases

# Option 2: Download from official site
# https://rbei-etas.github.io/busmaster/

# Installation steps:
1. Run BUSMASTER_Installer_Ver_X.X.X.exe
2. Accept license agreement
3. Choose installation directory
4. Select components:
   - Core application (required)
   - PCAN driver interface (recommended)
   - Vector driver interface (if using Vector)
   - Sample databases (helpful for learning)
5. Complete installation
```

### 2.2 Driver Installation

**For PCAN devices:**
```powershell
# Download PCAN drivers from Peak Systems
# https://www.peak-system.com/PCAN-USB.199.0.html

# Install order:
1. Connect PCAN device
2. Install PCAN Driver Package
3. Install PCAN-Basic API
4. Verify in Device Manager
```

**For other hardware:**
```
# Each vendor requires their specific drivers:
# - Vector: Vector Driver Setup
# - Kvaser: Kvaser Driver Package
# - IXXAT: VCI driver
```

### 2.3 Linux Installation

```bash
# Build from source (Linux)
git clone https://github.com/rbei-etas/busmaster.git
cd busmaster

# Install dependencies
sudo apt-get install build-essential cmake qt5-default libqt5xml5-dev

# Build
mkdir build && cd build
cmake ..
make -j$(nproc)

# Install
sudo make install

# Note: Linux support is limited - some features may not work
```

### 2.4 First Launch Checklist

```
1. ✓ Launch Busmaster
2. ✓ Check driver status: CAN → Driver Selection
3. ✓ Select your hardware driver
4. ✓ Configure channel: CAN → Channel Configuration
5. ✓ Set baudrate to match your network
6. ✓ Connect to CAN bus: CAN → Connect
```

---

## 3. Connecting CAN Hardware

### 3.1 PCAN Connection

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                    Connecting PCAN to Busmaster                              │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                             │
│  Step 1: Select Driver                                                      │
│  ───────────────────                                                        │
│  Menu: CAN → Driver Selection → PCAN-USB                                    │
│                                                                             │
│  ┌─────────────────────────────────────┐                                   │
│  │ Driver Selection          [×]      │                                   │
│  ├─────────────────────────────────────┤                                   │
│  │ Available Drivers:                  │                                   │
│  │ ○ Vector XL                         │                                   │
│  │ ● PCAN-USB       ← Select this     │                                   │
│  │ ○ Kvaser CAN                        │                                   │
│  │ ○ IXXAT VCI                         │                                   │
│  │                                     │                                   │
│  │        [OK]        [Cancel]         │                                   │
│  └─────────────────────────────────────┘                                   │
│                                                                             │
│  Step 2: Channel Configuration                                              │
│  ─────────────────────────────                                              │
│  Menu: CAN → Channel Configuration                                          │
│                                                                             │
│  ┌─────────────────────────────────────┐                                   │
│  │ Channel Configuration      [×]     │                                   │
│  ├─────────────────────────────────────┤                                   │
│  │ Channel 1: PCAN-USB                 │                                   │
│  │                                     │                                   │
│  │ Baudrate: [500 kbps       ▼]       │                                   │
│  │                                     │
│  │ ☐ Listen Only Mode                  │                                   │
│  │ ☐ Self Reception                    │                                   │
│  │                                     │                                   │
│  │ Advanced Bit Timing:                │                                   │
│  │   BTR0: 0x00  BTR1: 0x1C           │                                   │
│  │                                     │                                   │
│  │        [OK]        [Cancel]         │                                   │
│  └─────────────────────────────────────┘                                   │
│                                                                             │
│  Step 3: Connect                                                            │
│  ───────────────                                                            │
│  Menu: CAN → Connect  (or press F9)                                         │
│  Status bar should show: "Connected"                                        │
│                                                                             │
└─────────────────────────────────────────────────────────────────────────────┘
```

### 3.2 Common Baudrate Settings

| Baudrate | BTR0 | BTR1 | Sample Point |
|----------|------|------|--------------|
| 1 Mbps | 0x00 | 0x14 | 75% |
| 500 kbps | 0x00 | 0x1C | 87.5% |
| 250 kbps | 0x01 | 0x1C | 87.5% |
| 125 kbps | 0x03 | 0x1C | 87.5% |
| 100 kbps | 0x04 | 0x2F | 85% |
| 50 kbps | 0x09 | 0x2F | 85% |

### 3.3 Connecting ACAN via Bridge

Since ACAN uses a simple UART protocol, you can bridge it to Busmaster via a virtual CAN interface:

**Method 1: Using SocketCAN bridge on Linux:**
```bash
# Set up virtual CAN interface
sudo modprobe vcan
sudo ip link add dev vcan0 type vcan
sudo ip link set up vcan0

# Run ACAN to SocketCAN bridge
python3 /path/to/ACAN/Utilities/linux/uart_to_can.py

# Busmaster can then connect to SocketCAN (if Linux version supports it)
```

**Method 2: Using custom gateway application:**
```python
#!/usr/bin/env python3
"""
acan_to_pcan_bridge.py - Bridge ACAN to PCAN-Basic API
This allows Busmaster to use ACAN indirectly
"""

import socket
import struct
import time
from ctypes import *

# Load PCAN library
pcan = windll.LoadLibrary("PCANBasic.dll")

# ACAN server connection
ACAN_HOST = '127.0.0.1'
ACAN_PORT = 12000

# Connect to ACAN server
acan_sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
acan_sock.bind(('127.0.0.1', 12001))
acan_sock.setblocking(False)

# Note: This is conceptual - actual implementation would require
# a more sophisticated approach such as a virtual COM port or
# custom Busmaster DIL (Driver Interface Library)

print("ACAN to PCAN bridge - conceptual example")
print("For actual use, consider using SocketCAN on Linux")
```

### 3.4 Multi-Channel Setup

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                    Multi-Channel Configuration                               │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                             │
│  ┌─────────────────────────────────────────────────────────────────────┐   │
│  │  Hardware Configuration                                      [×]   │   │
│  ├─────────────────────────────────────────────────────────────────────┤   │
│  │                                                                     │   │
│  │  Channel │ Hardware      │ Baudrate │ Mode                         │   │
│  │  ────────┼───────────────┼──────────┼─────────────────────────────  │   │
│  │  CAN 1   │ PCAN-USB #1   │ 500 kbps │ Normal                       │   │
│  │  CAN 2   │ PCAN-USB #2   │ 250 kbps │ Listen Only                  │   │
│  │                                                                     │   │
│  │  Use Case Examples:                                                │   │
│  │  • CAN 1: Powertrain bus (500k)                                   │   │
│  │  • CAN 2: Body bus (250k)                                         │   │
│  │                                                                     │   │
│  └─────────────────────────────────────────────────────────────────────┘   │
│                                                                             │
└─────────────────────────────────────────────────────────────────────────────┘
```

---

## 4. Basic Operations

### 4.1 Message Window

The message window displays live CAN traffic:

```
┌─────────────────────────────────────────────────────────────────────────────┐
│  Message Window                                                    [×]     │
├─────────────────────────────────────────────────────────────────────────────┤
│ Time       │ Channel │ Dir │ ID       │ Type │ DLC │ Data                   │
│────────────┼─────────┼─────┼──────────┼──────┼─────┼───────────────────────│
│ 0.001234   │ CAN1    │ Rx  │ 0x100    │ Std  │ 8   │ 01 02 03 04 05 06 07 08│
│ 0.002456   │ CAN1    │ Rx  │ 0x200    │ Std  │ 8   │ AA BB CC DD EE FF 00 11│
│ 0.003789   │ CAN1    │ Rx  │ 0x18FEF100│ Ext  │ 8   │ 12 34 56 78 9A BC DE F0│
│ 0.005012   │ CAN1    │ Tx  │ 0x123    │ Std  │ 4   │ DE AD BE EF            │
│────────────┼─────────┼─────┼──────────┼──────┼─────┼───────────────────────│
│                                                                             │
│ Messages: 4     Errors: 0     Bus Load: 12%                                │
└─────────────────────────────────────────────────────────────────────────────┘

Keyboard Shortcuts:
  F9  - Connect/Disconnect
  F2  - Clear messages
  F3  - Start/Stop logging
  F5  - Start/Stop transmission
```

### 4.2 Sending Messages

**Manual Transmission:**
```
Menu: CAN → Transmit → Configure Transmit Messages

┌─────────────────────────────────────────────────────────────────────────────┐
│  Transmit Message Configuration                                    [×]     │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                             │
│  Message Name: [TestMessage                    ]                           │
│                                                                             │
│  Message ID:   [0x123    ]  ○ Standard  ● Extended                        │
│                                                                             │
│  DLC:          [8 ▼]                                                       │
│                                                                             │
│  Data Bytes:   [01] [02] [03] [04] [05] [06] [07] [08]                    │
│                                                                             │
│  Transmission Mode:                                                        │
│  ○ Manual (single shot)                                                   │
│  ● Cyclic   Interval: [100] ms                                            │
│  ○ On Key   Key: [T]                                                      │
│                                                                             │
│  [Add to List]    [Transmit]    [Cancel]                                  │
│                                                                             │
└─────────────────────────────────────────────────────────────────────────────┘
```

### 4.3 Filtering

**Software Filters:**
```
Menu: CAN → Filter → Configure Filters

Filter Types:
1. Pass Filter - Only show matching messages
2. Block Filter - Hide matching messages

Example: Show only engine messages (0x100-0x1FF)
┌────────────────────────────────────┐
│ Filter Configuration               │
│                                    │
│ Type: Pass                         │
│ From ID: 0x100                     │
│ To ID:   0x1FF                     │
│ Channel: All                       │
│                                    │
│ [Add] [Remove] [Enable] [Disable]  │
└────────────────────────────────────┘
```

**Hardware Filters (more efficient):**
```
Menu: CAN → Hardware Filter

Note: Hardware filters are applied in the CAN controller,
reducing USB traffic and CPU load.
```

---

## 5. Message Database (DBC)

### 5.1 Importing DBC Files

```
Menu: CAN → Database → Associate Database

┌─────────────────────────────────────────────────────────────────────────────┐
│  Database Association                                              [×]     │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                             │
│  Channel: CAN 1                                                            │
│                                                                             │
│  Database Files:                                                           │
│  ┌─────────────────────────────────────────────────────────────────────┐   │
│  │ [Browse...]  C:\Databases\vehicle.dbc                              │   │
│  │ [Browse...]  C:\Databases\j1939.dbc                                │   │
│  └─────────────────────────────────────────────────────────────────────┘   │
│                                                                             │
│  [Associate]    [Dissociate]    [Close]                                   │
│                                                                             │
└─────────────────────────────────────────────────────────────────────────────┘
```

### 5.2 Understanding DBC Format

```
// Example DBC file structure
VERSION ""

NS_ :

BS_:

BU_: ECU1 ECU2 Gateway

// Message definitions
BO_ 256 EngineSpeed: 8 ECU1
 SG_ RPM : 0|16@1+ (0.25,0) [0|16000] "rpm" ECU2,Gateway
 SG_ Throttle : 16|8@1+ (0.4,0) [0|100] "%" ECU2,Gateway
 SG_ Temperature : 24|8@1+ (1,-40) [-40|215] "C" ECU2,Gateway

BO_ 512 VehicleSpeed: 8 ECU1
 SG_ Speed : 0|16@1+ (0.01,0) [0|655.35] "km/h" ECU2,Gateway
 SG_ Odometer : 16|32@1+ (0.1,0) [0|429496729.5] "km" Gateway

// Value descriptions
VAL_ 256 EngineStatus 0 "Off" 1 "Cranking" 2 "Running" 3 "Error";

// Comments
CM_ SG_ 256 RPM "Engine rotational speed";
CM_ BO_ 256 "Engine management message sent every 10ms";
```

### 5.3 DBC Signal Syntax

```
SG_ SignalName : StartBit|Length@ByteOrder ValueType (Factor,Offset) [Min|Max] "Unit" Receivers

Where:
  StartBit:   Bit position (0-63)
  Length:     Number of bits
  ByteOrder:  1 = Little Endian (Intel), 0 = Big Endian (Motorola)
  ValueType:  + = Unsigned, - = Signed
  Factor:     Multiply raw value by this
  Offset:     Add this to scaled value
  Min/Max:    Valid range
  Unit:       Engineering unit string
  Receivers:  Comma-separated node names

Physical Value = (Raw Value × Factor) + Offset
```

### 5.4 Creating a Simple DBC

```
VERSION ""

NS_ :
    NS_DESC_
    CM_
    BA_DEF_
    BA_
    VAL_
    CAT_DEF_
    CAT_
    FILTER
    BA_DEF_DEF_
    EV_DATA_
    ENVVAR_DATA_
    SGTYPE_
    SGTYPE_VAL_
    BA_SGTYPE_
    BA_DEF_SGTYPE_
    BA_SGTYPE_VAL_
    SIG_TYPE_REF_
    VAL_TABLE_
    SIG_GROUP_
    SIGTYPE_VALTYPE_
    BO_TX_BU_
    BA_REL_
    BA_SGTYPE_REL_
    SG_MUL_VAL_

BS_:

BU_: Tester Vehicle

BO_ 1808 TestMessage: 8 Tester
 SG_ Counter : 0|8@1+ (1,0) [0|255] "" Vehicle
 SG_ Voltage : 8|16@1+ (0.001,0) [0|65.535] "V" Vehicle
 SG_ Status : 24|8@1+ (1,0) [0|255] "" Vehicle

CM_ BO_ 1808 "Test message for demonstration";
CM_ SG_ 1808 Counter "Rolling counter 0-255";
CM_ SG_ 1808 Voltage "Battery voltage measurement";

VAL_ 1808 Status 0 "OK" 1 "Warning" 2 "Error" 3 "Critical";
```

---

## 6. Signal Monitoring

### 6.1 Signal Watch Window

```
Menu: CAN → Signal Watch → Configure

┌─────────────────────────────────────────────────────────────────────────────┐
│  Signal Watch                                                      [×]     │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                             │
│  Signal Name        │ Value      │ Unit  │ Raw Value │ Status              │
│  ───────────────────┼────────────┼───────┼───────────┼──────────────────── │
│  EngineSpeed.RPM    │ 3250.5     │ rpm   │ 13002     │ ●                   │
│  EngineSpeed.Throttle│ 45.2      │ %     │ 113       │ ●                   │
│  VehicleSpeed.Speed │ 72.45      │ km/h  │ 7245      │ ●                   │
│  Temperature        │ 92         │ °C    │ 132       │ ●                   │
│                                                                             │
│  Legend: ● Active  ○ Timeout  ◐ Error                                     │
│                                                                             │
└─────────────────────────────────────────────────────────────────────────────┘

To add signals:
1. Right-click in Signal Watch window
2. Select "Add Signals..."
3. Browse database and select signals
4. Signals update in real-time when messages arrive
```

### 6.2 Signal Graph

```
Menu: CAN → Graph → Signal Graph

┌─────────────────────────────────────────────────────────────────────────────┐
│  Signal Graph                                                      [×]     │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                             │
│  4000 ┤                    ╭───╮                                           │
│       │                   ╱    ╲      ╭──╮                                 │
│  3000 ┤    ╭──────╮      ╱      ╲    ╱    ╲                               │
│       │   ╱        ╲    ╱        ╲──╱      ╲                              │
│  2000 ┤──╱          ╲──╱                    ╲──                            │
│       │                                         ╲                          │
│  1000 ┤                                          ╲                         │
│       │                                                                    │
│     0 ┼──────────────────────────────────────────────────────────►        │
│       0        5        10       15       20       25       Time (s)       │
│                                                                             │
│  ─── RPM    ─── Throttle (scaled)                                         │
│                                                                             │
│  [Pause] [Clear] [Export] [Settings]                                      │
└─────────────────────────────────────────────────────────────────────────────┘
```

### 6.3 Signal Statistics

```
Menu: CAN → Statistics

┌─────────────────────────────────────────────────────────────────────────────┐
│  Message Statistics                                                [×]     │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                             │
│  Message ID │ Name          │ Count  │ Period (ms) │ Bus Load │ Errors    │
│  ───────────┼───────────────┼────────┼─────────────┼──────────┼───────────│
│  0x100      │ EngineSpeed   │ 15234  │ 10.02       │ 4.2%     │ 0         │
│  0x200      │ VehicleSpeed  │ 3047   │ 50.15       │ 0.8%     │ 0         │
│  0x300      │ BodyControl   │ 1523   │ 100.03      │ 0.4%     │ 0         │
│  0x18FEF100 │ J1939_EEC1    │ 762    │ 100.00      │ 0.5%     │ 2         │
│                                                                             │
│  Total Bus Load: 12.3%   Total Messages: 20566   Total Errors: 2          │
│                                                                             │
└─────────────────────────────────────────────────────────────────────────────┘
```

---

## 7. Logging and Replay

### 7.1 Configuring Logging

```
Menu: CAN → Logging → Configure

┌─────────────────────────────────────────────────────────────────────────────┐
│  Logging Configuration                                             [×]     │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                             │
│  Log File Settings:                                                        │
│  ──────────────────                                                        │
│  Path: [C:\Logs\                                    ] [Browse]            │
│  Filename: [session_%date%_%time%                   ]                      │
│                                                                             │
│  Format:                                                                   │
│  ● ASC (ASCII, Vector format)                                             │
│  ○ BLF (Binary Logging Format)                                            │
│  ○ CSV (Comma Separated)                                                  │
│                                                                             │
│  Options:                                                                   │
│  ☑ Include timestamps                                                     │
│  ☑ Include channel info                                                   │
│  ☐ Append to existing file                                                │
│  ☑ Create new file on size limit                                          │
│     Max size: [100] MB                                                     │
│                                                                             │
│  Trigger:                                                                  │
│  ○ Manual (F3 to start/stop)                                              │
│  ● On connect                                                             │
│  ○ On message (ID: [0x___])                                               │
│                                                                             │
│  [OK]    [Cancel]    [Apply]                                              │
│                                                                             │
└─────────────────────────────────────────────────────────────────────────────┘
```

### 7.2 ASC Log Format

```
date Sat Jan 1 12:00:00 2024
base hex  timestamps absolute
internal events logged
Begin Triggerblock Sat Jan 1 12:00:00.000 2024
   0.000000 Start of measurement
   0.001234 1  100             Rx   d 8 01 02 03 04 05 06 07 08
   0.002456 1  200             Rx   d 8 AA BB CC DD EE FF 00 11
   0.003789 1  18FEF100x       Rx   d 8 12 34 56 78 9A BC DE F0
   0.005012 1  123             Tx   d 4 DE AD BE EF
   0.010000 1  ErrorFrame
End TriggerBlock

Format: <timestamp> <channel> <ID> <Dir> <type> <DLC> <data bytes>
```

### 7.3 Replay Configuration

```
Menu: CAN → Replay → Configure

┌─────────────────────────────────────────────────────────────────────────────┐
│  Replay Configuration                                              [×]     │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                             │
│  Log File: [C:\Logs\session_20240101.asc          ] [Browse]              │
│                                                                             │
│  Replay Mode:                                                              │
│  ● Maintain original timing                                               │
│  ○ Fast replay (no delays)                                                │
│  ○ Custom timing factor: [1.0  ]x                                         │
│                                                                             │
│  Message Selection:                                                        │
│  ● All messages                                                           │
│  ○ Selected IDs only: [                           ]                       │
│  ○ Exclude IDs: [                                ]                        │
│                                                                             │
│  Loop: ☐ Repeat continuously                                              │
│        Repetitions: [1  ]                                                 │
│                                                                             │
│  [Start Replay]    [Stop]    [Close]                                      │
│                                                                             │
└─────────────────────────────────────────────────────────────────────────────┘
```

---

## 8. Scripting and Automation

### 8.1 Node Simulation Scripts

Busmaster supports C-like scripts for ECU simulation:

```c
// Example: Engine ECU simulation
// File: engine_sim.c

#include <windows.h>

// Message definitions
#define MSG_ENGINE_SPEED    0x100
#define MSG_ENGINE_TEMP     0x101

// Global variables
unsigned short g_rpm = 800;
unsigned char g_temp = 85;
unsigned char g_throttle = 0;

// Periodic transmission (called every 10ms)
void OnTimer_10ms()
{
    STCAN_MSG msg;

    // Prepare engine speed message
    msg.m_ucChannel = 1;
    msg.m_ucMsgType = 0;  // Standard
    msg.m_ucDLC = 8;
    msg.m_unMsgID = MSG_ENGINE_SPEED;

    // Pack data (little endian)
    msg.m_ucData[0] = g_rpm & 0xFF;
    msg.m_ucData[1] = (g_rpm >> 8) & 0xFF;
    msg.m_ucData[2] = g_throttle;
    msg.m_ucData[3] = 0;
    msg.m_ucData[4] = 0;
    msg.m_ucData[5] = 0;
    msg.m_ucData[6] = 0;
    msg.m_ucData[7] = 0;

    // Send message
    SendMsg(msg);
}

// Temperature message (every 100ms)
void OnTimer_100ms()
{
    STCAN_MSG msg;

    msg.m_ucChannel = 1;
    msg.m_ucMsgType = 0;
    msg.m_ucDLC = 2;
    msg.m_unMsgID = MSG_ENGINE_TEMP;

    msg.m_ucData[0] = g_temp + 40;  // Offset by 40
    msg.m_ucData[1] = 0;

    SendMsg(msg);
}

// Handle received throttle request
void OnMsg_ThrottleReq(STCAN_MSG RxMsg)
{
    if (RxMsg.m_unMsgID == 0x200)
    {
        g_throttle = RxMsg.m_ucData[0];

        // Simple RPM model based on throttle
        g_rpm = 800 + (g_throttle * 50);
    }
}

// Key handler
void OnKey_T()
{
    // Toggle throttle for testing
    static unsigned char toggle = 0;
    toggle = !toggle;
    g_throttle = toggle ? 50 : 0;
}
```

### 8.2 Loading and Running Scripts

```
Menu: CAN → Node Simulation → Configure

Steps:
1. Click "Load" and select your .c file
2. Click "Build" to compile
3. Fix any compilation errors
4. Click "Enable Handler" for each event handler
5. Click "Execute" to start simulation

Handler Types:
- OnTimer_Xms: Periodic execution
- OnMsg_Name: Triggered on message receipt
- OnKey_X: Triggered on keypress
- OnBusEvent: Triggered on bus events
```

### 8.3 Advanced Scripting Example

```c
// UDS Diagnostic Simulation
// Responds to diagnostic requests

#define DIAG_REQ_ID     0x7DF  // Functional request
#define DIAG_RESP_ID    0x7E8  // ECU response

// Service IDs
#define SID_READ_DTC    0x19
#define SID_CLEAR_DTC   0x14
#define SID_READ_DID    0x22

void OnMsg_DiagRequest(STCAN_MSG RxMsg)
{
    STCAN_MSG resp;

    if (RxMsg.m_unMsgID != DIAG_REQ_ID)
        return;

    unsigned char service = RxMsg.m_ucData[1];

    resp.m_ucChannel = 1;
    resp.m_ucMsgType = 0;
    resp.m_unMsgID = DIAG_RESP_ID;
    resp.m_ucDLC = 8;

    switch (service)
    {
        case SID_READ_DID:
        {
            unsigned short did = (RxMsg.m_ucData[2] << 8) | RxMsg.m_ucData[3];

            // Respond based on DID
            if (did == 0xF190)  // VIN
            {
                resp.m_ucData[0] = 0x10;  // First frame
                resp.m_ucData[1] = 0x14;  // Total length
                resp.m_ucData[2] = 0x62;  // Positive response
                resp.m_ucData[3] = 0xF1;  // DID high
                resp.m_ucData[4] = 0x90;  // DID low
                resp.m_ucData[5] = 'W';   // VIN start
                resp.m_ucData[6] = 'V';
                resp.m_ucData[7] = 'W';
            }
            break;
        }

        case SID_READ_DTC:
            // Return DTCs
            resp.m_ucData[0] = 0x06;
            resp.m_ucData[1] = 0x59;  // Positive response
            resp.m_ucData[2] = 0x02;  // Sub-function echo
            resp.m_ucData[3] = 0x00;  // Status
            resp.m_ucData[4] = 0x01;  // DTC count
            resp.m_ucData[5] = 0xC0;  // DTC high
            resp.m_ucData[6] = 0x01;  // DTC low
            resp.m_ucData[7] = 0x00;
            break;

        default:
            // Negative response - service not supported
            resp.m_ucData[0] = 0x03;
            resp.m_ucData[1] = 0x7F;  // Negative response
            resp.m_ucData[2] = service;
            resp.m_ucData[3] = 0x11;  // Service not supported
            break;
    }

    SendMsg(resp);
}
```

---

## Summary

This tutorial covered Busmaster integration:

1. **Overview** - Architecture and features
2. **Installation** - Setup on Windows and Linux
3. **Hardware connection** - PCAN and other devices
4. **Basic operations** - Message viewing, sending, filtering
5. **DBC databases** - Signal definitions and import
6. **Signal monitoring** - Watch, graph, statistics
7. **Logging/replay** - Recording and playback
8. **Scripting** - ECU simulation and automation

**Key Takeaways:**

- Busmaster is a powerful free alternative to commercial tools
- DBC files are essential for signal-level analysis
- Scripting enables ECU simulation for testing
- PCAN is well-supported; other hardware may need bridges

---

**Next:** [07 - Building a PCAN-like Device](./07-building-pcan-like-device.md)
