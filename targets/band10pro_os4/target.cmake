# Auto-generated Vela Native SDK target configuration for Xiaomi Smart Band 10 Pro OS4 (miwear.watch.p67cn 4.103.053)
set(VELA_TARGET_SLUG "band10pro_os4")
set(VELA_TARGET_NAME "Xiaomi Smart Band 10 Pro (OS4)")
set(VELA_TARGET_CODE "miwear.watch.p67cn")
set(VELA_TARGET_CHIP "BES2700iMP")
set(VELA_TARGET_CPU "cortex-m33")
set(VELA_TARGET_FPU "fpv5-sp-d16")
set(VELA_TARGET_FLOAT_ABI "hard")
set(VELA_TARGET_LOADER "insmod")
set(VELA_TARGET_ELF_TYPE "ET_REL")
set(VELA_TARGET_DEFAULT_FW "4.103.053")
set(VELA_TARGET_APP_ABI 5)
set(VELA_SCREEN_W 336)
set(VELA_SCREEN_H 480)
set(VELA_SCREEN_SHAPE "rect")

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
    -DVELA_TARGET_BAND10PRO_OS4=1
    -DVELA_FW_VERSION=4103053
    -DVELA_APP_ABI_VERSION=5
    -DVELA_SCREEN_W=336
    -DVELA_SCREEN_H=480
)
