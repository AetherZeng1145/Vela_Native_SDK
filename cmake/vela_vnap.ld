/* Linker script for self-relocating flat Vela Native App Payload (.vnap).
 * Base 0x00000000..0x0000005F is reserved for the 72-byte Thumb-2 self-relocator
 * trampoline (_vnap_entry) + 24-byte VNAP header at 0x48..0x5F.
 * User module .text begins at 0x00000060 so all internal BL/B branches resolve
 * PC-relatively and all absolute pointers are emitted as R_ARM_ABS32 via -q.
 */
SECTIONS
{
    . = 0x000000A0;

    .text : ALIGN(4) {
        _vnap_text_start = .;
        *(.text .text.*)
        _vnap_text_end = .;
    }

    .rodata : ALIGN(4) {
        _vnap_data_start = .;
        *(.rodata .rodata.* .rodata.str1.*)
    }

    .data : ALIGN(4) {
        *(.data .data.*)
    }

    .init_array : ALIGN(4) {
        _vnap_init_array_start = .;
        KEEP(*(.init_array .init_array.*))
        _vnap_init_array_end = .;
    }

    . = ALIGN(4);
    _vnap_bss_start = .;

    .bss : ALIGN(4) {
        *(.bss .bss.*)
        *(COMMON)
    }

    . = ALIGN(4);
    _vnap_bss_end = .;

    /DISCARD/ : {
        *(.fini_array .fini_array.*)
        *(.comment)
        *(.note*)
        *(.ARM.attributes)
        *(.ARM.exidx*)
        *(.ARM.extab*)
        *(.eh_frame*)
    }
}
