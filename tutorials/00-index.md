# ACAN Tutorial Series - Index

## Overview

Welcome to the comprehensive ACAN tutorial series. This documentation is designed for embedded systems engineers with experience in CAN bus communication, Python/C programming, and microcontroller development (especially STM32).

**Target Audience:** Post-graduate electronics engineers with 4+ years of embedded systems experience who understand REST APIs, have worked with STM32 and CAN interfaces, and know CAN basics.

## Learning Objectives

After completing this tutorial series, you will be able to:

1. **Understand the ACAN Repository** - Navigate and contribute to the codebase effectively
2. **Master PCAN and CAN Analyzers** - Understand how Peak PCAN devices work and the APIs they provide
3. **Implement CAN Error Handling** - Debug CAN communication issues effectively
4. **Build Your Own PCAN-like Device** - Design and implement a CAN analyzer from scratch
5. **Integrate with Industry Tools** - Use tools like Busmaster for professional CAN analysis

---

## Tutorial Series Structure

### Part 1: Foundation & Codebase Understanding

| Tutorial | Description | Duration |
|----------|-------------|----------|
| [01 - Code Deep Dive](./01-code-deep-dive.md) | Complete walkthrough of the ACAN repository architecture, firmware, and utilities | 2-3 hours |
| [02 - CAN Fundamentals Review](./02-can-fundamentals-review.md) | Advanced CAN concepts relevant to analyzer development | 1 hour |

### Part 2: CAN Analyzer Ecosystem

| Tutorial | Description | Duration |
|----------|-------------|----------|
| [03 - PCAN and CAN Analyzers](./03-pcan-and-can-analyzers.md) | Deep dive into Peak PCAN architecture, comparison with other analyzers | 2 hours |
| [04 - PCAN API Reference](./04-pcan-api-reference.md) | Complete PCAN-Basic API documentation with examples | 2-3 hours |
| [05 - CAN Errors and Handling](./05-can-errors-and-handling.md) | Comprehensive CAN error taxonomy and debugging strategies | 2 hours |

### Part 3: Integration & Development

| Tutorial | Description | Duration |
|----------|-------------|----------|
| [06 - Busmaster Integration](./06-busmaster-integration.md) | Step-by-step guide to using Busmaster with PCAN and ACAN | 1-2 hours |
| [07 - Building PCAN-like Device](./07-building-pcan-like-device.md) | Hardware and firmware design for custom CAN analyzer | 4-6 hours |
| [08 - Contributing Guide](./08-contributing-guide.md) | How to contribute to ACAN - coding standards, PR process | 1 hour |

---

## Prerequisites

### Required Knowledge
- **CAN Protocol:** Understand frames, arbitration, bit timing, error handling basics
- **Embedded C:** Proficient in peripheral programming (UART, SPI, GPIO, Timers, DMA)
- **Python:** Comfortable with serial communication, sockets, and asyncio
- **Version Control:** Git basics (clone, branch, commit, push, pull requests)

### Recommended Tools
- **Hardware:** Any CAN interface (PCAN-USB, ACAN, or CAN-enabled MCU)
- **Software:**
  - Python 3.8+ with pip
  - ARM GCC Toolchain (for firmware development)
  - CMake 3.16+
  - Serial terminal (minicom, PuTTY, or screen)
  - Busmaster or similar CAN analysis tool

### Development Environment Setup

```bash
# Clone the ACAN repository
git clone https://github.com/example/ACAN.git
cd ACAN

# Install Python dependencies
pip install -r Utilities/universal/requirements.txt

# For Linux users, install SocketCAN tools
sudo apt install can-utils

# Verify installation
python3 --version  # Should be 3.8+
arm-none-eabi-gcc --version  # For firmware compilation
```

---

## Quick Reference

### ACAN Hardware Specifications
| Parameter | Value |
|-----------|-------|
| MCU | Infineon CYT2B75CAE (Cortex-M4 + M0+) |
| CAN Baudrate | 500 kbps |
| UART Baudrate | 1 Mbps |
| USB Interface | USB-to-UART bridge |
| Power | 5V USB |

### Key File Locations
```
ACAN/
├── Firmware/app/src_m4/          # Main firmware source
├── Utilities/universal/          # Cross-platform Python tools
├── Utilities/linux/              # Linux SocketCAN integration
└── Hardware/                     # Schematic and PCB files
```

### Common Commands
```bash
# Start the ACAN server
python3 acan_server.py -p /dev/ttyUSB0

# Send a CAN message
python3 acan_send.py 0x19C 01 02 03 04 05 06

# Receive CAN messages
python3 acan_recv.py

# Linux: Start SocketCAN bridge
bash acan_run.sh
```

---

## How to Use This Documentation

1. **Sequential Learning:** Follow tutorials in order for comprehensive understanding
2. **Reference Mode:** Jump to specific tutorials for targeted information
3. **Hands-On Practice:** Each tutorial includes practical exercises - do them!
4. **Code Examples:** All code examples are tested and can be run directly

---

## Feedback and Contributions

Found an error or have suggestions? Please:
1. Open an issue on the GitHub repository
2. Submit a pull request with corrections
3. See [08 - Contributing Guide](./08-contributing-guide.md) for contribution guidelines

---

**Next:** [01 - Code Deep Dive](./01-code-deep-dive.md)
