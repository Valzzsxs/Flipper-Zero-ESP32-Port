cmake_minimum_required(VERSION 3.16)

# Independent build for the 8 MB / internal RAM Cardputer ADV. Keep the boot
# profile, partitions and IDF components separate from the multi-board build.
set(IDF_TARGET esp32s3)
set(COMPONENTS main)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(cardputer_adv_ui)
