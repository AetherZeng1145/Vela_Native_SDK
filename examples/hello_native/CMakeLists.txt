cmake_minimum_required(VERSION 3.20)
project(hello_native C)

set(VELA_SDK_ROOT "${CMAKE_CURRENT_LIST_DIR}/../.." CACHE PATH "Path to Vela Native SDK")
include("${VELA_SDK_ROOT}/cmake/vela_native_app.cmake")

vela_add_native_app(hello_native
    SOURCES main.c
)
