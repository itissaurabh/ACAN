import time
import socket
import struct
import argparse
import cantools
import json 

client_socket = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)

message = b'test'
addr = ("127.0.0.1", 12000)

client_socket.sendto(message, addr)

dbc_file = 'new.dbc'     # Add DBC file path
can_db = cantools.database.load_file(dbc_file)

def parse_args():
    parser = argparse.ArgumentParser()
    parser.add_argument("-d", "--decode", help="particular message to receive -> 20C")
    return parser.parse_args()


if __name__ == "__main__":
    args = parse_args()

    if args.decode is None:
        print("Enter a CAN ID to decode a particular message")
        exit()

    # Valid CAN ID check
    try:
        decode_id = int(args.decode, 16)
        if 0 <= decode_id <= 0x7FF or 0 <= decode_id <= 0x1FFFFFFF:
            # print(decode_id)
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
            can_id = byte_msg[6:10]
            data = byte_msg[10:18]
            etx = byte_msg[-1]

            if(stx != 0xAA or etx != 0xBB):
                raise ValueError
            else:
                can_id = (struct.unpack('<I', can_id))[0]
                arb_id = format(can_id, '03X')

                if args.decode == arb_id:

                    s = f" ({time.time():.6f})  can0  {arb_id:<5}   [{dlc}] "
                    for i in range(dlc):
                        s += f" {data[i]:02X}"

                    try:
                        d_msg = can_db.decode_message(can_id, data)
                    except Exception as e:
                        # print("decode issue :", e)
                        d_msg = None
                    
                    if d_msg is None:
                        print(s)
                    else:
                        print(f" ({time.time():.6f})  {arb_id:<5}")
                        print(d_msg, end="\n\n")
                        # print(json.dumps(d_msg, indent=4))

                    # print(f"{arb_id:<5}")
                    # for key, value in r.items():
                    #     print(f"{key}: {value}")
                    # print()

        except socket.timeout:
            print("REQUEST TIMED OUT")

        except ValueError:
            print("INVALID MESSAGE")
            raise SystemExit()