
#!/usr/bin/env python

import threading
import multiprocess

# import sys
# import queue
import time
import serial
import socket
import argparse


parser = argparse.ArgumentParser()
parser.add_argument("-p", "--port", help="Serial port", required=True)
args = parser.parse_args()

serial_port = args.port

try:
    if serial_port is None:
        raise Exception
    ser = serial.Serial(port=serial_port, baudrate=1000000,timeout= 1)
except Exception as e:
    print("Exception in connecting to serial port ", e)
    raise SystemExit()


def multi_sender(can_msg,ignore = None):
    global web_send
    web_send += 1
    print("web_send",web_send)
    for num in list(multiple_websockets):
        try:
            if ignore and num == ignore:
                continue
            
            multiple_websockets[num].sendto(can_msg, num)
        except Exception as e:
            pass

def rec_somthing(queue = None):
    cout = 0
    while True:
        try:
            rx_byte = ser.read()

        except serial.SerialException:
            pass
        if rx_byte and ord(rx_byte) == 0xAA:
            b = bytearray()
            b.append(0xAA)
            s = bytearray(ser.read(18))
            if s and s[-1] == 0xBB:
                cout += 1
                b.extend(s)
                # print("rec",cout)
                queue.put(b)
            else:
                pass
        else:
            pass


def parse_and_send(queue):
    count = 0
    while True:
        if queue.empty():
            pass
        else:
            msg = queue.get()
            if isinstance(msg,dict):
                # print("here")
                msg , client = msg["msg"], msg["client"]
                # print(msg,type(msg))
                for num in list(multiple_websockets):
                    try:
                        if num != client:
                            multiple_websockets[num].sendto(msg, num)
                    except Exception as e:
                        print(e)
                        exit()
                        raise SystemExit()
            else:
                for num in list(multiple_websockets):
                    try:
                        multiple_websockets[num].sendto(msg, num)
                    except Exception as e:
                        print(e)
                        exit()
                        raise SystemExit()


def remove_element_by_value(dictionary, value):
    new_dict = {key: val for key, val in dictionary.items() if val != value}
    return new_dict


def main():
    server_socket = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    server_socket.bind(('', 12000))
    while True:
        try:
            message, address = server_socket.recvfrom(1024)
            # print(type(message),address)
            if address not in multiple_websockets:
                multiple_websockets[address] = server_socket
            else:
                try:
                    time.sleep(0.0002)
                    ser.write(message)
                except Exception as e:
                    print("Heree  also ")
                qqueue.put({"msg":message,"client":address})
        except Exception as e:
            pass



if __name__ == '__main__':
    multiple_websockets = {}

    con_count = 0

    qqueue = multiprocess.Queue()


    web_send = 0
    j = threading.Thread(target=rec_somthing,args=(qqueue,))
    
    f = threading.Thread(target=parse_and_send,args=(qqueue,))
    j.start()
    f.start()

    main()

