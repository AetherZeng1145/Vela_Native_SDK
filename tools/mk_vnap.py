#!/usr/bin/env python3
"""
mk_vnap.py -- Convert a verified ARM ET_REL module (.elf) into a self-relocating
flat binary (.vnap) + pure-NSH bootstrap script (.sh) for Xiaomi Vela devices
without built-in `insmod` (Band 11, Band 10, Band 9 Pro).

Memory model (BES2700iMP dual-bus PSRAM):
  - D-Bus (RW): `D = malloc(total_mem)` -> 0x3Cxxxxxx
  - I-Bus (RX): `I = D - 0x20000000`    -> 0x1Cxxxxxx
  - Entry call: `((int (*)(uint32_t, uint32_t))(I | 1))(D, I)`

Layout of .vnap:
  0x00..0x47 : Thumb-2 self-relocating trampoline `_vnap_entry(D, I)`
  0x48..0x5F : 6 x uint32_t header:
                 [0] init_off   (offset of module_initialize | 1)
                 [1] reloc_off  (file offset of reloc table == _vnap_bss_start)
                 [2] n_data_rel (count of offsets needing += D)
                 [3] n_code_rel (count of offsets needing += I)
                 [4] bss_start  (== _vnap_bss_start)
                 [5] bss_end    (== _vnap_bss_end)
  0x60..     : .text, .rodata, .data, .init_array (linked at VMA 0x60)
  reloc_off  : uint32_t data_relocs[n_data_rel], uint32_t code_relocs[n_code_rel]
"""

import json
import os
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
GCC = ROOT / "toolchains" / "bin" / "arm-none-eabi-gcc.exe"
LD = ROOT / "toolchains" / "bin" / "arm-none-eabi-ld.exe"
OBJCOPY = ROOT / "toolchains" / "bin" / "arm-none-eabi-objcopy.exe"
OBJDUMP = ROOT / "toolchains" / "bin" / "arm-none-eabi-objdump.exe"
VNAP_LD = ROOT / "cmake" / "vela_vnap.ld"

TRAMPOLINE_C = r"""
#include <stdint.h>

__attribute__((section(".entry"), used, noinline))
int _vnap_entry(uint32_t dbus, uint32_t ibus)
{
    const uint32_t *hdr = (const uint32_t *)(dbus + 0x80u);
    uint32_t init_off  = hdr[0];
    uint32_t reloc_off = hdr[1];
    uint32_t n_data    = hdr[2];
    uint32_t n_code    = hdr[3];
    uint32_t bss_start = hdr[4];
    uint32_t bss_end   = hdr[5];

    const uint32_t *rel = (const uint32_t *)(dbus + reloc_off);
    uint32_t n_tot = n_data + n_code;
    for (uint32_t i = 0; i < n_tot; i++) {
        *(uint32_t *)(dbus + rel[i]) += (i < n_data) ? dbus : ibus;
    }

    uint32_t *p = (uint32_t *)(dbus + bss_start);
    uint32_t *e = (uint32_t *)(dbus + bss_end);
    while (p < e) {
        *p++ = 0u;
    }

    /* BES2700iMP/iBP dual-bus PSRAM (0x3Cxxxxxx D-Bus / 0x1Cxxxxxx I-Bus):
     * Flush 32KB write-back D-Cache (0x07FFC034) so relocated literal pools
     * reach physical PSRAM, then invalidate I-Cache (0x07FFA038) before jump! */
    volatile uint32_t *ic = (volatile uint32_t *)0x07FFA000u;
    ic[0x2034u >> 2] = 1u; /* 0x07FFC034 DCACHE SYNC_ALL */
    __asm__ volatile ("dsb sy" ::: "memory");
    ic[0x0038u >> 2] = 1u; /* 0x07FFA038 ICACHE INVALIDATE_ALL */
    __asm__ volatile ("dsb sy\n\tisb sy" ::: "memory");
    int (*init_fn)(void) = (int (*)(void))(ibus + init_off);
    return init_fn();
}
"""

NSH_STUB_C = r"""
#include <stdint.h>

#define SCRATCH_BASE  0x3DFFFC00u
#define PARAM_FILE_SZ (*(volatile uint32_t *)0x3DFFFEF0u)
#define PARAM_MEM_SZ  (*(volatile uint32_t *)0x3DFFFEF4u)
#define STATUS_OUT    ((volatile uint32_t *)0x3DFFFEF8u)
#define PATH_BUF      ((const char *)0x3DFFFF00u)

typedef int   (*open_fn_t)(const char *path, int oflags, ...);
typedef int   (*read_fn_t)(int fd, void *buf, uint32_t nbytes);
typedef int   (*close_fn_t)(int fd);
typedef void *(*malloc_fn_t)(uint32_t size);

__attribute__((section(".entry"), used, noinline))
void _nsh_vnap_load(void)
{
    open_fn_t   fn_open   = (open_fn_t)  ((uintptr_t)(ADDR_OPEN)   | 1u);
    read_fn_t   fn_read   = (read_fn_t)  ((uintptr_t)(ADDR_READ)   | 1u);
    close_fn_t  fn_close  = (close_fn_t) ((uintptr_t)(ADDR_CLOSE)  | 1u);
    malloc_fn_t fn_malloc = (malloc_fn_t)((uintptr_t)(ADDR_MALLOC) | 1u);

    uint32_t file_sz = PARAM_FILE_SZ;
    uint32_t mem_sz  = PARAM_MEM_SZ;

    int fd = fn_open(PATH_BUF, 1 /* O_RDONLY */);
    if (fd < 0) {
        STATUS_OUT[0] = 0xE0000001u;
        STATUS_OUT[1] = (uint32_t)fd;
        return;
    }

    uint8_t *buf = (uint8_t *)fn_malloc(mem_sz);
    if (!buf) {
        fn_close(fd);
        STATUS_OUT[0] = 0xE0000002u;
        return;
    }

    uint32_t off = 0u;
    while (off < file_sz) {
        int n = fn_read(fd, buf + off, file_sz - off);
        if (n <= 0) break;
        off += (uint32_t)n;
    }
    fn_close(fd);

    /* Flush newly loaded .vnap from write-back D-Cache to PSRAM & drop stale I-Cache */
    *(volatile uint32_t *)0x07FFC034u = 1u;
    __asm__ volatile ("dsb sy" ::: "memory");
    *(volatile uint32_t *)0x07FFA038u = 1u;
    __asm__ volatile ("dsb sy\n\tisb sy" ::: "memory");
    uint32_t dbus = (uint32_t)(uintptr_t)buf;
    uint32_t ibus = dbus - 0x20000000u;
    int (*entry)(uint32_t, uint32_t) = (int (*)(uint32_t, uint32_t))(ibus | 1u);
    int rc = entry(dbus, ibus);
    STATUS_OUT[0] = dbus;
    STATUS_OUT[1] = (uint32_t)rc;
}
"""


def _tool_env(work_dir: Path) -> dict:
    env = os.environ.copy()
    w = str(work_dir.resolve())
    env["TMP"] = w
    env["TEMP"] = w
    env["TMPDIR"] = w
    return env


def compile_trampoline(work_dir: Path) -> bytes:
    c_fp = work_dir / "tramp.c"
    o_fp = work_dir / "tramp.o"
    b_fp = work_dir / "tramp.bin"
    c_fp.write_text(TRAMPOLINE_C, encoding="utf-8")
    env = _tool_env(work_dir)
    subprocess.check_call([
        str(GCC), "-mcpu=cortex-m33", "-mthumb", "-Os",
        "-ffreestanding", "-nostdlib", "-fno-builtin",
        "-c", str(c_fp), "-o", str(o_fp),
    ], env=env)
    subprocess.check_call([
        str(OBJCOPY), "-O", "binary", "-j", ".entry", str(o_fp), str(b_fp),
    ], env=env)
    raw = b_fp.read_bytes()
    if len(raw) > 0x80:
        raise RuntimeError(f"Trampoline too large: {len(raw)} bytes (max 0x80)")
    return raw.ljust(0x80, b"\x00")


def compile_nsh_stub(work_dir: Path, open_addr: int, read_addr: int, close_addr: int, malloc_addr: int) -> bytes:
    c_fp = work_dir / "stub.c"
    o_fp = work_dir / "stub.o"
    e_fp = work_dir / "stub.elf"
    b_fp = work_dir / "stub.bin"
    c_fp.write_text(NSH_STUB_C, encoding="utf-8")
    env = _tool_env(work_dir)
    subprocess.check_call([
        str(GCC), "-mcpu=cortex-m33", "-mthumb", "-Os",
        "-ffreestanding", "-nostdlib", "-fno-builtin", "-mword-relocations",
        f"-DADDR_OPEN=0x{open_addr:08X}u",
        f"-DADDR_READ=0x{read_addr:08X}u",
        f"-DADDR_CLOSE=0x{close_addr:08X}u",
        f"-DADDR_MALLOC=0x{malloc_addr:08X}u",
        "-c", str(c_fp), "-o", str(o_fp),
    ], env=env)
    subprocess.check_call([
        str(LD), "--no-warn-rwx-segments", "-Ttext=0x1DFFFC00", "-e", "_nsh_vnap_load",
        str(o_fp), "-o", str(e_fp),
    ], env=env)
    subprocess.check_call([
        str(OBJCOPY), "-O", "binary", str(e_fp), str(b_fp),
    ], env=env)
    raw = b_fp.read_bytes()
    if len(raw) > 0x2E0:
        raise RuntimeError(f"NSH stub too large: {len(raw)} bytes")
    if len(raw) % 4:
        raw += b"\x00" * (4 - (len(raw) % 4))
    return raw


def parse_elf32(data: bytes):
    e_shoff = struct.unpack_from("<I", data, 32)[0]
    e_shentsize, e_shnum, e_shstrndx = struct.unpack_from("<HHH", data, 46)
    shdrs = []
    for i in range(e_shnum):
        off = e_shoff + i * e_shentsize
        fields = struct.unpack_from("<IIIIIIIIII", data, off)
        shdrs.append({
            "idx": i,
            "name_off": fields[0], "type": fields[1], "flags": fields[2],
            "addr": fields[3], "offset": fields[4], "size": fields[5],
            "link": fields[6], "info": fields[7], "addralign": fields[8], "entsize": fields[9],
        })
    shstr_off = shdrs[e_shstrndx]["offset"]
    for sh in shdrs:
        end = data.find(b"\x00", shstr_off + sh["name_off"])
        sh["name"] = data[shstr_off + sh["name_off"] : end].decode("utf-8", errors="replace")

    sym_sec = next(s for s in shdrs if s["type"] == 2)  # SHT_SYMTAB
    str_sec = shdrs[sym_sec["link"]]
    syms = []
    for i in range(sym_sec["size"] // 16):
        st_name, st_val, st_size, st_info, st_other, st_shndx = struct.unpack_from(
            "<IIIBBH", data, sym_sec["offset"] + i * 16
        )
        end = data.find(b"\x00", str_sec["offset"] + st_name)
        name = data[str_sec["offset"] + st_name : end].decode("utf-8", errors="replace")
        syms.append({
            "name": name, "value": st_val, "size": st_size,
            "bind": st_info >> 4, "type": st_info & 0xF, "shndx": st_shndx,
        })
    return shdrs, syms


def build_vnap(elf_path: Path, out_vnap: Path, sym_json: Path = None, device_path: str = None, out_sh: Path = None):
    import shutil
    out_vnap.parent.mkdir(parents=True, exist_ok=True)
    td = out_vnap.parent / ".vnap_tmp"
    if td.exists():
        shutil.rmtree(td)
    td.mkdir(parents=True, exist_ok=True)
    try:
        linked_elf = td / "linked.elf"
        subprocess.check_call([
            str(LD), "--no-warn-rwx-segments", "-q", "-T", str(VNAP_LD),
            str(elf_path), "-o", str(linked_elf),
        ], env=_tool_env(td))
        raw_elf = linked_elf.read_bytes()
        shdrs, syms = parse_elf32(raw_elf)

        sym_map = {s["name"]: s["value"] for s in syms if s["name"]}
        for req in ("_vnap_text_start", "_vnap_text_end", "_vnap_bss_start", "_vnap_bss_end", "module_initialize"):
            if req not in sym_map:
                raise RuntimeError(f"Missing required symbol {req!r} in linked ELF")

        text_start = sym_map["_vnap_text_start"]
        text_end = sym_map["_vnap_text_end"]
        bss_start = sym_map["_vnap_bss_start"]
        bss_end = sym_map["_vnap_bss_end"]
        init_off = sym_map["module_initialize"] | 1

        # Build flat binary buffer from 0x00 .. bss_start
        img = bytearray(bss_start)
        tramp = compile_trampoline(td)
        img[0:0x80] = tramp

        for sh in shdrs:
            # SHT_PROGBITS (1) or SHT_INIT_ARRAY (14), SHF_ALLOC (2)
            if sh["type"] in (1, 14) and (sh["flags"] & 2) and sh["size"] > 0:
                a = sh["addr"]
                if a < 0xA0 or a + sh["size"] > bss_start:
                    raise RuntimeError(f"Section {sh['name']} [0x{a:X}..0x{a+sh['size']:X}] out of bounds")
                img[a : a + sh["size"]] = raw_elf[sh["offset"] : sh["offset"] + sh["size"]]

        # Collect all R_ARM_ABS32 relocations from .rel.* sections targeting ALLOC sections
        data_relocs = []
        code_relocs = []
        ALLOWED_PC_REL = {0, 10, 28, 29, 30, 40, 102}  # NONE, THM_CALL, CALL, JUMP24, THM_JUMP24, V4BX, THM_JUMP11
        text_shndx = next(s["idx"] for s in shdrs if s["name"] == ".text")

        for sh in shdrs:
            if sh["type"] != 9:  # SHT_REL
                continue
            target_sec = shdrs[sh["info"]]
            if not (target_sec["flags"] & 2):  # skip non-ALLOC (.debug, .comment, etc.)
                continue
            for i in range(sh["size"] // 8):
                r_offset, r_info = struct.unpack_from("<II", raw_elf, sh["offset"] + i * 8)
                r_type = r_info & 0xFF
                r_sym = r_info >> 8
                if r_type in ALLOWED_PC_REL:
                    continue
                if r_type in (2, 38):  # R_ARM_ABS32, R_ARM_TARGET1 (.init_array)
                    sym = syms[r_sym]
                    val = struct.unpack_from("<I", img, r_offset)[0]
                    if sym["shndx"] == text_shndx or (text_start <= (val & ~1) < text_end):
                        code_relocs.append(r_offset)
                    else:
                        data_relocs.append(r_offset)
                else:
                    raise RuntimeError(
                        f"Unsupported ARM reloc type {r_type} at 0x{r_offset:X} in {target_sec['name']} "
                        f"(sym={syms[r_sym]['name']!r}); ensure -mword-relocations is enabled!"
                    )

        # Deduplicate preserving order (just in case)
        data_relocs = sorted(set(data_relocs))
        code_relocs = sorted(set(code_relocs))

        # Write 24-byte VNAP header at 0x80..0x97
        struct.pack_into(
            "<6I", img, 0x80,
            init_off, bss_start, len(data_relocs), len(code_relocs), bss_start, bss_end
        )

        # Append reloc table at reloc_off (== bss_start)
        rel_blob = struct.pack(f"<{len(data_relocs) + len(code_relocs)}I", *(data_relocs + code_relocs))
        vnap_bytes = bytes(img) + rel_blob
        total_mem = max(bss_end, len(vnap_bytes))
        total_mem = (total_mem + 15) & ~15

        out_vnap.parent.mkdir(parents=True, exist_ok=True)
        out_vnap.write_bytes(vnap_bytes)

        print(
            f"[VNAP] {out_vnap.name}: file={len(vnap_bytes)}B  ram={total_mem}B  "
            f"init=0x{init_off:X}  data_rel={len(data_relocs)}  code_rel={len(code_relocs)}  "
            f"bss=0x{bss_start:X}..0x{bss_end:X}"
        )

        # Optionally generate pure-NSH loader script (`mw` + `exec`)
        if sym_json and out_sh:
            syms_d = json.loads(sym_json.read_text(encoding="utf-8"))["code"]
            stub = compile_nsh_stub(
                td,
                int(syms_d["open"], 16),
                int(syms_d["read"], 16),
                int(syms_d["close"], 16),
                int(syms_d["malloc"], 16),
            )
            dev_path = device_path or f"/data/{out_vnap.name}"
            path_bytes = dev_path.encode("utf-8") + b"\x00"
            if len(path_bytes) % 4:
                path_bytes += b"\x00" * (4 - (len(path_bytes) % 4))

            lines = [
                f"# Auto-generated NSH VNAP loader for {out_vnap.name}",
                f"# Upload {out_vnap.name} to {dev_path}, then run: source /data/{out_sh.name}",
            ]
            # Write stub at 0x3DFFFC00 (D-Bus; executed via I-Bus 0x1DFFFC01)
            for off in range(0, len(stub), 4):
                w = struct.unpack_from("<I", stub, off)[0]
                lines.append(f"mw {0x3DFFFC00 + off:08x}={w:08x}")
            # Write file_sz & mem_sz parameters
            lines.append(f"mw 3dfffef0={len(vnap_bytes):08x}")
            lines.append(f"mw 3dfffef4={total_mem:08x}")
            lines.append("mw 3dfffef8=00000000")
            lines.append("mw 3dfffefc=00000000")
            # Write path string at 0x3DFFFF00
            for off in range(0, len(path_bytes), 4):
                w = struct.unpack_from("<I", path_bytes, off)[0]
                lines.append(f"mw {0x3DFFFF00 + off:08x}={w:08x}")
            # Sync BES2700 write-back D-Cache & invalidate I-Cache before exec on I-Bus
            lines.append("mw 07ffc034=00000001")
            lines.append("mw 07ffa038=00000001")
            # Execute stub on PSRAM I-Bus (Thumb bit 0 = 1)
            lines.append("exec 0x1dfffc01")
            lines.append("mw 3dfffef8")
            lines.append("mw 3dfffefc")
            out_sh.write_text("\n".join(lines) + "\n", encoding="utf-8")
            print(f"[NSH ] {out_sh.name}: {len(stub)}B stub ({len(lines)} NSH commands) -> {dev_path}")
    finally:
        if td.exists():
            shutil.rmtree(td, ignore_errors=True)


if __name__ == "__main__":
    if len(sys.argv) < 3:
        print("Usage: mk_vnap.py <input.elf> <output.vnap> [symbols.json] [device_path] [output.sh]")
        sys.exit(1)
    build_vnap(
        Path(sys.argv[1]),
        Path(sys.argv[2]),
        Path(sys.argv[3]) if len(sys.argv) > 3 else None,
        sys.argv[4] if len(sys.argv) > 4 else None,
        Path(sys.argv[5]) if len(sys.argv) > 5 else None,
    )
