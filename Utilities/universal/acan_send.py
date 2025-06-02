import time
import socket
import struct
import argparse

client_socket = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)

message = b'test'
addr = ("127.0.0.1", 12000)

client_socket.sendto(message, addr)

def parse_args():
    parser = argparse.ArgumentParser()
    parser.add_argument("-m", "--message", required=True, help="can_id#data -> 20C#01.02.03.04.05.06.07.08")
    parser.add_argument("-t", "--interval", type=int, help="interval in milliseconds")
    return parser.parse_args()

def format_message(message):
    can_id, data = message.split('#')
    a_id = struct.pack('<I', int(can_id, 16))
    data = bytes.fromhex(data.replace('.', ''))

    try:
        timestamp = struct.pack('<I', int(time.time()))
    except struct.error:
        raise ValueError("Timestamp is out of range")  
      
    dlc = len(data)

    # # Pack arbitration ID
    # try:
    #     arbitration_id = struct.pack("<I", msg.arbitration_id)
    # except struct.error:
    #     raise ValueError("Arbitration ID is out of range")

    byte_msg = bytearray()
    byte_msg.append(0xAA)
    for i in range(0, 4):
        byte_msg.append(timestamp[i])
    byte_msg.append(dlc)
    for i in range(0, 4):
        byte_msg.append(a_id[i])
    for i in range(0, dlc):
        byte_msg.append(data[i])
    for i in range(dlc, 8):
        byte_msg.append(0x00)
    byte_msg.append(0xBB)

    return byte_msg


def send_iteration(message, interval):
    try:
        client_socket.sendto(message, addr)
    except socket.timeout:
        print('REQUEST TIMED OUT')

    if interval is not None:
        while True:
            try:
                time.sleep(interval / 1000)
                client_socket.sendto(message, addr)
            except socket.timeout:
                print('REQUEST TIMED OUT')


if __name__ == "__main__":
    args = parse_args()
    message = format_message(args.message)
    send_iteration(message, args.interval)
