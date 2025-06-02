# ACAN Usage Guide for Linux Systems

This guide provides detailed instructions for utilizing the ACAN system on Linux platforms. It also highlights its compatibility with the `can-utils` package, enabling seamless integration with CAN (Controller Area Network) devices.

## Installation Prerequisites

Before proceeding, ensure that the required Python dependencies are installed. Execute the following commands in your terminal:

```
pip3 install -r requirements.txt
```

```
chmod +x acan_run.sh
```

## Running the ACAN Script

The provided shell script, `acan_run.sh`, is designed to initialize and manage the UART-to-CAN bridge on Linux systems. It automatically detects the USB serial port and establishes a connection.

To execute the script, run:

```bash
./acan_run.sh
```

> **Important**:  
> This script must remain active in the terminal or run in the background to ensure the device operates correctly. Once active, the ACAN system integrates with `can-utils` and functions like any other SocketCAN device. The designated socket for ACAN is `acan0`.

## Using CAN Utilities with ACAN

### Receiving Messages

To monitor incoming CAN messages, use the following command:

```bash
candump acan0
```

### Sending Messages

To transmit a CAN message, execute:

```bash
cansend acan0 19C#1122334455667788
```

Replace `19C#1122334455667788` with the desired CAN ID and data payload.

## Additional Notes

- Ensure that the USB serial device is properly connected before running the script.  
- Familiarize yourself with the [can-utils](https://github.com/linux-can/can-utils?tab=readme-ov-file#socketcan-userspace-utilities-and-tools) documentation for advanced usage and troubleshooting.