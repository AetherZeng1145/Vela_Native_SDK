/* Xiaomi Vela Native APP SDK -- NuttX Loadable Module Linker Script
 *
 * Produces compact ET_REL relocatable ELF modules (`-r`) compatible with
 * NuttX `insmod` (`modlib_load` / `modlib_bind` / `modlib_insert`).
 */

ENTRY(module_initialize)

SECTIONS
{
    .text : {
        *(.text .text.*)
        *(.gnu.linkonce.t.*)
    }

    .rodata : {
        *(.rodata .rodata.*)
        *(.gnu.linkonce.r.*)
    }

    .data : {
        *(.data .data.*)
        *(.gnu.linkonce.d.*)
    }

    .bss : {
        *(.bss .bss.* COMMON)
    }

    .init_array : {
        KEEP(*(.init_array))
        KEEP(*(.init_array.*))
    }

    .fini_array : {
        KEEP(*(.fini_array))
        KEEP(*(.fini_array.*))
    }
}
