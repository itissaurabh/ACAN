import can
import serial
import multiprocessing
import struct
import time
import os
import sys
import argparse


# Parse command-line arguments
parser = argparse.ArgumentParser(description="UART to CAN bridge")
parser.add_argument("serial_port", help="Serial port to use (e.g., /dev/ttyUSB0)")
parser.add_argument("socket", help="SocketCAN interface to use (e.g., acan0)")
args = parser.parse_args()

serial_port = args.serial_port
socket = args.socket

try:
    # Initialize CAN bus
    bus = can.Bus(channel=socket, interface='socketcan')

    # Initialize serial connection
    ser = serial.Serial(port=serial_port, baudrate=1000000, timeout=0.1)
    print(serial_port, "connected")

except Exception as e:
    print("Error during initialization:", e)
    sys.exit(1)


def rec_somthing(bus,ser,lock):
    try:
        while True:
            try:
                # ser.read can return an empty string
                # or raise a SerialException
                rx_byte = ser.read()
            except serial.SerialException:
                pass

            if rx_byte and ord(rx_byte) == 0xAA:
                s = bytearray(ser.read(4))
                timestamp = (struct.unpack('<I', s))[0]
                dlc = ord(ser.read())

                s = bytearray(ser.read(4))
                arb_id = (struct.unpack('<I', s))[0]

                data = ser.read(8)

                rxd_byte = ord(ser.read())
                if rxd_byte == 0xBB:
                    # received message data okay
                    msg = can.Message(timestamp=timestamp/1000,
                                arbitration_id=arb_id,
                                is_extended_id=False,
                                dlc=dlc,
                                data=data)
                    

                    bus.send(msg)
                else:
                    pass

            else:
                pass
    except Exception as e:
        print("exception from rec : ", e)
        os.system("sudo ip link set down acan0")
        raise SystemExit()
        pass

def write_somthing(bus,ser,lock):
    try:
        while True:
            msg =  bus.recv(timeout=0.1)

            if msg:
                try:
                    timestamp = struct.pack('<I', int(msg.timestamp))
                except struct.error:
                    raise ValueError('Timestamp is out of range')
                try:
                    a_id = struct.pack('<I', msg.arbitration_id)
                except struct.error:
                    raise ValueError('Arbitration Id is out of range')
                byte_msg = bytearray()
                byte_msg.append(0xAA)
                for i in range(0, 4):
                    byte_msg.append(timestamp[i])
                byte_msg.append(msg.dlc)
                for i in range(0, 4):
                    byte_msg.append(a_id[i])
                for i in range(0, msg.dlc):
                    byte_msg.append(msg.data[i])
                for i in range(msg.dlc, 8):
                    byte_msg.append(0x00)
                byte_msg.append(0xBB)
                ser.write(byte_msg)
                time.sleep(0.0005)
    except Exception as e:
        print("exception from write : ", e)
        os.system("sudo ip link set down acan0")
        # os._exit(1)
        raise SystemExit()
        pass



lock = multiprocessing.Lock()
error_queue = multiprocessing.Queue()

j = multiprocessing.Process(target=rec_somthing,args=(bus,ser,lock))

j.start()

k = multiprocessing.Process(target=write_somthing,args=(bus,ser,lock))

k.start()

j.join()
k.join()

