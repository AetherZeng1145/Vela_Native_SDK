cmake_minimum_required(VERSION 3.20)
project(perf_demo C)

set(VELA_SDK_ROOT "${CMAKE_CURRENT_LIST_DIR}/../.." CACHE PATH "Path to Vela Native SDK")
include("${VELA_SDK_ROOT}/cmake/vela_native_app.cmake")

vela_add_native_app(perf_demo
    SOURCES main.c
)
