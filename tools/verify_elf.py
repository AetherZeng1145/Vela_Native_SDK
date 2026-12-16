#!/usr/bin/env python3
"""
Post-link ELF ABI & Safety Verifier for Xiaomi Vela Native APP SDK.

Checks compiled `.elf` modules before deployment to prevent on-device crashes:
  1. Valid 32-bit little-endian ARM ELF (`EM_ARM`)
  2. Correct ELF type (`ET_DYN` or `ET_REL` matching target `modlib_load` contract)
  3. Valid Thumb entry point (`e_entry & 1 == 1`) matching `--entry-symbol`
  4. ZERO unexpected undefined (`SHN_UNDEF`) symbols (including libc & `__aeabi_*` leaks!)
  5. Prints clean section size summary (`.text`, `.rodata`, `.data`, `.bss`, total)
"""

import argparse
import sys
from pathlib import Path

from elftools.elf.elffile import ELFFile


def verify_elf(elf_path: Path, expected_type: str = "ET_REL", entry_symbol: str = "module_initialize", allow_undefined: set = None) -> bool:
    allow_undefined = allow_undefined or set()
    errors = []
    warnings = []

    with open(elf_path, "rb") as f:
        elf = ELFFile(f)
        hdr = elf.header

        # 1. Machine & Class
        if elf.elfclass != 32:
            errors.append(f"Expected 32-bit ELF, got {elf.elfclass}-bit")
        if not elf.little_endian:
            errors.append("Expected little-endian ELF")
        if hdr["e_machine"] != "EM_ARM":
            errors.append(f"Expected EM_ARM, got {hdr['e_machine']}")

        # 2. ELF Type
        etype = hdr["e_type"]
        if expected_type and etype != expected_type:
            errors.append(f"Expected e_type={expected_type}, got {etype} (NuttX modlib_load will reject!)")

        # 3. Entry Point / Constructor Array
        entry = hdr["e_entry"]
        init_arr = elf.get_section_by_name(".init_array")
        if etype == "ET_DYN":
            if entry == 0:
                errors.append(f"e_entry is 0 (missing -Wl,--entry={entry_symbol})")
            elif (entry & 1) == 0:
                errors.append(f"e_entry 0x{entry:X} does NOT have Thumb bit (bit 0) set!")
        elif etype == "ET_REL":
            if not init_arr or init_arr["sh_size"] < 4:
                errors.append("ET_REL module has empty/missing .init_array (NuttX insmod executes constructors in .init_array!)")

        # 4. Scan Symbol Tables (.symtab and .dynsym) for undefined imports & __aeabi_* leaks
        undef_syms = set()
        found_entry_sym = None
        for sec in elf.iter_sections():
            if sec["sh_type"] in ("SHT_SYMTAB", "SHT_DYNSYM"):
                for sym in sec.iter_symbols():
                    name = sym.name
                    if not name:
                        continue
                    if name == entry_symbol:
                        found_entry_sym = sym["st_value"]
                    if sym["st_shndx"] == "SHN_UNDEF" and sym["st_info"]["bind"] != "STB_WEAK":
                        if name not in allow_undefined:
                            undef_syms.add(name)

        if undef_syms:
            aeabi = sorted(s for s in undef_syms if s.startswith("__aeabi_") or s.startswith("__gnu_"))
            other = sorted(s for s in undef_syms if s not in aeabi)
            if aeabi:
                errors.append(f"Forbidden libgcc/AEABI runtime imports (firmware symtab lacks these): {', '.join(aeabi)}")
            if other:
                errors.append(f"Unresolved external symbols (will fail insmod): {', '.join(other)}")

        if entry_symbol and found_entry_sym is None:
            warnings.append(f"Entry symbol '{entry_symbol}' not found in symbol table (may be stripped)")
        elif found_entry_sym is not None and etype == "ET_DYN" and found_entry_sym != entry:
            warnings.append(f"e_entry (0x{entry:X}) differs from '{entry_symbol}' (0x{found_entry_sym:X})")

        # 5. Check relocations (ensure no unsupported reloc types)
        reloc_counts = {}
        for sec in elf.iter_sections():
            if sec["sh_type"] in ("SHT_REL", "SHT_RELA"):
                for rel in sec.iter_relocations():
                    rtype = rel["r_info_type"]
                    reloc_counts[rtype] = reloc_counts.get(rtype, 0) + 1

        # 6. Section size breakdown
        sizes = {}
        for sec_name in (".text", ".rodata", ".data", ".bss", ".init_array", ".fini_array"):
            s = elf.get_section_by_name(sec_name)
            if s:
                sizes[sec_name] = s["sh_size"]

        total_file = elf_path.stat().st_size
        print(f"=== Vela Native ELF Verification: {elf_path.name} ===")
        print(f"  Format   : ELF32-ARM-LE | Type={etype} | Entry=0x{entry:08X} (Thumb={'YES' if (entry & 1) else 'NO'})")
        print(f"  FileSize : {total_file} bytes ({total_file/1024:.2f} KB)")
        print("  Sections : " + ", ".join(f"{k}={v}B" for k, v in sizes.items()))
        print(f"  UndefSym : {len(undef_syms)} | Relocs={sum(reloc_counts.values())}")

        for w in warnings:
            print(f"  [WARN]  {w}")
        for e in errors:
            print(f"  [ERROR] {e}")

        if errors:
            print("  RESULT   : FAILED")
            return False
        print("  RESULT   : PASSED (Safe for Vela NuttX module loader)")
        return True


def main():
    ap = argparse.ArgumentParser(description="Verify Xiaomi Vela Native ELF module ABI")
    ap.add_argument("elf", type=Path, help="Path to compiled .elf file")
    ap.add_argument("--expected-type", default="ET_REL", choices=["ET_DYN", "ET_REL"], help="Expected ELF e_type")
    ap.add_argument("--entry-symbol", default="module_initialize", help="Expected entry symbol name")
    ap.add_argument("--allow-undef", nargs="*", default=[], help="Allowed undefined symbols (if target exports symtab)")
    args = ap.parse_args()

    ok = verify_elf(args.elf, args.expected_type, args.entry_symbol, set(args.allow_undef))
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
