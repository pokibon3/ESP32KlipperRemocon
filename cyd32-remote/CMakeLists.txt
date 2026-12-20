# Pochitron2 Remote for the ESP32-2432S032C (3.2 inch CYD, capacitive
# touch): the plotter's touch screen (ESP32Klipper/components/ui, unchanged) on a
# separate board, talking to the plotter's Moonraker API over WiFi
# (components/plotter_remote, as jc3248-remote).
#
#   idf.py -B ../build/remote_cyd32 set-target esp32
#   idf.py -B ../build/remote_cyd32 menuconfig   # Pochitron2 Remote
#   idf.py -B ../build/remote_cyd32 -p /dev/cu.usbserial-XXXX flash
cmake_minimum_required(VERSION 3.16)

# This repository's components, then the plotter's (the ESP32Klipper
# submodule: ui, klippy, the boards)
set(EXTRA_COMPONENT_DIRS ${CMAKE_CURRENT_LIST_DIR}/../components
                         ${CMAKE_CURRENT_LIST_DIR}/../ESP32Klipper/components)
set(SDKCONFIG ${CMAKE_BINARY_DIR}/sdkconfig)
set(COMPONENTS main)
# The firmware version: the splash screen and the boot log
set(PROJECT_VER "1.0.0")

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(pochitron2_remote_cyd32)
