# Auto-generated Vela Native SDK target configuration for Xiaomi Smart Band 9 Pro (miwear.watch.n67cn)
set(VELA_TARGET_SLUG "band9pro")
set(VELA_TARGET_NAME "Xiaomi Smart Band 9 Pro")
set(VELA_TARGET_CODE "miwear.watch.n67cn")
set(VELA_TARGET_CHIP "BES2700iMP")
set(VELA_TARGET_CPU "cortex-m33")
set(VELA_TARGET_FPU "fpv5-sp-d16")
set(VELA_TARGET_FLOAT_ABI "hard")
set(VELA_TARGET_LOADER "vnap")
set(VELA_TARGET_ELF_TYPE "ET_REL")
set(VELA_TARGET_DEFAULT_FW "3.1.190")
set(VELA_TARGET_APP_ABI 4)
set(VELA_SCREEN_W 336)
set(VELA_SCREEN_H 480)
set(VELA_SCREEN_SHAPE "rect")

if(NOT DEFINED VELA_FW_VERSION_OVERRIDE)
    set(VELA_FW_VERSION_OVERRIDE 301190)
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
    -DVELA_TARGET_BAND9PRO=1
    -DVELA_FW_VERSION=${VELA_FW_VERSION_OVERRIDE}
    -DVELA_APP_ABI_VERSION=4
    -DVELA_SCREEN_W=336
    -DVELA_SCREEN_H=480
)
