# Firmware

This firmware uses [ASDK](https://github.com/AtherEnergy/asdk) as a submodule for firmware development which makes it micrcontroller agnostic.

## Build Setup

Follow the setup instructions for Infineon platform.

### 1. Clone the repository

```
git clone https://github.com/AtherEnergy/ACAN.git
cd Firmware
```

```
git submodule update --init --recursive
```

### 2. Install ARM GNU GCC toolchain using ASDK

```
python ./asdk/asdk_core/setup/setup.py -p arm
```

### 3. Update Environment Variables

After setup, environment variables are set permanently. To activate them in your current session:

- **Windows:**  
  Close and reopen your command prompt or VS Code.
- **Ubuntu:**  
  `source ~/.bashrc`
- **macOS:**  
  `source ~/.bash_profile`


### 4. Setup Infineon SDK

Install [Infineon SDK](https://github.com/AtherEnergy/asdk/blob/main/platform/Infineon/cyt2b75/readme.md).

### 5. Building the firmware

```
bash build.sh
```

### 6. Flash the firmware

Flash the built `ACAN_APP_<version>.srec` file to the hardware using a JTAG programmer. Ensure that the JTAG connection is properly configured and the target device is powered on before proceeding.

## Setting up ACAN on your host system

Refer to the [Utilities Guide](../Utilities/README.md) for detailed instructions on setting up ACAN on your host system.
