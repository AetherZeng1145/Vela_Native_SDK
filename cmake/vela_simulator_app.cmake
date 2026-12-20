# Vela Native APP SDK -- Windows PC Simulator CMake integration
#
# Automatically activated inside `vela_native_app.cmake` when `-DVELA_BUILD_SIMULATOR=ON`.

if(NOT DEFINED VELA_SDK_ROOT)
    get_filename_component(VELA_SDK_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
endif()

set(_LVGL_DIR "${VELA_SDK_ROOT}/simulator/lvgl")
if(NOT EXISTS "${_LVGL_DIR}/lvgl.h")
    message(FATAL_ERROR "LVGL 9 source not found at ${_LVGL_DIR}. Run 'python tools/bootstrap.py' to download LVGL 9.2.2.")
endif()

# Collect LVGL 9.2 core C sources (fast, zero CMake subproject overhead)
file(GLOB_RECURSE _LVGL_SOURCES
    "${_LVGL_DIR}/src/core/*.c"
    "${_LVGL_DIR}/src/display/*.c"
    "${_LVGL_DIR}/src/draw/*.c"
    "${_LVGL_DIR}/src/font/*.c"
    "${_LVGL_DIR}/src/indev/*.c"
    "${_LVGL_DIR}/src/layouts/*.c"
    "${_LVGL_DIR}/src/libs/bin_decoder/*.c"
    "${_LVGL_DIR}/src/misc/*.c"
    "${_LVGL_DIR}/src/osal/*.c"
    "${_LVGL_DIR}/src/stdlib/*.c"
    "${_LVGL_DIR}/src/themes/*.c"
    "${_LVGL_DIR}/src/tick/*.c"
    "${_LVGL_DIR}/src/widgets/*.c"
    "${_LVGL_DIR}/src/lv_init.c"
)
# Exclude hardware-specific draw backends (ARM Helium/VG-Lite/PXP/DMA2D/SDL/NXP)
list(FILTER _LVGL_SOURCES EXCLUDE REGEX "/draw/(nxp|renesas|sdl|vg_lite|dma2d|espressif)/")
list(FILTER _LVGL_SOURCES EXCLUDE REGEX "/draw/sw/blend/helium/")
list(FILTER _LVGL_SOURCES EXCLUDE REGEX "/draw/sw/blend/neon/")
list(FILTER _LVGL_SOURCES EXCLUDE REGEX "/draw/sw/blend/arm2d/")

add_library(vela_sim_lvgl STATIC ${_LVGL_SOURCES})
target_include_directories(vela_sim_lvgl PUBLIC
    "${VELA_SDK_ROOT}/simulator"
    "${_LVGL_DIR}"
)
target_compile_definitions(vela_sim_lvgl PUBLIC LV_CONF_INCLUDE_SIMPLE=1)
target_compile_options(vela_sim_lvgl PRIVATE -O2 -w)

function(vela_add_simulator_app TARGET_NAME)
    cmake_parse_arguments(ARG "" "ENTRY" "SOURCES;INCLUDES;DEFINES" ${ARGN})

    add_executable(${TARGET_NAME}_sim
        ${ARG_SOURCES}
        "${VELA_SDK_ROOT}/simulator/vela_sim_main.c"
    )

    set_target_properties(${TARGET_NAME}_sim PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS ON
    )

    target_include_directories(${TARGET_NAME}_sim PRIVATE
        "${VELA_SDK_ROOT}/include"
        "${VELA_SDK_ROOT}/simulator"
        "${_LVGL_DIR}"
        ${ARG_INCLUDES}
    )

    target_compile_definitions(${TARGET_NAME}_sim PRIVATE
        VELA_SIMULATOR=1
        LV_CONF_INCLUDE_SIMPLE=1
        VELA_SCREEN_W=${VELA_SCREEN_W}
        VELA_SCREEN_H=${VELA_SCREEN_H}
        VELA_APP_ABI_VERSION=${VELA_TARGET_APP_ABI}
        VELA_TARGET_NAME_STR="${VELA_TARGET_NAME}"
        VELA_TARGET_FW_STR="${VELA_TARGET_DEFAULT_FW}"
        VELA_TARGET_CHIP_STR="${VELA_TARGET_CHIP}"
        VELA_SCREEN_SHAPE_STR="${VELA_SCREEN_SHAPE}"
        ${ARG_DEFINES}
    )

    target_compile_options(${TARGET_NAME}_sim PRIVATE
        -O2
        -Wall
        -Wextra
        -Wno-unused-function
    )

    target_link_options(${TARGET_NAME}_sim PRIVATE
        -static
    )

    target_link_libraries(${TARGET_NAME}_sim PRIVATE
        vela_sim_lvgl
        m
    )
endfunction()
