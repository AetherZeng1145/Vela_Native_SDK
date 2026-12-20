# Vela Native APP SDK CMake helper module
#
# Usage in an app's CMakeLists.txt:
#   include("${VELA_SDK_ROOT}/cmake/vela_native_app.cmake")
#   vela_add_native_app(my_app SOURCES main.c)

if(NOT DEFINED VELA_SDK_ROOT)
    get_filename_component(VELA_SDK_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
endif()

set(VELA_TARGET "band10pro" CACHE STRING "Target Xiaomi Vela device slug (e.g. band10pro, redmiwatch6, redmiwatch5, band11, band10, band9pro)")

set(_TARGET_CMAKE "${VELA_SDK_ROOT}/targets/${VELA_TARGET}/target.cmake")
if(NOT EXISTS "${_TARGET_CMAKE}")
    message(FATAL_ERROR "Unknown VELA_TARGET='${VELA_TARGET}'. Expected ${_TARGET_CMAKE}. Run 'python tools/vela_cli.py devices' to list supported targets.")
endif()

include("${_TARGET_CMAKE}")

option(VELA_BUILD_SIMULATOR "Build native Windows LVGL 9 simulator instead of ARM ELF" OFF)
if(VELA_BUILD_SIMULATOR)
    include("${VELA_SDK_ROOT}/cmake/vela_simulator_app.cmake")
endif()

find_package(Python3 COMPONENTS Interpreter REQUIRED)

function(vela_add_native_app TARGET_NAME)
    if(VELA_BUILD_SIMULATOR)
        vela_add_simulator_app(${TARGET_NAME} ${ARGN})
        return()
    endif()
    cmake_parse_arguments(ARG "" "ENTRY" "SOURCES;INCLUDES;DEFINES" ${ARGN})
    if(NOT ARG_ENTRY)
        set(ARG_ENTRY "module_initialize")
    endif()

    add_executable(${TARGET_NAME} ${ARG_SOURCES})
    set_target_properties(${TARGET_NAME} PROPERTIES
        SUFFIX ".elf"
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS ON
    )

    target_include_directories(${TARGET_NAME} PRIVATE
        "${VELA_SDK_ROOT}/include"
        "${VELA_SDK_ROOT}/targets"
        ${ARG_INCLUDES}
    )

    target_compile_definitions(${TARGET_NAME} PRIVATE
        ${ARG_DEFINES}
    )

    target_compile_options(${TARGET_NAME} PRIVATE
        ${VELA_TARGET_COMPILE_OPTIONS}
        -Os
        -Wall
        -Wextra
        -Wno-unused-function
    )

    # Link as compact ET_REL relocatable module (`-r`) with zero stdlib/libgcc leaks
    target_link_options(${TARGET_NAME} PRIVATE
        -mcpu=${VELA_TARGET_CPU}
        -mthumb
        -mfloat-abi=${VELA_TARGET_FLOAT_ABI}
        -mfpu=${VELA_TARGET_FPU}
        -r
        -nostdlib
        -nostartfiles
        -nodefaultlibs
        -T "${VELA_SDK_ROOT}/cmake/vela_module.ld"
    )

    # Post-link ELF ABI & zero-undefined-symbol safety check
    add_custom_command(TARGET ${TARGET_NAME} POST_BUILD
        COMMAND "${Python3_EXECUTABLE}" "${VELA_SDK_ROOT}/tools/verify_elf.py"
            "$<TARGET_FILE:${TARGET_NAME}>"
            --expected-type "${VELA_TARGET_ELF_TYPE}"
            --entry-symbol "${ARG_ENTRY}"
        COMMENT "Verifying Vela Native ELF ABI for ${TARGET_NAME} (${VELA_TARGET})"
    )
endfunction()
