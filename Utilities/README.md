# ACAN Utilities

Welcome to the ACAN Utilities respository! This repository provides a comprehensive set of tools and scripts to facilitate seamless communication between the host system and CAN (Controller Area Network) devices. The utilities are designed to support multiple operating systems, ensuring flexibility and cross-platform compatibility.

## Purpose

The ACAN Utilities enable users to bridge UART and CAN interfaces, monitor and transmit CAN messages, and decode CAN data efficiently. Depending on your operating system and specific use case, the repository offers tailored scripts and instructions.

## Getting Started

To get started, refer to the appropriate guide based on your operating system and usage requirements:

- **Linux Systems**:  
  If you are using a Linux system and need to set up the UART-to-CAN bridge, refer to the [Linux Usage Guide](linux/README.md). This guide is particularly helpful if you plan to use `can-utils` operations, as it integrates seamlessly with the SocketCAN interface.

- **Cross-Platform Usage**:  
  For a universal solution that works across Linux, Windows, and macOS, refer to the [Cross-Platform Usage Guide](universal/README.md). This guide provides details on running platform-independent Python scripts for sending, receiving, and decoding CAN messages.

## Additional Notes

- Ensure that all prerequisites mentioned in the respective guides are fulfilled before running the scripts.
