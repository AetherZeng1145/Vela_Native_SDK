#!/usr/bin/env python3
"""
Fast HTTP-Range & local-cache extractor for Xiaomi MiWear / Vela OTA firmware (.bin).

Supports BOTH Xiaomi wearable OTA container formats:
  1. Standard ZIP (`PK\x03\x04`) — fetches Central Directory (last 64 KB) + AP binaries.
  2. Xiaomi `0x7E5A5A60` (`ZZZ~`) container — fetches outer header, `ZZZ~` table,
     and ONLY `/data/ota/app/vela_ap.bin` (which is itself a single-file ZIP).
"""

import io
import json
import os
import struct
import subprocess
import sys
import tempfile
import zipfile
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DATA_JSON = ROOT / "firmware" / "data.json"
OUT_BASE = ROOT / "firmware" / "extracted"
DL_DIR = ROOT / "firmware" / "downloads"

TARGET_DEVICES = [
    ("band9pro",     "miwear.watch.n67cn", "小米手环 9 Pro"),
    ("band10",       "miwear.watch.o66cn", "小米手环 10"),
    ("band10pro",    "miwear.watch.p67cn", "小米手环 10 Pro"),
    ("band11",       "miwear.watch.q66cn", "小米手环 11"),
    ("redmiwatch5",  "miwear.watch.o65",   "REDMI Watch 5"),
    ("redmiwatch6",  "miwear.watch.p65",   "REDMI Watch 6"),
]


def _curl_range_single(url: str, start: int, end: int) -> bytes:
    with tempfile.NamedTemporaryFile(delete=False) as tf:
        tmp = tf.name
    try:
        cmd = [
            "curl.exe", "-sSL", "--fail", "--ssl-no-revoke",
            "--retry", "5", "--retry-delay", "2",
            "--connect-timeout", "20", "--max-time", "90",
            "-r", f"{start}-{end}",
            "-o", tmp,
            url,
        ]
        rc = subprocess.call(cmd)
        if rc != 0:
            raise RuntimeError(f"curl range {start}-{end} exited with code {rc}")
        return Path(tmp).read_bytes()
    finally:
        if os.path.exists(tmp):
            os.remove(tmp)


def curl_range(url: str, start: int, end: int, chunk_size: int = 256 * 1024, workers: int = 6) -> bytes:
    """Fetch [start, end] inclusive in parallel 256 KB resumable slices."""
    total = end - start + 1
    if total <= chunk_size:
        return _curl_range_single(url, start, end)
    from concurrent.futures import ThreadPoolExecutor
    ranges = []
    pos = start
    while pos <= end:
        hi = min(end, pos + chunk_size - 1)
        ranges.append((pos, hi))
        pos = hi + 1
    results = [b""] * len(ranges)
    done_cnt = 0

    def fetch_one(idx_rng):
        idx, (lo, hi) = idx_rng
        return idx, _curl_range_single(url, lo, hi)

    with ThreadPoolExecutor(max_workers=workers) as ex:
        for idx, data in ex.map(fetch_one, enumerate(ranges)):
            results[idx] = data
            done_cnt += 1
            if done_cnt % 4 == 0 or done_cnt == len(ranges):
                print(f"    chunk {done_cnt}/{len(ranges)} ({sum(len(x) for x in results)/1048576:.2f}/{total/1048576:.2f} MB)", flush=True)
    return b"".join(results)


def parse_zip_cd(tail: bytes, total_size: int):
    eocd_pos = tail.rfind(b"PK\x05\x06")
    if eocd_pos == -1:
        return None
    (
        sig, disk_no, cd_disk, entries_disk, entries_total,
        cd_size, cd_offset, comment_len
    ) = struct.unpack_from("<IHHHHIIH", tail, eocd_pos)

    tail_start = total_size - len(tail)
    if cd_offset < tail_start:
        return ("NEED_MORE", cd_offset, cd_size)

    cd_rel = cd_offset - tail_start
    entries = []
    pos = cd_rel
    for _ in range(entries_total):
        if tail[pos:pos+4] != b"PK\x01\x02":
            break
        (
            _sig, ver_made, ver_need, flags, method, mtime, mdate,
            crc, csize, usize, nlen, elen, clen, disk_start,
            iattr, eattr, lfh_offset
        ) = struct.unpack_from("<IHHHHHHIIIHHHHHII", tail, pos)
        name = tail[pos+46:pos+46+nlen].decode("utf-8", errors="replace")
        entries.append({
            "name": name,
            "method": method,
            "flags": flags,
            "crc": crc,
            "csize": csize,
            "usize": usize,
            "lfh_offset": lfh_offset,
        })
        pos += 46 + nlen + elen + clen
    return entries


def extract_entry_from_bytes(lfh_blob: bytes, entry: dict) -> bytes:
    sig, ver, flags, method, mtime, mdate, crc, csize, usize, nlen, elen = struct.unpack_from(
        "<IHHHHHIIIHH", lfh_blob, 0
    )
    assert sig == 0x04034B50, f"Bad LFH sig 0x{sig:08X}"
    dstart = 30 + nlen + elen
    comp = lfh_blob[dstart : dstart + entry["csize"]]
    if method == 0:
        return comp
    elif method == 8:
        return zlib.decompress(comp, -15)
    else:
        raise ValueError(f"Unsupported ZIP method {method}")


def is_wanted_zip_entry(entry: dict) -> bool:
    base = os.path.basename(entry["name"]).lower()
    if base in ("ota.sh", "vela_ap.bin", "vela_ota.bin", "ap.bin", "manifest.json", "version.txt", "ota.json"):
        return True
    if base.endswith(".sh"):
        return True
    if "vela_ap" in base and base.endswith(".bin") and entry["csize"] < 35 * 1024 * 1024:
        return True
    return False


def extract_zzz_container(url: str, total_size: int, head: bytes, out_dir: Path, meta: dict):
    """Extract vela_ap.bin from Xiaomi 0x7E5A5A60 / ZZZ~ container via HTTP Range."""
    part1_off, part1_sz, part2_off, part2_sz = struct.unpack_from("<4I", head, 0x4C)
    print(f"  [0x7E5A5A60] part1=0x{part1_off:X}(sz=0x{part1_sz:X}) part2=0x{part2_off:X}(sz=0x{part2_sz:X})", flush=True)
    # Fetch ZZZ~ directory table (up to 64 KB)
    tbl = curl_range(url, part2_off, min(total_size - 1, part2_off + 65536 - 1))
    assert tbl[:4] == b"ZZZ~", f"Unexpected part2 magic {tbl[:4]!r}"
    entries = []
    pos = 0x50
    first_data_off = None
    while pos + 0x80 <= len(tbl):
        if first_data_off is not None and pos >= first_data_off:
            break
        etype, eflags, eoff, esize = struct.unpack_from("<HHII", tbl, pos)
        if esize == 0 and eoff == 0:
            break
        path = tbl[pos+12:pos+128].split(b"\x00", 1)[0].decode("utf-8", errors="replace")
        if first_data_off is None:
            first_data_off = eoff
        entries.append({"type": etype, "flags": eflags, "offset": eoff, "size": esize, "path": path})
        pos += 0x80
    print(f"  ZZZ~ entries: {len(entries)}", flush=True)
    meta["container"] = "0x7E5A5A60"
    meta["entries"] = entries
    (out_dir / "firmware_meta.json").write_text(json.dumps(meta, indent=2, ensure_ascii=False), encoding="utf-8")

    for e in entries:
        if "vela_ap.bin" in e["path"] or e["path"].endswith("/ap.bin"):
            abs_start = part2_off + e["offset"]
            abs_end = abs_start + e["size"] - 1
            print(f"  Range-fetching {e['path']} ({e['size']/1048576:.2f} MB)...", flush=True)
            blob = curl_range(url, abs_start, abs_end)
            if blob[:4] == b"PK\x03\x04":
                with zipfile.ZipFile(io.BytesIO(blob)) as zf:
                    raw = zf.read(zf.namelist()[0])
            else:
                raw = blob
            out_fp = out_dir / "vela_ap.bin"
            out_fp.write_bytes(raw)
            print(f"  -> Saved vela_ap.bin ({len(raw)} bytes)", flush=True)


def process_device(slug: str, code: str, label: str, devices_map: dict):
    dev = devices_map.get(code)
    if not dev:
        print(f"[SKIP] {slug} ({code}): not found in data.json")
        return
    # Always select the newest release that provides a FULL firmware (skip incremental-only releases!)
    rel = next((r for r in dev.get("releases", []) if r.get("full")), None)
    if not rel:
        print(f"[SKIP] {slug} ({code}): no full firmware release found")
        return
    finfo = rel["full"][0]
    url = finfo["url"]
    total_size = finfo["size"]
    version = rel["version"]
    out_dir = OUT_BASE / slug
    out_dir.mkdir(parents=True, exist_ok=True)
    meta_path = out_dir / "firmware_meta.json"

    print(f"\n=== {label} [{slug}] ({code} {version}, {total_size/1048576:.2f} MB) ===", flush=True)
    if (out_dir / "vela_ap.bin").exists() and (out_dir / "vela_ap.bin").stat().st_size > 1_000_000:
        print(f"  [CACHED] vela_ap.bin ({(out_dir / 'vela_ap.bin').stat().st_size} bytes)", flush=True)
        return

    meta = {
        "slug": slug,
        "code": code,
        "name": label,
        "version": version,
        "archive_file": finfo["file"],
        "archive_size": total_size,
        "archive_hash": finfo["hash"],
        "archive_url": url,
    }

    head = curl_range(url, 0, 255)
    if head[:4] == b"`ZZ~":
        extract_zzz_container(url, total_size, head, out_dir, meta)
        return

    if head[:4] != b"PK\x03\x04":
        print(f"  [UNKNOWN FORMAT] magic={head[:16].hex(' ')}", flush=True)
        return

    tail = curl_range(url, max(0, total_size - 65536), total_size - 1)
    parsed = parse_zip_cd(tail, total_size)
    if isinstance(parsed, tuple) and parsed[0] == "NEED_MORE":
        _, cd_off, _ = parsed
        tail = curl_range(url, cd_off, total_size - 1)
        parsed = parse_zip_cd(tail, total_size)
    if not parsed:
        print("  [ERROR] Could not parse ZIP CD", flush=True)
        return

    print("  ZIP entries:", flush=True)
    for e in parsed:
        print(f"    - {e['name']:32s} off=0x{e['lfh_offset']:08X} csize={e['csize']:10d} usize={e['usize']:10d}", flush=True)

    meta["container"] = "zip"
    meta["entries"] = parsed
    meta_path.write_text(json.dumps(meta, indent=2, ensure_ascii=False), encoding="utf-8")

    for e in parsed:
        if not is_wanted_zip_entry(e):
            continue
        out_fp = out_dir / os.path.basename(e["name"])
        if out_fp.exists() and out_fp.stat().st_size == e["usize"]:
            print(f"  [CACHED] {out_fp.name}", flush=True)
            continue
        start = e["lfh_offset"]
        end = min(total_size - 1, start + 1024 + e["csize"])
        print(f"  Range-fetching {e['name']} ({e['csize']/1048576:.2f} MB)...", flush=True)
        blob = curl_range(url, start, end)
        raw = extract_entry_from_bytes(blob, e)
        out_fp.write_bytes(raw)
        print(f"  -> Saved {out_fp.name} ({len(raw)} bytes)", flush=True)


def main():
    d = json.load(open(DATA_JSON, encoding="utf-8"))
    devices_map = {x["code"]: x for x in d["devices"]}
    only = set(sys.argv[1:]) if len(sys.argv) > 1 else None
    for slug, code, label in TARGET_DEVICES:
        if only and slug not in only:
            continue
        try:
            process_device(slug, code, label, devices_map)
        except Exception as e:
            print(f"  [ERROR] {slug}: {e}", flush=True)


if __name__ == "__main__":
    main()
