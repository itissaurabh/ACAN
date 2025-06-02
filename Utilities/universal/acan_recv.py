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
    parser.add_argument("-r", "--recv", help="particular message to receive -> 20C")
    return parser.parse_args()

if __name__ == "__main__":
    args = parse_args()

    # Valid CAN ID check
    try:
        if args.recv is not None:
            rx_id = int(args.recv, 16)
            if 0 <= rx_id <= 0x7FF or 0 <= rx_id <= 0x1FFFFFFF:
                # print(rx_id)
                pass
    except ValueError:
        print("Invalid CAN ID")
        exit()

    while True:
        try:
            data, server = client_socket.recvfrom(1024)

            byte_msg = bytearray(data)
            stx = byte_msg[0]
            # timestamp = byte_msg[1:5]
            dlc = byte_msg[5]
            arb_id = byte_msg[6:10]
            data = byte_msg[10:18]
            etx = byte_msg[-1]

            if(stx != 0xAA or etx != 0xBB):
                raise ValueError
            else:
                arb_id = (struct.unpack('<I', arb_id))[0]
                arb_id = format(arb_id, '03X')
                # print(arb_id)

                s = f" ({time.time():.6f})  can0  {arb_id:<5}   [{dlc}] "
                for i in range(dlc):
                    s += f" {data[i]:02X}"

                if args.recv is None or args.recv == arb_id:
                    print(s)

        except socket.timeout:
            print("REQUEST TIMED OUT")

        except ValueError:
            print("INVALID MESSAGE")
            raise SystemExit()