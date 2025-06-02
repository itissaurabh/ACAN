# ACAN Cross-Platform Script Usage Guide

This guide outlines the steps to utilize ACAN on any of the three supported operating systems: Linux, Windows, and macOS. The Python scripts provided in this repository are designed to be platform-independent, ensuring seamless functionality across all supported environments.

## Prerequisites

Before you can use the scripts in this repository, you need to install the required Python packages. You can do this by running the following command in your terminal:

```bash
pip3 install -r requirements.txt
```

> **Note** : 
> Ensure that Python and pip are installed on your system before executing this command. For Windows users, make sure that Python is added to the system's environment variables.

## acan_server.py

This script functions as a server that establishes a connection to the specified serial port and creates a local socket for communication with client scripts. The serial port to which the ACAN device is connected must be specified as an argument when running this server script. It is crucial to keep this server running in the background to ensure the proper operation of the client scripts.

### Usage

```bash
python3 acan_server.py -p <port>
```

### Arguments

`-p`, `--port` : The serial port to use. This argument is required.

### Examples

#### On Linux
```bash
python3 acan_server.py -p /dev/ttyUSB0
```

#### On Windows
```bash
python acan_server.py -p COM6
```

## acan_recv.py

This script is a client utility that is designed to receives messages from the server, which are received from the CAN bus. It can optionally filter and display messages based on a specific CAN ID provided by the user.

### Usage

```bash
python3 acan_recv.py -r <can_id>
```

### Arguments

`-r`, `--recv` : (Optional) If specified, only messages containing the provided CAN ID will be displayed. If not specified, all messages received on the bus will be displayed.

### Example

- Display messages with a specific CAN ID:
    ```bash
    python3 acan_recv.py -r 40D
    ```

- Display all messages:
    ```bash
    python3 acan_recv.py
    ```

## acan_send.py

This script is a client utility designed to send messages to the server, which are then transmitted on the CAN bus.

### Usage

```bash
python3 acan_send.py -m <can_message> -t <time_interval>
```

### Arguments

- `-m`, `--message` (Required): Specifies the CAN message to be sent. The message must follow the format `can_id#data`, where:
    - `can_id` is a hexadecimal CAN ID.
    - `data` is a sequence of bytes in hexadecimal format, separated by periods.

    **Example:** `19C#01.02.03.04.05.06.07.08`

- `-t`, `--interval` (Optional): Defines the interval, in milliseconds, between repeated transmissions of the message. If this argument is not provided, the message will be sent only once.

### Examples

- **Send a message once:**
    ```bash
    python3 acan_send.py -m 19C#01.02.03.04.05.06
    ```

- **Send a message periodically:**
    ```bash
    python3 acan_send.py -m 19C#01.02.03.04.05.06.07.08 -t 500
    ```

## acan_decode.py

This script is a client utility designed to receive messages from the server and decode messages associated with a specific CAN ID. The CAN ID to decode must be provided as an argument when running the script. Additionally, the user must ensure that the correct path to the DBC file is specified within the Python script for successful decoding.

### Usage

```bash
python3 acan_decode.py -d <can_id>
```

### Arguments

- `-d`, `--decode` (Required): Specifies the CAN ID to decode. Only messages containing this CAN ID will be processed for decoding. If decoding is not possible because the message is not defined in the DBC file, the message will be displayed in its raw format.

### Example

- **Decode messages with a specific CAN ID:**
    ```bash
    python3 acan_decode.py -d 20C
    ```
