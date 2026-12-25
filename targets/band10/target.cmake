# Auto-generated Vela Native SDK target configuration for Xiaomi Smart Band 10 (miwear.watch.o66cn)
set(VELA_TARGET_SLUG "band10")
set(VELA_TARGET_NAME "Xiaomi Smart Band 10")
set(VELA_TARGET_CODE "miwear.watch.o66cn")
set(VELA_TARGET_CHIP "BES2700iMP")
set(VELA_TARGET_CPU "cortex-m33")
set(VELA_TARGET_FPU "fpv5-sp-d16")
set(VELA_TARGET_FLOAT_ABI "hard")
set(VELA_TARGET_LOADER "vnap")
set(VELA_TARGET_ELF_TYPE "ET_REL")
set(VELA_TARGET_DEFAULT_FW "3.1.28")
set(VELA_TARGET_APP_ABI 2)
set(VELA_SCREEN_W 212)
set(VELA_SCREEN_H 520)
set(VELA_SCREEN_SHAPE "pill")

if(DEFINED VELA_FW_VERSION_OVERRIDE AND NOT "${VELA_FW_VERSION_OVERRIDE}" STREQUAL "")
    set(VELA_FW_VERSION_NUM "${VELA_FW_VERSION_OVERRIDE}")
else()
    set(VELA_FW_VERSION_NUM 3133)
endif()

set(VELA_TARGET_COMPILE_OPTIONS
    -mcpu=cortex-m33
    -mthumb
    -mfloat-abi=hard
    -mfpu=fpv5-sp-d16
    -ffreestanding
    -fno-common
    -fno-builtin
    -nostdlib
    -fno-jump-tables
    -fno-stack-protector
    -fno-unwind-tables
    -fno-asynchronous-unwind-tables
    -mword-relocations
    -fdata-sections
    -fno-function-sections
    -DVELA_TARGET_BAND10=1
    -DVELA_FW_VERSION=${VELA_FW_VERSION_NUM}
    -DVELA_APP_ABI_VERSION=2
    -DVELA_SCREEN_W=212
    -DVELA_SCREEN_H=520
)
