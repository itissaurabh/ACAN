# Tutorial 04: PCAN API Reference

## Overview

This tutorial provides a comprehensive reference for the PCAN-Basic API, including practical examples in C and Python. You'll learn to use the API for CAN communication, configuration, and diagnostics.

**Time Required:** 2-3 hours
**Difficulty:** Intermediate to Advanced
**Prerequisites:** C programming, Python basics, CAN fundamentals

---

## Table of Contents

1. [API Overview and Installation](#1-api-overview-and-installation)
2. [Data Types and Constants](#2-data-types-and-constants)
3. [Core Functions Reference](#3-core-functions-reference)
4. [CAN FD Functions](#4-can-fd-functions)
5. [Advanced Features](#5-advanced-features)
6. [Error Handling](#6-error-handling)
7. [Practical Examples](#7-practical-examples)
8. [Best Practices](#8-best-practices)

---

## 1. API Overview and Installation

### 1.1 API Architecture

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                        PCAN-Basic API Architecture                           │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                             │
│  Your Application                                                           │
│       │                                                                     │
│       ▼                                                                     │
│  ┌─────────────────────────────────────────────────────────────────────┐   │
│  │                      PCAN-Basic API                                  │   │
│  │                                                                      │   │
│  │  Language Bindings:                                                  │   │
│  │  ┌─────────┐ ┌─────────┐ ┌─────────┐ ┌─────────┐ ┌─────────┐       │   │
│  │  │ C/C++   │ │ Python  │ │ C#/.NET │ │  Java   │ │ Delphi  │       │   │
│  │  │ Header  │ │ Wrapper │ │ Wrapper │ │ Wrapper │ │ Wrapper │       │   │
│  │  └────┬────┘ └────┬────┘ └────┬────┘ └────┬────┘ └────┬────┘       │   │
│  │       └──────────┬┴───────────┴───────────┴───────────┘            │   │
│  │                  │                                                  │   │
│  │                  ▼                                                  │   │
│  │  ┌─────────────────────────────────────────────────────────────┐   │   │
│  │  │  Native Library                                              │   │   │
│  │  │  • Windows: PCANBasic.dll                                    │   │   │
│  │  │  • Linux:   libpcanbasic.so                                  │   │   │
│  │  │  • macOS:   libpcanbasic.dylib                               │   │   │
│  │  └─────────────────────────────────────────────────────────────┘   │   │
│  └───────────────────────────────────────────────────────────────────────┘ │
│                                  │                                          │
│                                  ▼                                          │
│  ┌─────────────────────────────────────────────────────────────────────┐   │
│  │                      System Driver                                   │   │
│  │  • Windows: pcan_usb.sys, pcan_pci.sys                             │   │
│  │  • Linux:   peak_usb.ko (kernel) + SocketCAN                        │   │
│  │  • macOS:   IOKit user-space driver                                 │   │
│  └─────────────────────────────────────────────────────────────────────┘   │
│                                                                             │
└─────────────────────────────────────────────────────────────────────────────┘
```

### 1.2 Installation

**Windows:**
```powershell
# Download from Peak Systems website
# https://www.peak-system.com/PCAN-Basic.239.0.html

# Or using the installer
# 1. Run PCAN-Basic_Setup.exe
# 2. Include in your project:
#    - PCANBasic.h (header)
#    - PCANBasic.lib (import library)
#    - PCANBasic.dll (runtime, in PATH or app directory)
```

**Linux:**
```bash
# Install PCAN driver and library
sudo apt-get install pcan-devel

# Or build from source
git clone https://github.com/peak-system/linux-pcan
cd linux-pcan
make
sudo make install

# Install Python wrapper
pip install python-can[pcan]

# Verify installation
lsmod | grep peak
# Should show: peak_usb
```

**macOS:**
```bash
# Install via Homebrew
brew install pcan-basic

# Or download from Peak Systems
# macOS uses user-space driver (no kext)
```

### 1.3 Quick Start Example

```c
// C Example: Send and Receive CAN Messages
#include <stdio.h>
#include "PCANBasic.h"

int main(void)
{
    TPCANStatus status;
    TPCANMsg msg;
    TPCANTimestamp timestamp;

    // Initialize PCAN-USB at 500 kbps
    status = CAN_Initialize(PCAN_USBBUS1, PCAN_BAUD_500K, 0, 0, 0);
    if (status != PCAN_ERROR_OK) {
        printf("Error initializing: 0x%X\n", status);
        return 1;
    }

    printf("PCAN initialized successfully\n");

    // Send a message
    msg.ID = 0x123;
    msg.MSGTYPE = PCAN_MESSAGE_STANDARD;
    msg.LEN = 8;
    msg.DATA[0] = 0x01;
    msg.DATA[1] = 0x02;
    msg.DATA[2] = 0x03;
    msg.DATA[3] = 0x04;
    msg.DATA[4] = 0x05;
    msg.DATA[5] = 0x06;
    msg.DATA[6] = 0x07;
    msg.DATA[7] = 0x08;

    status = CAN_Write(PCAN_USBBUS1, &msg);
    if (status == PCAN_ERROR_OK) {
        printf("Message sent: ID=0x%X\n", msg.ID);
    }

    // Receive messages (blocking with timeout)
    while (1) {
        status = CAN_Read(PCAN_USBBUS1, &msg, &timestamp);
        if (status == PCAN_ERROR_OK) {
            printf("[%u.%03u] ID: 0x%X  Data: ",
                   timestamp.millis, timestamp.micros,
                   msg.ID);
            for (int i = 0; i < msg.LEN; i++) {
                printf("%02X ", msg.DATA[i]);
            }
            printf("\n");
        } else if (status != PCAN_ERROR_QRCVEMPTY) {
            printf("Error reading: 0x%X\n", status);
            break;
        }
    }

    // Cleanup
    CAN_Uninitialize(PCAN_USBBUS1);
    return 0;
}
```

---

## 2. Data Types and Constants

### 2.1 Channel Handles (TPCANHandle)

```c
// USB Channels (0x51 - 0x5F)
#define PCAN_USBBUS1     0x51    // First USB interface
#define PCAN_USBBUS2     0x52    // Second USB interface
#define PCAN_USBBUS3     0x53
#define PCAN_USBBUS4     0x54
#define PCAN_USBBUS5     0x55
#define PCAN_USBBUS6     0x56
#define PCAN_USBBUS7     0x57
#define PCAN_USBBUS8     0x58
#define PCAN_USBBUS9     0x59
#define PCAN_USBBUS10    0x5A
#define PCAN_USBBUS11    0x5B
#define PCAN_USBBUS12    0x5C
#define PCAN_USBBUS13    0x5D
#define PCAN_USBBUS14    0x5E
#define PCAN_USBBUS15    0x5F
#define PCAN_USBBUS16    0x60

// PCI Channels (0x41 - 0x50)
#define PCAN_PCIBUS1     0x41
#define PCAN_PCIBUS2     0x42
// ... up to PCAN_PCIBUS16

// LAN Channels (0x801 - 0x8FF)
#define PCAN_LANBUS1     0x801
#define PCAN_LANBUS2     0x802
// ... up to PCAN_LANBUS16

// Special channel for "no channel"
#define PCAN_NONEBUS     0x00
```

### 2.2 Baudrate Constants (TPCANBaudrate)

```c
// Standard CAN Baudrates
#define PCAN_BAUD_1M     0x0014    // 1 MBit/s
#define PCAN_BAUD_800K   0x0016    // 800 kBit/s
#define PCAN_BAUD_500K   0x001C    // 500 kBit/s
#define PCAN_BAUD_250K   0x011C    // 250 kBit/s
#define PCAN_BAUD_125K   0x031C    // 125 kBit/s
#define PCAN_BAUD_100K   0x432F    // 100 kBit/s
#define PCAN_BAUD_95K    0xC34E    // 95.238 kBit/s
#define PCAN_BAUD_83K    0x852B    // 83.333 kBit/s
#define PCAN_BAUD_50K    0x472F    // 50 kBit/s
#define PCAN_BAUD_47K    0x1414    // 47.619 kBit/s
#define PCAN_BAUD_33K    0x8B2F    // 33.333 kBit/s
#define PCAN_BAUD_20K    0x532F    // 20 kBit/s
#define PCAN_BAUD_10K    0x672F    // 10 kBit/s
#define PCAN_BAUD_5K     0x7F7F    // 5 kBit/s

// Baudrate register encoding:
// Bits 15-8: BTR0 (prescaler, SJW)
// Bits 7-0:  BTR1 (TSEG1, TSEG2)
```

### 2.3 Message Types (TPCANMessageType)

```c
// Message type flags (combinable)
#define PCAN_MESSAGE_STANDARD    0x00  // Standard frame (11-bit ID)
#define PCAN_MESSAGE_RTR         0x01  // Remote transmission request
#define PCAN_MESSAGE_EXTENDED    0x02  // Extended frame (29-bit ID)
#define PCAN_MESSAGE_FD          0x04  // CAN FD frame
#define PCAN_MESSAGE_BRS         0x08  // Bit rate switch (FD)
#define PCAN_MESSAGE_ESI         0x10  // Error state indicator (FD)
#define PCAN_MESSAGE_ERRFRAME    0x40  // Error frame
#define PCAN_MESSAGE_STATUS      0x80  // Status message

// Examples:
// Standard data frame:  PCAN_MESSAGE_STANDARD
// Extended RTR frame:   PCAN_MESSAGE_EXTENDED | PCAN_MESSAGE_RTR
// CAN FD with BRS:      PCAN_MESSAGE_FD | PCAN_MESSAGE_BRS
```

### 2.4 Message Structures

```c
// Classic CAN Message
typedef struct {
    DWORD ID;           // CAN ID (11 or 29 bit)
    BYTE  MSGTYPE;      // Message type (TPCANMessageType)
    BYTE  LEN;          // Data length (0-8)
    BYTE  DATA[8];      // Data payload
} TPCANMsg;

// Timestamp
typedef struct {
    DWORD millis;           // Milliseconds
    WORD  millis_overflow;  // Overflow counter
    WORD  micros;           // Microseconds (0-999)
} TPCANTimestamp;

// CAN FD Message
typedef struct {
    DWORD ID;           // CAN ID
    BYTE  MSGTYPE;      // Message type
    BYTE  DLC;          // Data length code (0-15)
    BYTE  DATA[64];     // Data payload (up to 64 bytes)
} TPCANMsgFD;
```

### 2.5 Status Codes (TPCANStatus)

```c
// Success
#define PCAN_ERROR_OK            0x00000  // No error

// Transmit/Receive errors
#define PCAN_ERROR_XMTFULL       0x00001  // TX buffer full
#define PCAN_ERROR_OVERRUN       0x00002  // CAN overrun
#define PCAN_ERROR_BUSLIGHT      0x00004  // Error counter reached warning
#define PCAN_ERROR_BUSHEAVY      0x00008  // Error counter reached error passive
#define PCAN_ERROR_BUSWARNING    PCAN_ERROR_BUSHEAVY  // Alias
#define PCAN_ERROR_BUSPASSIVE    0x40000  // Error passive state
#define PCAN_ERROR_BUSOFF        0x00010  // Bus-off state

// Queue errors
#define PCAN_ERROR_QRCVEMPTY     0x00020  // Receive queue empty
#define PCAN_ERROR_QOVERRUN      0x00040  // Receive queue overrun
#define PCAN_ERROR_QXMTFULL      0x00080  // Transmit queue full

// Other errors
#define PCAN_ERROR_REGTEST       0x00100  // Hardware register test failed
#define PCAN_ERROR_NODRIVER      0x00200  // Driver not loaded
#define PCAN_ERROR_HWINUSE       0x00400  // Hardware in use
#define PCAN_ERROR_NETINUSE      0x00800  // Net in use
#define PCAN_ERROR_ILLHW         0x01400  // Invalid hardware handle
#define PCAN_ERROR_ILLNET        0x01800  // Invalid network handle
#define PCAN_ERROR_ILLCLIENT     0x01C00  // Invalid client handle
#define PCAN_ERROR_RESOURCE      0x02000  // Resource error
#define PCAN_ERROR_ILLPARAMTYPE  0x04000  // Invalid parameter type
#define PCAN_ERROR_ILLPARAMVAL   0x08000  // Invalid parameter value
#define PCAN_ERROR_UNKNOWN       0x10000  // Unknown error
#define PCAN_ERROR_ILLDATA       0x20000  // Invalid data
#define PCAN_ERROR_CAUTION       0x2000000 // Caution (operation completed with issues)
#define PCAN_ERROR_INITIALIZE    0x4000000 // Not initialized
#define PCAN_ERROR_ILLOPERATION  0x8000000 // Invalid operation
```

### 2.6 Parameters (TPCANParameter)

```c
// Device/Channel Information
#define PCAN_DEVICE_ID           0x01  // Device ID (read-only)
#define PCAN_DEVICE_NAME         0x02  // Device name string
#define PCAN_CHANNEL_VERSION     0x23  // Channel driver version
#define PCAN_CHANNEL_FEATURES    0x1F  // Supported features
#define PCAN_CHANNEL_CONDITION   0x24  // Channel status
#define PCAN_HARDWARE_NAME       0x25  // Hardware name

// Communication Parameters
#define PCAN_5VOLTS_POWER        0x03  // 5V output on/off
#define PCAN_RECEIVE_EVENT       0x04  // Receive event handle
#define PCAN_MESSAGE_FILTER      0x05  // Message filter
#define PCAN_API_VERSION         0x06  // API version string
#define PCAN_CHANNEL_IDENTIFYING 0x07  // LED flashing mode
#define PCAN_BITRATE_ADAPTING    0x08  // Automatic bitrate detection
#define PCAN_BITRATE_INFO        0x09  // Current bitrate info
#define PCAN_BITRATE_INFO_FD     0x0A  // CAN FD bitrate info
#define PCAN_BUSSPEED_NOMINAL    0x0B  // Nominal bus speed
#define PCAN_BUSSPEED_DATA       0x0C  // Data bus speed (CAN FD)
#define PCAN_IP_ADDRESS          0x0D  // IP address (LAN)

// Filtering
#define PCAN_ACCEPTANCE_FILTER_11BIT  0x0E  // 11-bit filter
#define PCAN_ACCEPTANCE_FILTER_29BIT  0x0F  // 29-bit filter

// Statistics
#define PCAN_IO_DIGITAL_CONFIGURATION  0x10
#define PCAN_IO_DIGITAL_VALUE          0x11
#define PCAN_IO_DIGITAL_SET            0x12
#define PCAN_IO_DIGITAL_CLEAR          0x13
#define PCAN_IO_ANALOG_VALUE           0x14

// Error counters
#define PCAN_RECEIVE_STATUS      0x15  // RX status
#define PCAN_CONTROLLER_NUMBER   0x16  // Controller number
#define PCAN_TRACE_LOCATION      0x17  // Trace file location
#define PCAN_TRACE_STATUS        0x18  // Trace status
#define PCAN_TRACE_SIZE          0x19  // Trace file size
#define PCAN_TRACE_CONFIGURE     0x1A  // Trace configuration

// Listen-only mode
#define PCAN_LISTEN_ONLY         0x1B  // Listen-only mode

// Extended parameters
#define PCAN_LOG_LOCATION        0x1C  // Log file location
#define PCAN_LOG_STATUS          0x1D  // Log status
#define PCAN_LOG_CONFIGURE       0x1E  // Log configuration
#define PCAN_LOG_TEXT            0x20  // Log text entry

// Interframe delay
#define PCAN_INTERFRAME_DELAY    0x21  // Delay between frames (µs)

// Allow error frames
#define PCAN_ALLOW_ERROR_FRAMES  0x22  // Receive error frames
#define PCAN_ALLOW_STATUS_FRAMES 0x26  // Receive status frames
#define PCAN_ALLOW_RTR_FRAMES    0x27  // Receive RTR frames
```

---

## 3. Core Functions Reference

### 3.1 CAN_Initialize

Initialize a CAN channel for communication.

```c
TPCANStatus CAN_Initialize(
    TPCANHandle Channel,       // Channel handle
    TPCANBaudrate Btr0Btr1,    // Baudrate (or 0 for custom)
    TPCANType HwType,          // Hardware type (0 for USB)
    DWORD IOPort,              // I/O port (0 for USB)
    WORD Interrupt             // Interrupt (0 for USB)
);

// USB Example:
TPCANStatus status = CAN_Initialize(
    PCAN_USBBUS1,    // First USB device
    PCAN_BAUD_500K,  // 500 kbps
    0, 0, 0          // Not used for USB
);

// Custom Bit Timing:
// For non-standard baudrates, use custom BTR values
// BTR0Btr1 = (BTR0 << 8) | BTR1
// BTR0: SJW[7:6], BRP[5:0]
// BTR1: SAM[7], TSEG2[6:4], TSEG1[3:0]

// Example: 125 kbps with 87.5% sample point
// BRP=15, SJW=1, TSEG1=11, TSEG2=2, SAM=0
WORD btr0 = (0 << 6) | 15;  // SJW=1, BRP=15
WORD btr1 = (0 << 7) | (2 << 4) | 11;  // SAM=0, TSEG2=2, TSEG1=11
TPCANBaudrate custom = (btr0 << 8) | btr1;
```

### 3.2 CAN_Uninitialize

Release channel resources.

```c
TPCANStatus CAN_Uninitialize(TPCANHandle Channel);

// Example:
CAN_Uninitialize(PCAN_USBBUS1);

// Uninitialize all channels:
CAN_Uninitialize(PCAN_NONEBUS);  // Special: all channels
```

### 3.3 CAN_Read

Read a CAN message from the receive queue.

```c
TPCANStatus CAN_Read(
    TPCANHandle Channel,         // Channel handle
    TPCANMsg* MessageBuffer,     // Message storage
    TPCANTimestamp* TimestampBuffer  // Timestamp (can be NULL)
);

// Example:
TPCANMsg msg;
TPCANTimestamp ts;

TPCANStatus status = CAN_Read(PCAN_USBBUS1, &msg, &ts);

if (status == PCAN_ERROR_OK) {
    printf("ID: 0x%X, DLC: %d, Data: ", msg.ID, msg.LEN);
    for (int i = 0; i < msg.LEN; i++)
        printf("%02X ", msg.DATA[i]);
    printf("\n");
    printf("Timestamp: %u.%03u ms\n", ts.millis, ts.micros);
}
else if (status == PCAN_ERROR_QRCVEMPTY) {
    // No messages available
}
else {
    // Error occurred
}
```

### 3.4 CAN_Write

Transmit a CAN message.

```c
TPCANStatus CAN_Write(
    TPCANHandle Channel,     // Channel handle
    TPCANMsg* MessageBuffer  // Message to send
);

// Example: Standard frame
TPCANMsg msg;
msg.ID = 0x123;
msg.MSGTYPE = PCAN_MESSAGE_STANDARD;
msg.LEN = 8;
memcpy(msg.DATA, "\x01\x02\x03\x04\x05\x06\x07\x08", 8);

CAN_Write(PCAN_USBBUS1, &msg);

// Example: Extended frame
msg.ID = 0x18FEF100;
msg.MSGTYPE = PCAN_MESSAGE_EXTENDED;
msg.LEN = 8;

CAN_Write(PCAN_USBBUS1, &msg);

// Example: RTR frame (request)
msg.ID = 0x200;
msg.MSGTYPE = PCAN_MESSAGE_STANDARD | PCAN_MESSAGE_RTR;
msg.LEN = 8;  // Requested length

CAN_Write(PCAN_USBBUS1, &msg);
```

### 3.5 CAN_GetStatus

Get the current bus status.

```c
TPCANStatus CAN_GetStatus(TPCANHandle Channel);

// Example:
TPCANStatus status = CAN_GetStatus(PCAN_USBBUS1);

if (status == PCAN_ERROR_OK)
    printf("Bus OK\n");
else if (status & PCAN_ERROR_BUSOFF)
    printf("Bus-off state!\n");
else if (status & PCAN_ERROR_BUSPASSIVE)
    printf("Error passive\n");
else if (status & PCAN_ERROR_BUSWARNING)
    printf("Error warning\n");
```

### 3.6 CAN_Reset

Reset the CAN controller (recovers from bus-off).

```c
TPCANStatus CAN_Reset(TPCANHandle Channel);

// Example: Recover from bus-off
if (CAN_GetStatus(PCAN_USBBUS1) & PCAN_ERROR_BUSOFF) {
    printf("Attempting bus-off recovery...\n");
    CAN_Reset(PCAN_USBBUS1);
}
```

### 3.7 CAN_FilterMessages

Configure message filtering.

```c
TPCANStatus CAN_FilterMessages(
    TPCANHandle Channel,  // Channel handle
    DWORD FromID,         // Start of ID range
    DWORD ToID,           // End of ID range
    TPCANMode Mode        // Filter mode
);

// Modes:
#define PCAN_MODE_STANDARD  0x01  // 11-bit IDs
#define PCAN_MODE_EXTENDED  0x02  // 29-bit IDs

// Example: Accept only IDs 0x100 to 0x1FF
CAN_FilterMessages(PCAN_USBBUS1, 0x100, 0x1FF, PCAN_MODE_STANDARD);

// Example: Accept all messages (open filter)
CAN_FilterMessages(PCAN_USBBUS1, 0, 0x7FF, PCAN_MODE_STANDARD);
CAN_FilterMessages(PCAN_USBBUS1, 0, 0x1FFFFFFF, PCAN_MODE_EXTENDED);

// Example: Block all messages (close filter)
// (Initialize opens filters by default, use SetValue to close)
```

### 3.8 CAN_GetValue

Read a parameter value.

```c
TPCANStatus CAN_GetValue(
    TPCANHandle Channel,       // Channel handle
    TPCANParameter Parameter,  // Parameter ID
    void* Buffer,              // Value storage
    DWORD BufferLength         // Buffer size
);

// Example: Get API version
char version[256];
CAN_GetValue(PCAN_NONEBUS, PCAN_API_VERSION, version, 256);
printf("API Version: %s\n", version);

// Example: Get device name
char devname[256];
CAN_GetValue(PCAN_USBBUS1, PCAN_HARDWARE_NAME, devname, 256);
printf("Device: %s\n", devname);

// Example: Check channel condition
DWORD condition;
CAN_GetValue(PCAN_USBBUS1, PCAN_CHANNEL_CONDITION, &condition, sizeof(condition));
// 0 = unavailable, 1 = available, 2 = occupied

// Example: Get receive event handle (Windows)
HANDLE event;
CAN_GetValue(PCAN_USBBUS1, PCAN_RECEIVE_EVENT, &event, sizeof(event));
```

### 3.9 CAN_SetValue

Set a parameter value.

```c
TPCANStatus CAN_SetValue(
    TPCANHandle Channel,       // Channel handle
    TPCANParameter Parameter,  // Parameter ID
    void* Buffer,              // Value to set
    DWORD BufferLength         // Buffer size
);

// Example: Enable listen-only mode
DWORD listenOnly = PCAN_PARAMETER_ON;
CAN_SetValue(PCAN_USBBUS1, PCAN_LISTEN_ONLY, &listenOnly, sizeof(listenOnly));

// Example: Set interframe delay (microseconds)
DWORD delay = 100;  // 100 µs between frames
CAN_SetValue(PCAN_USBBUS1, PCAN_INTERFRAME_DELAY, &delay, sizeof(delay));

// Example: Enable error frame reception
DWORD allowErrors = PCAN_PARAMETER_ON;
CAN_SetValue(PCAN_USBBUS1, PCAN_ALLOW_ERROR_FRAMES, &allowErrors, sizeof(allowErrors));

// Example: Flash LED for identification
DWORD identify = PCAN_PARAMETER_ON;
CAN_SetValue(PCAN_USBBUS1, PCAN_CHANNEL_IDENTIFYING, &identify, sizeof(identify));
```

---

## 4. CAN FD Functions

### 4.1 CAN_InitializeFD

Initialize for CAN FD operation.

```c
TPCANStatus CAN_InitializeFD(
    TPCANHandle Channel,     // Channel handle
    TPCANBitrateFD BitrateFD // Bitrate string
);

// Bitrate string format:
// "f_clock=CLOCK,nom_brp=BRP,nom_tseg1=TSEG1,nom_tseg2=TSEG2,nom_sjw=SJW,
//  data_brp=BRP,data_tseg1=TSEG1,data_tseg2=TSEG2,data_sjw=SJW"

// Example: 500 kbps nominal, 2 Mbps data
char *bitrate_fd =
    "f_clock=80000000,"      // 80 MHz clock
    "nom_brp=10,"            // Nominal prescaler
    "nom_tseg1=12,"          // Nominal TSEG1
    "nom_tseg2=3,"           // Nominal TSEG2
    "nom_sjw=1,"             // Nominal SJW
    "data_brp=4,"            // Data prescaler
    "data_tseg1=7,"          // Data TSEG1
    "data_tseg2=2,"          // Data TSEG2
    "data_sjw=1";            // Data SJW

CAN_InitializeFD(PCAN_USBBUS1, bitrate_fd);
```

### 4.2 CAN_ReadFD

Read a CAN FD message.

```c
TPCANStatus CAN_ReadFD(
    TPCANHandle Channel,
    TPCANMsgFD* MessageBuffer,
    UINT64* TimestampBuffer     // 64-bit timestamp (µs)
);

// Example:
TPCANMsgFD msg;
UINT64 timestamp;

TPCANStatus status = CAN_ReadFD(PCAN_USBBUS1, &msg, &timestamp);

if (status == PCAN_ERROR_OK) {
    // Get actual data length from DLC
    int len = DLCToDataLength(msg.DLC);  // Helper function

    printf("ID: 0x%X, DLC: %d, Length: %d\n", msg.ID, msg.DLC, len);

    if (msg.MSGTYPE & PCAN_MESSAGE_FD)
        printf("CAN FD frame\n");
    if (msg.MSGTYPE & PCAN_MESSAGE_BRS)
        printf("Bit rate switch active\n");
}

// DLC to length mapping for CAN FD
int DLCToDataLength(BYTE dlc) {
    static const int lengths[] = {0,1,2,3,4,5,6,7,8,12,16,20,24,32,48,64};
    return (dlc <= 15) ? lengths[dlc] : 64;
}
```

### 4.3 CAN_WriteFD

Transmit a CAN FD message.

```c
TPCANStatus CAN_WriteFD(
    TPCANHandle Channel,
    TPCANMsgFD* MessageBuffer
);

// Example: Send 24-byte CAN FD message with BRS
TPCANMsgFD msg;
msg.ID = 0x123;
msg.MSGTYPE = PCAN_MESSAGE_EXTENDED | PCAN_MESSAGE_FD | PCAN_MESSAGE_BRS;
msg.DLC = 11;  // DLC=11 means 20 bytes in CAN FD

memset(msg.DATA, 0, 64);
for (int i = 0; i < 20; i++)
    msg.DATA[i] = i;

CAN_WriteFD(PCAN_USBBUS1, &msg);
```

---

## 5. Advanced Features

### 5.1 Event-Driven Reception (Windows)

```c
#include <windows.h>
#include "PCANBasic.h"

void event_driven_receive(void)
{
    // Get receive event handle
    HANDLE rxEvent;
    CAN_GetValue(PCAN_USBBUS1, PCAN_RECEIVE_EVENT, &rxEvent, sizeof(rxEvent));

    while (1) {
        // Wait for event (timeout 1000ms)
        DWORD result = WaitForSingleObject(rxEvent, 1000);

        if (result == WAIT_OBJECT_0) {
            // Messages available - read all
            TPCANMsg msg;
            TPCANTimestamp ts;

            while (CAN_Read(PCAN_USBBUS1, &msg, &ts) == PCAN_ERROR_OK) {
                process_message(&msg, &ts);
            }
        }
        else if (result == WAIT_TIMEOUT) {
            // No messages in timeout period
        }
    }
}
```

### 5.2 Trace Recording

```c
void setup_trace(const char* filename)
{
    // Set trace file location
    CAN_SetValue(PCAN_USBBUS1, PCAN_TRACE_LOCATION, (void*)filename,
                 strlen(filename) + 1);

    // Configure trace (segmented files)
    DWORD config = TRACE_FILE_SEGMENTED | TRACE_FILE_DATE | TRACE_FILE_TIME;
    CAN_SetValue(PCAN_USBBUS1, PCAN_TRACE_CONFIGURE, &config, sizeof(config));

    // Set maximum size (MB)
    DWORD size = 100;  // 100 MB
    CAN_SetValue(PCAN_USBBUS1, PCAN_TRACE_SIZE, &size, sizeof(size));

    // Start tracing
    DWORD status = PCAN_PARAMETER_ON;
    CAN_SetValue(PCAN_USBBUS1, PCAN_TRACE_STATUS, &status, sizeof(status));
}

void stop_trace(void)
{
    DWORD status = PCAN_PARAMETER_OFF;
    CAN_SetValue(PCAN_USBBUS1, PCAN_TRACE_STATUS, &status, sizeof(status));
}
```

### 5.3 Logging

```c
void setup_logging(const char* path)
{
    // Set log location
    CAN_SetValue(PCAN_NONEBUS, PCAN_LOG_LOCATION, (void*)path, strlen(path) + 1);

    // Configure logging
    DWORD config = LOG_FUNCTION_ENTRY | LOG_FUNCTION_LEAVE |
                   LOG_FUNCTION_WRITE | LOG_FUNCTION_READ;
    CAN_SetValue(PCAN_NONEBUS, PCAN_LOG_CONFIGURE, &config, sizeof(config));

    // Enable logging
    DWORD status = PCAN_PARAMETER_ON;
    CAN_SetValue(PCAN_NONEBUS, PCAN_LOG_STATUS, &status, sizeof(status));
}

void log_custom_message(const char* text)
{
    CAN_SetValue(PCAN_NONEBUS, PCAN_LOG_TEXT, (void*)text, strlen(text) + 1);
}
```

### 5.4 Acceptance Filtering (Hardware)

```c
void setup_hardware_filter(void)
{
    // 11-bit acceptance filter
    // Format: AccCode (4 bytes) + AccMask (4 bytes)
    // Bits that are 0 in mask must match code

    UINT64 filter11;
    DWORD accCode = 0x100;       // Accept ID 0x1XX
    DWORD accMask = 0x700;       // Check bits 10-8 only

    filter11 = ((UINT64)accMask << 32) | accCode;
    CAN_SetValue(PCAN_USBBUS1, PCAN_ACCEPTANCE_FILTER_11BIT,
                 &filter11, sizeof(filter11));

    // 29-bit acceptance filter
    UINT64 filter29;
    accCode = 0x18FE0000;
    accMask = 0x1FFF0000;        // Check PGN only

    filter29 = ((UINT64)accMask << 32) | accCode;
    CAN_SetValue(PCAN_USBBUS1, PCAN_ACCEPTANCE_FILTER_29BIT,
                 &filter29, sizeof(filter29));
}
```

---

## 6. Error Handling

### 6.1 Error Code Interpretation

```c
void handle_error(TPCANStatus status)
{
    // Get error text
    char errorText[256];
    CAN_GetErrorText(status, 0x09, errorText);  // 0x09 = English
    printf("Error: %s (0x%X)\n", errorText, status);

    // Handle specific errors
    if (status & PCAN_ERROR_BUSOFF) {
        printf("Bus-off detected - attempting recovery\n");
        CAN_Reset(PCAN_USBBUS1);
    }
    else if (status & PCAN_ERROR_BUSPASSIVE) {
        printf("Error passive - check wiring/termination\n");
    }
    else if (status & PCAN_ERROR_QOVERRUN) {
        printf("Receive overrun - increase read rate\n");
    }
    else if (status == PCAN_ERROR_XMTFULL) {
        printf("TX buffer full - reduce send rate\n");
    }
}
```

### 6.2 CAN_GetErrorText

```c
TPCANStatus CAN_GetErrorText(
    TPCANStatus Error,      // Error code
    WORD Language,          // Language code
    LPSTR Buffer            // Text output
);

// Language codes:
// 0x00 = Neutral
// 0x09 = English
// 0x07 = German
// 0x09 = English (default)
// 0x0C = French
// 0x10 = Italian
// 0x0A = Spanish
// 0x13 = Dutch

// Example:
char text[256];
CAN_GetErrorText(PCAN_ERROR_BUSOFF, 0x09, text);
printf("Error: %s\n", text);  // "The CAN controller is in bus-off state"
```

### 6.3 Comprehensive Error Handler

```c
typedef struct {
    TPCANStatus code;
    const char* name;
    const char* action;
} ErrorInfo;

static const ErrorInfo errorTable[] = {
    {PCAN_ERROR_OK, "OK", "None"},
    {PCAN_ERROR_XMTFULL, "TX Full", "Wait or reduce rate"},
    {PCAN_ERROR_OVERRUN, "Overrun", "Increase buffer/read rate"},
    {PCAN_ERROR_BUSLIGHT, "Bus Warning", "Check connections"},
    {PCAN_ERROR_BUSHEAVY, "Error Passive", "Check termination"},
    {PCAN_ERROR_BUSOFF, "Bus Off", "Reset and check bus"},
    {PCAN_ERROR_QRCVEMPTY, "RX Empty", "Wait for messages"},
    {PCAN_ERROR_QOVERRUN, "RX Overflow", "Increase read rate"},
    {PCAN_ERROR_QXMTFULL, "TX Queue Full", "Wait before send"},
    {PCAN_ERROR_NODRIVER, "No Driver", "Install PCAN driver"},
    {PCAN_ERROR_HWINUSE, "HW In Use", "Close other apps"},
    {PCAN_ERROR_INITIALIZE, "Not Init", "Call CAN_Initialize"},
    {0, NULL, NULL}
};

void detailed_error_handler(TPCANStatus status)
{
    for (int i = 0; errorTable[i].name != NULL; i++) {
        if (status & errorTable[i].code || status == errorTable[i].code) {
            printf("Error: %s - %s\n",
                   errorTable[i].name,
                   errorTable[i].action);
            return;
        }
    }
    printf("Unknown error: 0x%X\n", status);
}
```

---

## 7. Practical Examples

### 7.1 Complete C Application

```c
// pcan_monitor.c - Complete CAN monitoring application
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#define Sleep(ms) usleep((ms)*1000)
#endif

#include "PCANBasic.h"

static volatile int running = 1;

void signal_handler(int sig) {
    running = 0;
}

void print_message(TPCANMsg* msg, TPCANTimestamp* ts)
{
    printf("[%u.%03u] ", ts->millis, ts->micros);

    if (msg->MSGTYPE & PCAN_MESSAGE_EXTENDED)
        printf("0x%08X ", msg->ID);
    else
        printf("0x%03X      ", msg->ID);

    if (msg->MSGTYPE & PCAN_MESSAGE_RTR) {
        printf("RTR DLC=%d\n", msg->LEN);
    } else {
        printf("[%d] ", msg->LEN);
        for (int i = 0; i < msg->LEN; i++)
            printf("%02X ", msg->DATA[i]);
        printf("\n");
    }
}

int main(int argc, char* argv[])
{
    TPCANHandle channel = PCAN_USBBUS1;
    TPCANBaudrate baudrate = PCAN_BAUD_500K;
    TPCANStatus status;

    // Parse arguments
    if (argc > 1) {
        if (strcmp(argv[1], "250k") == 0)
            baudrate = PCAN_BAUD_250K;
        else if (strcmp(argv[1], "1m") == 0)
            baudrate = PCAN_BAUD_1M;
    }

    // Setup signal handler
    signal(SIGINT, signal_handler);

    // Print API version
    char version[256];
    CAN_GetValue(PCAN_NONEBUS, PCAN_API_VERSION, version, sizeof(version));
    printf("PCAN-Basic API Version: %s\n", version);

    // Initialize
    status = CAN_Initialize(channel, baudrate, 0, 0, 0);
    if (status != PCAN_ERROR_OK) {
        char error[256];
        CAN_GetErrorText(status, 0x09, error);
        printf("Init failed: %s\n", error);
        return 1;
    }

    // Print device info
    char hwname[256];
    CAN_GetValue(channel, PCAN_HARDWARE_NAME, hwname, sizeof(hwname));
    printf("Device: %s\n", hwname);
    printf("Monitoring... (Ctrl+C to stop)\n\n");

    // Main loop
    TPCANMsg msg;
    TPCANTimestamp ts;
    int msgCount = 0;

    while (running) {
        status = CAN_Read(channel, &msg, &ts);

        if (status == PCAN_ERROR_OK) {
            print_message(&msg, &ts);
            msgCount++;
        }
        else if (status == PCAN_ERROR_QRCVEMPTY) {
            Sleep(1);  // No message, brief delay
        }
        else {
            // Check for bus errors
            if (status & PCAN_ERROR_BUSOFF) {
                printf("Bus-off! Attempting recovery...\n");
                CAN_Reset(channel);
                Sleep(100);
            }
        }
    }

    printf("\nReceived %d messages\n", msgCount);

    // Cleanup
    CAN_Uninitialize(channel);
    return 0;
}
```

### 7.2 Python Example

```python
#!/usr/bin/env python3
"""
pcan_example.py - PCAN-Basic Python example
"""

from ctypes import *
import time
import sys

# Load library
if sys.platform == 'win32':
    pcan = windll.LoadLibrary("PCANBasic.dll")
else:
    pcan = cdll.LoadLibrary("libpcanbasic.so")

# Constants
PCAN_USBBUS1 = 0x51
PCAN_BAUD_500K = 0x001C
PCAN_ERROR_OK = 0
PCAN_ERROR_QRCVEMPTY = 0x20
PCAN_MESSAGE_STANDARD = 0x00
PCAN_MESSAGE_EXTENDED = 0x02

# Structures
class TPCANMsg(Structure):
    _fields_ = [
        ("ID", c_uint32),
        ("MSGTYPE", c_uint8),
        ("LEN", c_uint8),
        ("DATA", c_uint8 * 8)
    ]

class TPCANTimestamp(Structure):
    _fields_ = [
        ("millis", c_uint32),
        ("millis_overflow", c_uint16),
        ("micros", c_uint16)
    ]

def initialize(channel=PCAN_USBBUS1, baudrate=PCAN_BAUD_500K):
    """Initialize PCAN channel"""
    status = pcan.CAN_Initialize(channel, baudrate, 0, 0, 0)
    if status != PCAN_ERROR_OK:
        raise Exception(f"Initialize failed: 0x{status:X}")
    print(f"PCAN initialized on channel 0x{channel:X}")
    return channel

def uninitialize(channel):
    """Release PCAN channel"""
    pcan.CAN_Uninitialize(channel)
    print("PCAN uninitialized")

def send_message(channel, can_id, data, extended=False):
    """Send a CAN message"""
    msg = TPCANMsg()
    msg.ID = can_id
    msg.MSGTYPE = PCAN_MESSAGE_EXTENDED if extended else PCAN_MESSAGE_STANDARD
    msg.LEN = len(data)
    for i, b in enumerate(data[:8]):
        msg.DATA[i] = b

    status = pcan.CAN_Write(channel, byref(msg))
    if status != PCAN_ERROR_OK:
        raise Exception(f"Write failed: 0x{status:X}")
    print(f"Sent: ID=0x{can_id:X} Data={bytes(msg.DATA[:msg.LEN]).hex()}")

def receive_message(channel, timeout_ms=1000):
    """Receive a CAN message (blocking with timeout)"""
    msg = TPCANMsg()
    ts = TPCANTimestamp()

    start = time.time()
    while (time.time() - start) * 1000 < timeout_ms:
        status = pcan.CAN_Read(channel, byref(msg), byref(ts))

        if status == PCAN_ERROR_OK:
            return {
                'id': msg.ID,
                'type': msg.MSGTYPE,
                'dlc': msg.LEN,
                'data': bytes(msg.DATA[:msg.LEN]),
                'timestamp': ts.millis + ts.micros / 1000.0
            }
        elif status == PCAN_ERROR_QRCVEMPTY:
            time.sleep(0.001)  # 1ms delay
        else:
            raise Exception(f"Read failed: 0x{status:X}")

    return None  # Timeout

def monitor(channel, duration_s=10):
    """Monitor CAN bus for specified duration"""
    print(f"Monitoring for {duration_s} seconds...")
    start = time.time()
    count = 0

    while time.time() - start < duration_s:
        msg = receive_message(channel, timeout_ms=100)
        if msg:
            id_str = f"0x{msg['id']:08X}" if msg['type'] & PCAN_MESSAGE_EXTENDED else f"0x{msg['id']:03X}"
            print(f"[{msg['timestamp']:10.3f}] {id_str} [{msg['dlc']}] {msg['data'].hex()}")
            count += 1

    print(f"Received {count} messages")

# Main
if __name__ == "__main__":
    channel = initialize()

    try:
        # Send a test message
        send_message(channel, 0x123, [0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08])

        # Monitor bus
        monitor(channel, duration_s=30)

    except KeyboardInterrupt:
        print("\nInterrupted")
    finally:
        uninitialize(channel)
```

### 7.3 Python with python-can Library

```python
#!/usr/bin/env python3
"""
pcan_pythoncan.py - Using python-can library with PCAN
pip install python-can
"""

import can
import time

def main():
    # Create PCAN bus interface
    bus = can.interface.Bus(
        channel='PCAN_USBBUS1',
        bustype='pcan',
        bitrate=500000
    )

    print(f"Connected to {bus.channel_info}")

    try:
        # Send a message
        msg = can.Message(
            arbitration_id=0x123,
            data=[0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08],
            is_extended_id=False
        )
        bus.send(msg)
        print(f"Sent: {msg}")

        # Receive messages
        print("Receiving messages...")
        while True:
            msg = bus.recv(timeout=1.0)
            if msg:
                print(f"[{msg.timestamp:.6f}] "
                      f"{'0x{:08X}'.format(msg.arbitration_id) if msg.is_extended_id else '0x{:03X}'.format(msg.arbitration_id)} "
                      f"[{msg.dlc}] {msg.data.hex()}")

    except KeyboardInterrupt:
        print("\nStopping...")

    finally:
        bus.shutdown()

if __name__ == "__main__":
    main()
```

---

## 8. Best Practices

### 8.1 Initialization Checklist

```c
// Best practice initialization sequence
TPCANStatus safe_initialize(TPCANHandle channel, TPCANBaudrate baud)
{
    TPCANStatus status;

    // 1. Check if channel is available
    DWORD condition;
    status = CAN_GetValue(channel, PCAN_CHANNEL_CONDITION,
                          &condition, sizeof(condition));
    if (condition == PCAN_CHANNEL_OCCUPIED) {
        // Try to uninitialize first (in case of crash recovery)
        CAN_Uninitialize(channel);
    }

    // 2. Initialize
    status = CAN_Initialize(channel, baud, 0, 0, 0);
    if (status != PCAN_ERROR_OK)
        return status;

    // 3. Reset to ensure clean state
    CAN_Reset(channel);

    // 4. Open message filters (accept all by default)
    CAN_FilterMessages(channel, 0, 0x7FF, PCAN_MODE_STANDARD);
    CAN_FilterMessages(channel, 0, 0x1FFFFFFF, PCAN_MODE_EXTENDED);

    // 5. Check bus status
    status = CAN_GetStatus(channel);
    if (status & (PCAN_ERROR_BUSOFF | PCAN_ERROR_BUSHEAVY)) {
        printf("Warning: Bus has errors on init\n");
    }

    return PCAN_ERROR_OK;
}
```

### 8.2 Efficient Message Reception

```c
// High-performance receive loop
void efficient_receive_loop(TPCANHandle channel)
{
    TPCANMsg msgBuffer[100];  // Batch buffer
    TPCANTimestamp tsBuffer[100];
    TPCANStatus status;
    int batchCount = 0;

    while (running) {
        // Read in batches
        batchCount = 0;
        do {
            status = CAN_Read(channel, &msgBuffer[batchCount],
                             &tsBuffer[batchCount]);
            if (status == PCAN_ERROR_OK) {
                batchCount++;
            }
        } while (status == PCAN_ERROR_OK && batchCount < 100);

        // Process batch
        if (batchCount > 0) {
            process_batch(msgBuffer, tsBuffer, batchCount);
        } else {
            // No messages - yield CPU
#ifdef _WIN32
            Sleep(1);
#else
            usleep(100);  // 100µs
#endif
        }
    }
}
```

### 8.3 Thread-Safe Usage

```c
// Thread-safe wrapper (basic example)
#include <pthread.h>

static pthread_mutex_t pcan_mutex = PTHREAD_MUTEX_INITIALIZER;

TPCANStatus thread_safe_read(TPCANHandle channel, TPCANMsg* msg,
                             TPCANTimestamp* ts)
{
    pthread_mutex_lock(&pcan_mutex);
    TPCANStatus status = CAN_Read(channel, msg, ts);
    pthread_mutex_unlock(&pcan_mutex);
    return status;
}

TPCANStatus thread_safe_write(TPCANHandle channel, TPCANMsg* msg)
{
    pthread_mutex_lock(&pcan_mutex);
    TPCANStatus status = CAN_Write(channel, msg);
    pthread_mutex_unlock(&pcan_mutex);
    return status;
}
```

### 8.4 Resource Cleanup

```c
// Proper cleanup with atexit
static TPCANHandle initialized_channels[16];
static int num_channels = 0;

void cleanup_all_channels(void)
{
    for (int i = 0; i < num_channels; i++) {
        CAN_Uninitialize(initialized_channels[i]);
    }
    num_channels = 0;
}

void register_channel(TPCANHandle channel)
{
    if (num_channels < 16) {
        initialized_channels[num_channels++] = channel;
    }
    // Register cleanup on first channel
    if (num_channels == 1) {
        atexit(cleanup_all_channels);
    }
}
```

---

## Summary

This tutorial covered the complete PCAN-Basic API:

1. **API architecture** - Library structure and installation
2. **Data types** - Messages, timestamps, status codes
3. **Core functions** - Initialize, read, write, filter, status
4. **CAN FD** - Extended functions for CAN FD operation
5. **Advanced features** - Events, tracing, logging, filters
6. **Error handling** - Status interpretation and recovery
7. **Practical examples** - Complete C and Python applications
8. **Best practices** - Efficient and safe API usage

**Key Takeaways:**

- Always check return status from all API calls
- Use hardware filtering to reduce CPU load
- Initialize properly and clean up on exit
- Handle bus errors gracefully with recovery

---

**Next:** [05 - CAN Errors and Error Handling](./05-can-errors-and-handling.md)
