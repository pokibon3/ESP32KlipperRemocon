# Pochitron2 Remote for the Guition JC3248W535: the plotter's touch screen
# (ESP32Klipper/components/ui, unchanged) on a separate board, talking to the plotter's
# Moonraker API over WiFi (WebSocket, as Mainsail does).
#
#   idf.py -B ../build/jc3248_remote set-target esp32s3
#   idf.py -B ../build/jc3248_remote menuconfig   # Pochitron2 Remote
#   idf.py -B ../build/jc3248_remote -p /dev/cu.usbmodemXXXX flash
cmake_minimum_required(VERSION 3.16)

# This repository's components, then the plotter's (the ESP32Klipper
# submodule: ui, klippy, the boards)
set(EXTRA_COMPONENT_DIRS ${CMAKE_CURRENT_LIST_DIR}/../components
                         ${CMAKE_CURRENT_LIST_DIR}/../ESP32Klipper/components)
set(SDKCONFIG ${CMAKE_BINARY_DIR}/sdkconfig)
set(COMPONENTS main)
# The firmware version: the splash screen and the boot log
set(PROJECT_VER "1.1.0")

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(pochitron2_remote)
