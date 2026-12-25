# Auto-generated Vela Native SDK target configuration for REDMI Watch 6 (miwear.watch.p65)
set(VELA_TARGET_SLUG "redmiwatch6")
set(VELA_TARGET_NAME "REDMI Watch 6")
set(VELA_TARGET_CODE "miwear.watch.p65")
set(VELA_TARGET_CHIP "BES2700iMP")
set(VELA_TARGET_CPU "cortex-m33")
set(VELA_TARGET_FPU "fpv5-sp-d16")
set(VELA_TARGET_FLOAT_ABI "hard")
set(VELA_TARGET_LOADER "insmod")
set(VELA_TARGET_ELF_TYPE "ET_REL")
set(VELA_TARGET_DEFAULT_FW "3.100.043")
set(VELA_TARGET_APP_ABI 2)
set(VELA_SCREEN_W 432)
set(VELA_SCREEN_H 514)
set(VELA_SCREEN_SHAPE "rect")

if(DEFINED VELA_FW_VERSION_OVERRIDE AND NOT "${VELA_FW_VERSION_OVERRIDE}" STREQUAL "")
    set(VELA_FW_VERSION_NUM "${VELA_FW_VERSION_OVERRIDE}")
else()
    set(VELA_FW_VERSION_NUM 3100043)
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
    -fdata-sections
    -fno-function-sections
    -DVELA_TARGET_REDMIWATCH6=1
    -DVELA_FW_VERSION=${VELA_FW_VERSION_NUM}
    -DVELA_APP_ABI_VERSION=2
    -DVELA_SCREEN_W=432
    -DVELA_SCREEN_H=514
)
