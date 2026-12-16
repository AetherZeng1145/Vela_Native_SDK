# CMake Toolchain file for Xiaomi Vela Native APP SDK (ARM Cortex-M33 / M55 Thumb-2)

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)

# Prefer bundled toolchain in <SDK>/toolchains/bin, fallback to system PATH
get_filename_component(_VELA_SDK_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
set(_BUNDLED_BIN "${_VELA_SDK_ROOT}/toolchains/bin")

if(EXISTS "${_BUNDLED_BIN}/arm-none-eabi-gcc.exe")
    set(TOOLCHAIN_PREFIX "${_BUNDLED_BIN}/arm-none-eabi-")
    set(_EXE ".exe")
elseif(EXISTS "${_BUNDLED_BIN}/arm-none-eabi-gcc")
    set(TOOLCHAIN_PREFIX "${_BUNDLED_BIN}/arm-none-eabi-")
    set(_EXE "")
else()
    set(TOOLCHAIN_PREFIX "arm-none-eabi-")
    if(WIN32)
        set(_EXE ".exe")
    else()
        set(_EXE "")
    endif()
endif()

set(CMAKE_C_COMPILER   "${TOOLCHAIN_PREFIX}gcc${_EXE}" CACHE FILEPATH "" FORCE)
set(CMAKE_CXX_COMPILER "${TOOLCHAIN_PREFIX}g++${_EXE}" CACHE FILEPATH "" FORCE)
set(CMAKE_ASM_COMPILER "${TOOLCHAIN_PREFIX}gcc${_EXE}" CACHE FILEPATH "" FORCE)
set(CMAKE_OBJCOPY      "${TOOLCHAIN_PREFIX}objcopy${_EXE}" CACHE FILEPATH "" FORCE)
set(CMAKE_OBJDUMP      "${TOOLCHAIN_PREFIX}objdump${_EXE}" CACHE FILEPATH "" FORCE)
set(CMAKE_SIZE         "${TOOLCHAIN_PREFIX}size${_EXE}" CACHE FILEPATH "" FORCE)
set(CMAKE_NM           "${TOOLCHAIN_PREFIX}nm${_EXE}" CACHE FILEPATH "" FORCE)
set(CMAKE_READELF      "${TOOLCHAIN_PREFIX}readelf${_EXE}" CACHE FILEPATH "" FORCE)

# Skip host link tests (we link nostdlib shared modules)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
