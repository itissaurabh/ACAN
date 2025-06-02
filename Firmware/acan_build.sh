#!/bin/bash

# Get the version of the firmware
version=$(<version/version.txt)

# M0plus build
rm -rf mybuild_m0
python3 build.py --build mybuild_m0 --platform cyt2b75_m0plus --type release --clean

# M4 build
rm -rf mybuild_m4
python3 build.py --build mybuild_m4 --platform cyt2b75_m4 --type debug --clean

# Making srec_cat as an executable
chmod +x asdk/asdk_core/utils/srec/srec_cat

# Combining M0+ and M4 srec
asdk/asdk_core/utils/srec/srec_cat ./mybuild_m0/release/app_m0plus_${version}.srec ./mybuild_m4/debug/app_m4_${version}.srec -o acan_app.srec
asdk/asdk_core/utils/srec/srec_cat acan_app.srec -fill 0xff -over acan_app.srec -o acan_app.srec
asdk/asdk_core/utils/srec/srec_cat acan_app.srec -header="header_ACN" -o ACAN_APP_${version}.srec
rm acan_app.srec
