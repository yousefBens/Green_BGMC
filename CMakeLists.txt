cmake_minimum_required(VERSION 3.20.0)

list(APPEND DTS_ROOT ${CMAKE_CURRENT_SOURCE_DIR})

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(GreenWave)

target_include_directories(app PRIVATE include)

target_sources(app PRIVATE
    src/main.c
    src/drivers/power_control.c
    src/drivers/mcp4552.c
    src/drivers/vgs_control.c
    src/drivers/adc_monitor.c
    src/drivers/bgmc1210.c
)