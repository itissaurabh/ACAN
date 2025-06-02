#!/bin/bash

# Find the first USB serial port
port=$(ls /dev/ttyUSB* 2>/dev/null | head -n 1)

# Check if a port was found
if [[ -z "$port" ]]; then
    echo "No serial port found"
    exit 1
fi

# Give read and write access to the port
sudo chmod a+rw $port

echo "Serial port found at $port"

# Set up virtual CAN interface
socket="acan0"
sudo ip link add $socket type vcan
sudo ip link set up $socket

# Start the UART to CAN bridge
python3 uart_to_can.py "$port" "$socket"