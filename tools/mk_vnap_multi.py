#!/usr/bin/env python3
"""mk_vnap_multi.py -- Build ONE shared .vnap + compact per-FW binary .vpat patches
+ per-FW NSH loaders so a single compact package works across ALL minor firmwares
of a device family (e.g., Xiaomi Smart Band 9 Pro 3.1.171 / 3.1.175 / 3.1.187 / 3.1.190).

VPAT binary patch format (tiny, ~0.3-4 KB per minor firmware, pure Lua 5.4 string.unpack):
  Header (12 bytes):
    magic[4]    = "VPAT"
    out_size    = uint32 LE (exact target .vnap file size)
    hunk_count  = uint32 LE
  Hunks (repeated hunk_count times):
    offset      = uint32 LE
    length      = uint16 LE
    data[length]= raw replacement bytes

Applying base.vnap + patch_<ver>.vpat reproduces the target firmware's compiled .vnap
BIT-FOR-BIT (verified by SHA-256 during build!).
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import shutil
import struct
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import mk_vnap  # noqa: E402

VPAT_MAGIC = b"VPAT"


def sha256(b: bytes) -> str:
    return hashlib.sha256(b).hexdigest()


def make_vpat(base: bytes, target: bytes) -> bytes:
    """Create compact VPAT hunk patch transforming `base` into `target`."""
    hunks: list[tuple[int, bytes]] = []
    n_min = min(len(base), len(target))
    i = 0
    while i < n_min:
        if base[i] != target[i]:
            start = i
            # Merge nearby diffs separated by <= 8 identical bytes to keep hunk table tiny
            end = i + 1
            while end < n_min and (end - start) < 60000:
                if base[end] != target[end]:
                    end += 1
                else:
                    # Look ahead up to 8 bytes
                    nxt = end
                    while nxt < n_min and nxt < end + 8 and base[nxt] == target[nxt]:
                        nxt += 1
                    if nxt < n_min and nxt < end + 8 and base[nxt] != target[nxt]:
                        end = nxt + 1
                    else:
                        break
            hunks.append((start, target[start:end]))
            i = end
        else:
            i += 1
    if len(target) > n_min:
        pos = n_min
        while pos < len(target):
            chunk = target[pos : pos + 60000]
            hunks.append((pos, chunk))
            pos += len(chunk)

    out = bytearray(struct.pack("<4sII", VPAT_MAGIC, len(target), len(hunks)))
    for off, data in hunks:
        out += struct.pack("<IH", off, len(data))
        out += data
    return bytes(out)


def apply_vpat(base: bytes, patch: bytes) -> bytes:
    magic, out_size, hunk_cnt = struct.unpack_from("<4sII", patch, 0)
    if magic != VPAT_MAGIC:
        raise ValueError(f"Bad VPAT magic: {magic!r}")
    buf = bytearray(out_size)
    copy_n = min(len(base), out_size)
    buf[:copy_n] = base[:copy_n]
    pos = 12
    for _ in range(hunk_cnt):
        off, length = struct.unpack_from("<IH", patch, pos)
        pos += 6
        buf[off : off + length] = patch[pos : pos + length]
        pos += length
    if pos != len(patch):
        raise ValueError("Trailing bytes in VPAT")
    return bytes(buf)


def build_elf_for_fw(app_dir: Path, target_slug: str, fw_ver: str, build_dir: Path) -> Path:
    fw_int = re.sub(r"[^0-9]", "", fw_ver)
    tmp_dir = build_dir / "tmp"
    tmp_dir.mkdir(parents=True, exist_ok=True)
    env = os.environ.copy()
    env["TEMP"] = env["TMP"] = env["TMPDIR"] = str(tmp_dir)
    py_scripts = Path(sys.executable).parent / "Scripts"
    env["PATH"] = str(py_scripts) + os.pathsep + env.get("PATH", "")
    cmake_exe = shutil.which("cmake", path=env["PATH"]) or str(py_scripts / "cmake.exe")
    ninja_exe = shutil.which("ninja", path=env["PATH"]) or str(py_scripts / "ninja.exe")
    toolchain = ROOT / "cmake" / "arm-vela-toolchain.cmake"

    # Override VELA_FW_VERSION for this minor firmware build via CMAKE_C_FLAGS
    cfg = [
        cmake_exe, "-G", "Ninja",
        f"-DCMAKE_MAKE_PROGRAM={ninja_exe}",
        f"-DCMAKE_TOOLCHAIN_FILE={toolchain}",
        f"-DPython3_EXECUTABLE={sys.executable}",
        f"-DVELA_SDK_ROOT={ROOT}",
        f"-DVELA_TARGET={target_slug}",
        f"-DVELA_FW_VERSION_OVERRIDE={fw_int}",
        "-S", str(app_dir),
        "-B", str(build_dir),
    ]
    subprocess.check_call(cfg, env=env, stdout=subprocess.DEVNULL)
    subprocess.check_call([cmake_exe, "--build", str(build_dir)], env=env, stdout=subprocess.DEVNULL)
    elfs = list(build_dir.glob("*.elf"))
    if not elfs:
        raise RuntimeError(f"No .elf produced in {build_dir}")
    # Verify ELF
    subprocess.check_call([sys.executable, str(ROOT / "tools" / "verify_elf.py"), str(elfs[0])], stdout=subprocess.DEVNULL)
    return elfs[0]


def main():
    ap = argparse.ArgumentParser(description="Build universal multi-firmware VNAP + compact VPAT patches")
    ap.add_argument("--app-dir", required=True)
    ap.add_argument("--target", default="band9pro")
    ap.add_argument("--versions", nargs="+", required=True)
    ap.add_argument("--base-version", required=True)
    ap.add_argument("--device-path", default="/data/vela_maps_band9pro.vnap")
    ap.add_argument("--out-dir", required=True)
    args = ap.parse_args()

    app_dir = Path(args.app_dir).resolve()
    out_dir = Path(args.out_dir).resolve()
    out_dir.mkdir(parents=True, exist_ok=True)
    multi_syms_path = ROOT / "targets" / args.target / "multi_fw_symbols.json"
    multi_syms = json.loads(multi_syms_path.read_text(encoding="utf-8"))

    work_root = out_dir / ".multi_build"
    vnap_bytes: dict[str, bytes] = {}
    loader_cmds: dict[str, list[str]] = {}
    ram_sizes: dict[str, int] = {}

    for ver in args.versions:
        if ver not in multi_syms:
            raise KeyError(f"Firmware {ver} missing from {multi_syms_path}")
        bdir = work_root / f"fw_{ver}"
        print(f"[{ver}] Building ELF + VNAP...", flush=True)
        elf = build_elf_for_fw(app_dir, args.target, ver, bdir)
        sym_tmp = bdir / "symbols.json"
        sym_tmp.write_text(json.dumps(multi_syms[ver], indent=2), encoding="utf-8")
        vnap_tmp = bdir / f"app_{ver}.vnap"
        sh_tmp = bdir / f"load_{ver}.sh"
        mk_vnap.build_vnap(elf, vnap_tmp, sym_tmp, args.device_path, sh_tmp)
        raw = vnap_tmp.read_bytes()
        vnap_bytes[ver] = raw
        cmds = [
            ln.strip() for ln in sh_tmp.read_text(encoding="utf-8").splitlines()
            if ln.strip() and not ln.lstrip().startswith("#")
        ]
        loader_cmds[ver] = cmds
        bss_end = struct.unpack_from("<I", raw, 0x80 + 20)[0]
        ram_sizes[ver] = bss_end

    base_ver = args.base_version
    base_raw = vnap_bytes[base_ver]
    base_vnap_name = Path(args.device_path).name
    (out_dir / base_vnap_name).write_bytes(base_raw)

    fw_entries = {}
    for ver in args.versions:
        target_raw = vnap_bytes[ver]
        entry = {
            "vnap_size": len(target_raw),
            "ram_size": ram_sizes[ver],
            "sha256": sha256(target_raw),
            "loader": loader_cmds[ver],
            "patch": None,
            "patch_size": 0,
        }
        if ver != base_ver:
            if target_raw == base_raw:
                raise RuntimeError(
                    f"SAFETY FAIL: compiled .vnap for {ver} is byte-identical to {base_ver}! "
                    "Check VELA_FW_VERSION_OVERRIDE / symbols_dispatch.h!"
                )
            patch = make_vpat(base_raw, target_raw)
            rebuilt = apply_vpat(base_raw, patch)
            if rebuilt != target_raw:
                raise RuntimeError(f"VPAT round-trip mismatch for {ver}!")
            pname = f"patch_{ver}.vpat"
            (out_dir / pname).write_bytes(patch)
            entry["patch"] = pname
            entry["patch_size"] = len(patch)
            print(f"  [VPAT {ver}] {len(patch):,} B patch -> round-trip SHA-256 EXACT ({entry['sha256'][:12]})")
        else:
            print(f"  [BASE {ver}] {len(base_raw):,} B shared VNAP ({entry['sha256'][:12]})")
        fw_entries[ver] = entry

    manifest = {
        "target": args.target,
        "base_version": base_ver,
        "base_vnap": base_vnap_name,
        "device_path": args.device_path,
        "versions": fw_entries,
    }
    (out_dir / "multi_manifest.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    shutil.rmtree(work_root, ignore_errors=True)
    print(f"\nUniversal Multi-FW VNAP bundle ready in {out_dir} ({len(args.versions)} versions)!")


if __name__ == "__main__":
    main()
