# Auto-generated Vela Native SDK target configuration for Xiaomi Smart Band 11 (miwear.watch.q66cn)
set(VELA_TARGET_SLUG "band11")
set(VELA_TARGET_NAME "Xiaomi Smart Band 11")
set(VELA_TARGET_CODE "miwear.watch.q66cn")
set(VELA_TARGET_CHIP "BES2700iMP")
set(VELA_TARGET_CPU "cortex-m33")
set(VELA_TARGET_FPU "fpv5-sp-d16")
set(VELA_TARGET_FLOAT_ABI "hard")
set(VELA_TARGET_LOADER "vnap")
set(VELA_TARGET_ELF_TYPE "ET_REL")
set(VELA_TARGET_DEFAULT_FW "4.100.155")
set(VELA_TARGET_APP_ABI 3)
set(VELA_SCREEN_W 212)
set(VELA_SCREEN_H 520)
set(VELA_SCREEN_SHAPE "pill")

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
    -DVELA_TARGET_BAND11=1
    -DVELA_FW_VERSION=4100155
    -DVELA_APP_ABI_VERSION=3
    -DVELA_SCREEN_W=212
    -DVELA_SCREEN_H=520
)
