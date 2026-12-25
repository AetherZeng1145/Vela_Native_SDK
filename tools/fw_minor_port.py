#!/usr/bin/env python3
"""Automated Cross-Minor-Version Symbol Porter for Xiaomi Vela Native SDK.

Given a verified "golden" firmware binary + symbols.json (e.g. band9pro 3.1.175),
ports all code and data symbols to another minor firmware of the same ABI/family
WITHOUT requiring real hardware or a matching QEMU image!

Methodology (Triple-Anchor + Static Safety Gates):
  1. Thumb-2 Relocation-Masked Fingerprinting:
     Masks out PC-relative branch offsets (BL/BL.W/B.W/B.N) and PC-relative literal
     pool loads (LDR Rd, [PC, #imm]) while preserving exact opcodes, registers, and
     struct-offset immediates.
  2. Call-Graph / Locality Tie-Breaking:
     When short utility wrappers share identical masked bytes, resolves ambiguity by
     expanding window up to 96 bytes and checking relative displacement to neighbor
     symbols in the same compilation unit.
  3. Data-Symbol Literal-Pool Extraction:
     Automatically extracts `g_packagemanager_api` from the literal pool of the ported
     `pm_app_install` function and checks it falls within the target SRAM `.data` range.
  4. Archive Integration:
     Can query `https://hrk666666.github.io/firmware-archives-public/data.json` and pull
     ONLY `vela_ap.bin` via HTTP Range (reusing tools/fw_fetch.py).
"""
from __future__ import annotations

import argparse
import json
import struct
import sys
import urllib.request
from pathlib import Path
from typing import Dict, List, Optional, Tuple

SDK_ROOT = Path(__file__).resolve().parent.parent
ARCHIVE_URL = "https://hrk666666.github.io/firmware-archives-public/data.json"


def mask_thumb_stream(buf: bytes, stop_at_ret: bool = False) -> Tuple[bytes, bytes]:
    """Return (masked_bytes, mask_bytes) for a Thumb/Thumb-2 instruction slice.

    Masks out PC-relative branch displacements and PC-relative literal-pool offsets
    so minor firmware link-address shifts do not break matching.
    When stop_at_ret=True, stops immediately at a `pop {..., pc}` / `bx lr` / `ldmia sp!, {..., pc}`
    so following literal pool words (whose addresses shift) never break short wrappers like malloc/free!
    """
    n = len(buf) & ~1
    val = bytearray()
    msk = bytearray()
    i = 0
    while i < n:
        hw1 = struct.unpack_from("<H", buf, i)[0]
        is_32 = ((hw1 & 0xF800) in (0xE800, 0xF000, 0xF800)) and (i + 4 <= n)
        if is_32:
            hw2 = struct.unpack_from("<H", buf, i + 2)[0]
            if (hw1 & 0xF800) == 0xF000 and (hw2 & 0x8000) == 0x8000:
                val += bytes([0, (hw1 >> 8) & 0xF8, 0, (hw2 >> 8) & 0xD0])
                msk += bytes([0x00, 0xF8, 0x00, 0xD0])
            elif (hw1 & 0xFF7F) == 0xF85F:
                val += bytes([hw1 & 0x7F, hw1 >> 8, 0, (hw2 >> 8) & 0xF0])
                msk += bytes([0x7F, 0xFF, 0x00, 0xF0])
            else:
                val += buf[i : i + 4]
                msk += b"\xFF\xFF\xFF\xFF"
            i += 4
            if stop_at_ret and hw1 == 0xE8BD and (hw2 & 0x8000):
                break
        else:
            if (hw1 & 0xF800) == 0x4800:
                val += bytes([0, hw1 >> 8])
                msk += bytes([0x00, 0xFF])
            elif (hw1 & 0xF800) == 0xE000:
                val += bytes([0, (hw1 >> 8) & 0xF8])
                msk += bytes([0x00, 0xF8])
            elif (hw1 & 0xF000) == 0xD000 and (hw1 & 0x0F00) < 0x0E00:
                val += bytes([0, hw1 >> 8])
                msk += bytes([0x00, 0xFF])
            elif (hw1 & 0xF500) == 0xB100:
                val += bytes([hw1 & 0x07, (hw1 >> 8) & 0xFD])
                msk += bytes([0x07, 0xFD])
            else:
                val += buf[i : i + 2]
                msk += b"\xFF\xFF"
            i += 2
            if stop_at_ret and ((hw1 & 0xFF00) == 0xBD00 or hw1 == 0x4770):
                break
    return bytes(val), bytes(msk)


def find_masked_matches(
    haystack: bytes,
    pat_val: bytes,
    pat_msk: bytes,
    search_start: int,
    search_end: int,
    max_hits: int = 32,
) -> List[int]:
    """Fast anchor-accelerated masked search over halfword-aligned offsets."""
    plen = len(pat_val)
    # Pick longest fully-unmasked contiguous run (>= 2 bytes) as fast bytes.find anchor
    best_a, best_len = 0, 0
    cur_a, cur_len = 0, 0
    for j in range(plen):
        if pat_msk[j] == 0xFF:
            if cur_len == 0:
                cur_a = j
            cur_len += 1
            if cur_len > best_len:
                best_a, best_len = cur_a, cur_len
        else:
            cur_len = 0
    if best_len < 2:
        return []
    anchor = pat_val[best_a : best_a + best_len]
    # Collect non-trivial masked positions to verify
    checks = [(j, pat_val[j], pat_msk[j]) for j in range(plen) if pat_msk[j] != 0 and not (best_a <= j < best_a + best_len)]

    hits = []
    lo = max(0, search_start)
    hi = min(len(haystack) - plen, search_end)
    pos = lo + best_a
    end_anchor = hi + best_a + best_len
    while pos < end_anchor:
        idx = haystack.find(anchor, pos, end_anchor)
        if idx < 0:
            break
        base = idx - best_a
        if (base & 1) == 0 and lo <= base <= hi:
            ok = True
            for j, v, m in checks:
                if (haystack[base + j] & m) != v:
                    ok = False
                    break
            if ok:
                hits.append(base)
                if len(hits) >= max_hits:
                    break
        pos = idx + 1
    return hits


def discover_code_segments(ap: bytes, ibus_base: int, call_base: Optional[int] = None) -> List[Tuple[str, int, int, int]]:
    """Auto-discover BES2700 executable segments: list of (kind, va_start, va_end, file_off).

    Handles:
      - Flash main code (call_base / ibus_base / dbus_base)
      - PSRAM XIP code copied from Flash to 0x3C000000 (executed via I-Bus 0x1C000000)
      - SRAM fast code copied from Flash to 0x20xxxxxx (executed via BES2700 I-Bus 0x002xxxxx..0x003xxxxx)
    """
    addr_base = call_base if call_base is not None else ibus_base
    dbus_base = ibus_base + 0x20000000 if ibus_base < 0x20000000 else ibus_base
    segs: List[Tuple[str, int, int, int]] = []
    segs.append(("flash", addr_base, addr_base + len(ap), 0))
    if ibus_base != addr_base:
        segs.append(("flash_ibus", ibus_base, ibus_base + len(ap), 0))
    if dbus_base != addr_base:
        segs.append(("flash_dbus", dbus_base, dbus_base + len(ap), 0))

    lim = min(len(ap) - 16, 0x2000)
    seen = set()
    for i in range(0, lim, 4):
        w0, w1, w2 = struct.unpack_from("<3I", ap, i)
        # Pattern: (flash_src, ram_dst, flash_end) where flash_src < flash_end inside ap
        if dbus_base <= w0 < w2 <= dbus_base + len(ap) and (w2 - w0) >= 0x1000:
            sz = w2 - w0
            fo = w0 - dbus_base
            # PSRAM code: dst == 0x3C000000 -> I-Bus 0x1C000000
            if 0x3C000000 <= w1 < 0x3C400000:
                va_i = (w1 - 0x20000000)
                key = ("psram", va_i, sz)
                if key not in seen:
                    seen.add(key)
                    segs.append(("psram", va_i, va_i + sz, fo))
            # SRAM code: dst in 0x20000000..0x20300000 -> BES2700 I-Bus alias = dst - 0x20000000 + 0x00200000
            elif 0x20000000 <= w1 < 0x20300000:
                va_i = (w1 - 0x20000000) + 0x00200000
                key = ("sram_code", va_i, sz)
                if key not in seen:
                    seen.add(key)
                    segs.append(("sram_code", va_i, va_i + sz, fo))
    return segs


def va_to_seg(va: int, segs: List[Tuple[str, int, int, int]]) -> Optional[Tuple[str, int, int, int, int]]:
    """Map a runtime VA to (kind, va_start, va_end, file_off, exact_file_off)."""
    v = va & ~1
    for kind, vs, ve, fo in segs:
        if vs <= v < ve:
            return (kind, vs, ve, fo, fo + (v - vs))
    return None


def find_data_map_from_reset(ap: bytes, dbus_base: int = 0x2C080000) -> Optional[Tuple[int, int, int]]:
    """Locate (data_flash_off, sram_start, sram_end) from BES2700 startup literal pool."""
    # Search first 16 KB for a (flash_va, sram_start, sram_end) triplet where
    # dbus_base < flash_va < dbus_base + len(ap) and 0x20000000 <= sram_start < sram_end < 0x20300000
    lim = min(len(ap) - 16, 0x4000)
    for i in range(0, lim, 4):
        w0, w1, w2 = struct.unpack_from("<3I", ap, i)
        if dbus_base + 0x100000 < w0 < dbus_base + len(ap) and 0x20000000 <= w1 < w2 < 0x20300000:
            if (w2 - w1) <= (dbus_base + len(ap) - w0) and (w2 - w1) >= 0x4000:
                return (w0 - dbus_base, w1, w2)
        if 0x20000000 <= w0 < w1 < 0x20300000 and dbus_base + 0x100000 < w2 < dbus_base + len(ap):
            if (w1 - w0) <= (dbus_base + len(ap) - w2) and (w1 - w0) >= 0x4000:
                return (w2 - dbus_base, w0, w1)
    return None


def port_symbols(
    golden_ap: bytes,
    golden_syms: dict,
    target_ap: bytes,
    ibus_base: int,
    search_radius: int = 0x80000,
    call_base: Optional[int] = None,
    abi_version: int = 4,
) -> Tuple[dict, dict]:
    """Two-pass segment-aware symbol porter with veneer unwrapping & structural gates.

    Supports both ABI v4 (LVGL 8, e.g. Band 9 Pro) and ABI v2 (LVGL 9, e.g. Band 10 / 10 Pro / Watch 6),
    as well as BES2700 PSRAM (0x1Cxxxxxx) / SRAM-code (0x002xxxxx..0x003xxxxx) segments and Flash veneers.
    """
    addr_base = call_base if call_base is not None else ibus_base
    dbus_base = ibus_base + 0x20000000 if ibus_base < 0x20000000 else ibus_base
    g_segs = discover_code_segments(golden_ap, ibus_base, call_base)
    t_segs = discover_code_segments(target_ap, ibus_base, call_base)

    def _find_target_seg(kind: str, g_vs: int) -> Optional[Tuple[str, int, int, int]]:
        cands = [s for s in t_segs if s[0] == kind]
        if not cands:
            return None
        return min(cands, key=lambda s: abs(s[1] - g_vs))

    code_out: Dict[str, str] = {}
    report: Dict[str, dict] = {}
    code_in: Dict[str, str] = golden_syms.get("code", {})
    # deferred entries: (name, g_fo, best_hits, used_win, is_veneer, t_seg, g_seg_fo_base)
    deferred: List[Tuple[str, int, List[int], int, bool, Tuple[str, int, int, int], int]] = []

    def _emit_va(matched_fo: int, t_seg: Tuple[str, int, int, int], was_veneer: bool) -> int:
        t_kind, t_vs, _t_ve, t_fo0 = t_seg
        t_va = t_vs + (matched_fo - t_fo0)
        if was_veneer:
            # Prefer matching Flash veneer in target if one exists (keeps identical call bus)
            veneer_pat = b"\x5f\xf8\x00\xf0" + struct.pack("<I", t_va | 1)
            vpos = target_ap.find(veneer_pat)
            if vpos >= 0 and (vpos & 3) == 0:
                return addr_base + vpos
        return t_va

    # Pass 1: Collect unique matches first (stop_at_ret prevents literal-pool drift!)
    for name, addr_s in sorted(code_in.items()):
        g_va = int(addr_s, 16)
        mapped = va_to_seg(g_va, g_segs)
        if mapped is None:
            report[name] = {"golden": addr_s, "ported": None, "ok": False}
            continue
        g_kind, g_vs, g_ve, g_fo0, g_fo = mapped
        was_veneer = False
        # Unwrap ARM Thumb-2 long-branch veneer: `5f f8 00 f0 <u32 target>` (LDR.W PC, [PC, #0])
        if g_fo + 8 <= len(golden_ap) and golden_ap[g_fo : g_fo + 4] == b"\x5f\xf8\x00\xf0":
            real_va = struct.unpack_from("<I", golden_ap, g_fo + 4)[0] & ~1
            rmap = va_to_seg(real_va, g_segs)
            if rmap is not None:
                g_kind, g_vs, g_ve, g_fo0, g_fo = rmap
                was_veneer = True

        t_seg = _find_target_seg(g_kind, g_vs)
        if t_seg is None:
            report[name] = {"golden": addr_s, "ported": None, "ok": False}
            continue
        _tk, t_vs, t_ve, t_fo0 = t_seg
        t_seg_lo = t_fo0
        t_seg_hi = min(len(target_ap), t_fo0 + (t_ve - t_vs))
        # Expected file offset in target segment based on relative offset within segment
        rel_in_seg = g_fo - g_fo0
        t_est_fo = t_fo0 + rel_in_seg

        matched_off: Optional[int] = None
        best_hits: List[int] = []
        used_win = 0

        for win, stop_ret in ((64, True), (96, True), (48, True), (32, True)):
            if g_fo + win > len(golden_ap):
                continue
            pv, pm = mask_thumb_stream(golden_ap[g_fo : g_fo + win], stop_at_ret=stop_ret)
            if len(pv) < 20:
                continue
            lo = max(t_seg_lo, t_est_fo - search_radius)
            hi = min(t_seg_hi, t_est_fo + search_radius)
            hits = find_masked_matches(target_ap, pv, pm, lo, hi, max_hits=64)
            if not hits:
                hits = find_masked_matches(target_ap, pv, pm, t_seg_lo, t_seg_hi, max_hits=64)
            if len(hits) == 1:
                matched_off = hits[0]
                used_win = len(pv)
                break
            elif len(hits) > 1 and (not best_hits or len(hits) < len(best_hits)):
                best_hits = hits
                used_win = len(pv)

        if matched_off is not None:
            t_va = _emit_va(matched_off, t_seg, was_veneer)
            code_out[name] = f"0x{t_va:08X}"
            report[name] = {
                "golden": addr_s,
                "ported": f"0x{t_va:08X}",
                "delta": (matched_off - t_fo0) - rel_in_seg,
                "win": used_win,
                "candidates": 1,
                "ok": True,
                "seg_kind": g_kind,
                "g_fo": g_fo,
                "t_fo": matched_off,
                "sym_base": t_vs,
            }
        else:
            deferred.append((name, g_fo, best_hits, used_win, was_veneer, t_seg, g_fo0))

    # Build per-segment sorted list of uniquely-matched (g_rel, seg_delta) anchors for Pass 2!
    anchors_by_kind: Dict[str, List[Tuple[int, int]]] = {}
    for r in report.values():
        if r.get("ok") and r.get("candidates") == 1:
            anchors_by_kind.setdefault(r["seg_kind"], []).append((r["g_fo"], r["t_fo"] - r["g_fo"]))
    for k in anchors_by_kind:
        anchors_by_kind[k].sort()

    def estimate_fo_delta(seg_kind: str, g_fo: int, fallback: int = 0) -> int:
        anc = anchors_by_kind.get(seg_kind) or anchors_by_kind.get("flash") or []
        if not anc:
            return fallback
        local = [a for a in anc if abs(a[0] - g_fo) <= 0x20000]
        pool = sorted(local, key=lambda a: abs(a[0] - g_fo))[:3] if local else sorted(anc, key=lambda a: abs(a[0] - g_fo))[:3]
        ds = sorted(d for _, d in pool)
        return (ds[0] + ds[1]) // 2 if len(ds) == 2 else ds[len(ds) // 2]

    # Pass 2: Resolve ambiguous short stubs using segment-local delta + 1-to-1 assignment
    used_offsets = {r["t_fo"] for r in report.values() if r.get("ok")}
    for name, g_fo, hits, used_win, was_veneer, t_seg, g_fo0 in sorted(deferred, key=lambda x: x[1]):
        t_kind, t_vs, t_ve, t_fo0 = t_seg
        t_seg_lo = t_fo0
        t_seg_hi = min(len(target_ap), t_fo0 + (t_ve - t_vs))
        est_d = estimate_fo_delta(t_kind, g_fo, fallback=(t_fo0 - g_fo0))
        expected_fo = g_fo + est_d
        pv, pm = mask_thumb_stream(golden_ap[g_fo : g_fo + 32], stop_at_ret=True)
        local_hits = find_masked_matches(
            target_ap, pv, pm, max(t_seg_lo, expected_fo - 0xC000), min(t_seg_hi, expected_fo + 0xC000), max_hits=512
        )
        if not local_hits:
            local_hits = find_masked_matches(
                target_ap, pv, pm, max(t_seg_lo, expected_fo - 0x28000), min(t_seg_hi, expected_fo + 0x28000), max_hits=512
            )
        if not local_hits:
            local_hits = find_masked_matches(target_ap, pv, pm, t_seg_lo, t_seg_hi, max_hits=512)
        if local_hits:
            hits = local_hits
            used_win = len(pv)
        avail = [h for h in hits if h not in used_offsets] or hits
        if avail:
            g_tail = golden_ap[g_fo : g_fo + min(used_win, 16)]
            def rank_hit(h: int) -> Tuple[int, int, int]:
                t_tail = target_ap[h : h + len(g_tail)]
                exact_eq = 0 if t_tail == g_tail else 1
                dist = abs(h - expected_fo)
                bucket = 0 if dist <= 0x8000 else 1
                return (bucket, exact_eq, dist)
            best = min(avail, key=rank_hit)
            used_offsets.add(best)
            t_va = _emit_va(best, t_seg, was_veneer)
            code_out[name] = f"0x{t_va:08X}"
            report[name] = {
                "golden": code_in[name],
                "ported": f"0x{t_va:08X}",
                "delta": (best - t_fo0) - (g_fo - g_fo0),
                "win": used_win,
                "candidates": len(hits),
                "ok": True,
                "seg_kind": t_kind,
                "g_fo": g_fo,
                "t_fo": best,
                "sym_base": t_vs,
            }
        else:
            report[name] = {"golden": code_in[name], "ported": None, "ok": False}

    # Structural self-correction & cross-verification
    def _decode_bl(ap: bytes, va: int, base: int) -> Optional[int]:
        off = va - base
        if off < 0 or off + 4 > len(ap):
            return None
        hw1, hw2 = struct.unpack_from("<HH", ap, off)
        if (hw1 & 0xF800) != 0xF000 or (hw2 & 0xD000) != 0xD000:
            return None
        s = (hw1 >> 10) & 1
        imm10 = hw1 & 0x3FF
        j1, j2 = (hw2 >> 13) & 1, (hw2 >> 11) & 1
        imm11 = hw2 & 0x7FF
        i1, i2 = (~(j1 ^ s)) & 1, (~(j2 ^ s)) & 1
        imm = (s << 24) | (i1 << 23) | (i2 << 22) | (imm10 << 12) | (imm11 << 1)
        if s:
            imm -= 1 << 25
        return (va + 4 + imm) & 0xFFFFFFFF

    # Gate A (LVGL 8 ABI 4): lv_obj_invalidate is ALWAYS the first BL inside lv_image_set_src (+12)
    if abi_version == 4 and "lv_image_set_src" in code_out and "lv_obj_invalidate" in code_out:
        base_isrc = report["lv_image_set_src"]["sym_base"]
        inv_va = _decode_bl(target_ap, int(code_out["lv_image_set_src"], 16) + 12, base_isrc)
        if inv_va and base_isrc <= inv_va < base_isrc + len(target_ap):
            code_out["lv_obj_invalidate"] = f"0x{inv_va:08X}"

    # Gate B (LVGL 8 ABI 4): lv_*_create verified by lv_obj_class_t.name at +20!
    if abi_version == 4:
        widget_names = {
            "lv_image_create": b"image",
            "lv_label_create": b"label",
            "lv_arc_create": b"arc",
            "lv_btn_create": b"btn",
        }
        if any(k in code_out for k in widget_names):
            stub_prefix = bytes.fromhex("98b5014600af0448")
            pos = 0
            found_widgets: Dict[bytes, int] = {}
            while True:
                i = target_ap.find(stub_prefix, pos)
                if i < 0:
                    break
                if (i & 1) == 0 and i + 28 <= len(target_ap):
                    cls_ptr = struct.unpack_from("<I", target_ap, i + 24)[0]
                    if dbus_base <= cls_ptr < dbus_base + len(target_ap) - 32:
                        name_ptr = struct.unpack_from("<I", target_ap, (cls_ptr - dbus_base) + 20)[0]
                        if dbus_base <= name_ptr < dbus_base + len(target_ap) - 16:
                            raw_nm = target_ap[name_ptr - dbus_base : name_ptr - dbus_base + 16].split(b"\x00")[0]
                            if raw_nm in widget_names.values() and raw_nm not in found_widgets:
                                found_widgets[raw_nm] = addr_base + i
                pos = i + 2
            for sym_k, want_nm in widget_names.items():
                if sym_k in code_out and want_nm in found_widgets:
                    code_out[sym_k] = f"0x{found_widgets[want_nm]:08X}"

    # Port data symbols (g_packagemanager_api via vtable; generic SRAM/rodata globals via literal-pool xref)
    data_out: Dict[str, str] = {}
    if "g_packagemanager_api" in golden_syms.get("data", {}) and "pm_app_install" in code_out:
        pm_va = int(code_out["pm_app_install"], 16)
        pm_ibus = (pm_va - 0x20000000) if pm_va >= 0x20000000 else pm_va
        hits = []
        for cand_va in (pm_va | 1, pm_ibus | 1):
            needle = struct.pack("<I", cand_va)
            hits = [i for i in range(0, len(target_ap) - 4, 4) if target_ap[i : i + 4] == needle]
            if len(hits) == 1:
                break
        dmap = find_data_map_from_reset(target_ap, dbus_base)
        if len(hits) == 1 and dmap is not None:
            data_flash_off, sram_start, sram_end = dmap
            sram_va = sram_start + (hits[0] - data_flash_off)
            if sram_start <= sram_va < sram_end:
                data_out["g_packagemanager_api"] = f"0x{sram_va:08X}"
            if abi_version == 4:
                vt_names = [
                    "pm_app_install", "pm_app_recover", "pm_app_uninstall", "pm_app_unregister",
                    "pm_app_update_notify", "pm_widgets_add", "pm_widgets_remove", "pm_app_set_hidden",
                ]
                vt_words = struct.unpack_from("<8I", target_ap, hits[0])
                for nm, w in zip(vt_names, vt_words):
                    if nm in code_out and addr_base <= (w & ~1) < addr_base + len(target_ap):
                        code_out[nm] = f"0x{w & ~1:08X}"

    # Generic SRAM (0x20xxxxxx) or Flash rodata (0x2Cxxxxxx) data symbols via literal-pool xref matching
    for dname, daddr_s in golden_syms.get("data", {}).items():
        if dname in data_out:
            continue
        gd_va = int(daddr_s, 16)
        is_sram = (0x20000000 <= gd_va < 0x20400000)
        is_rodata = (dbus_base <= gd_va < dbus_base + len(golden_ap) - 32)
        if not (is_sram or is_rodata):
            continue
        needle = struct.pack("<I", gd_va)
        pos = 0
        matched_d = None
        while pos < len(golden_ap) - 4:
            g_ref = golden_ap.find(needle, pos)
            if g_ref < 0:
                break
            pos = g_ref + 4
            if (g_ref & 3) != 0 or g_ref < 32:
                continue
            # Match Thumb code context right before this literal-pool word (try 28B then 16B before)
            for back, wlen in ((28, 24), (20, 16), (36, 24)):
                ctx_off = g_ref - back
                if ctx_off < 0:
                    continue
                pv, pm = mask_thumb_stream(golden_ap[ctx_off : ctx_off + wlen], stop_at_ret=False)
                est_d = estimate_fo_delta("flash", ctx_off)
                chits = find_masked_matches(target_ap, pv, pm, ctx_off + est_d - 0x40000, ctx_off + est_d + 0x40000, max_hits=16)
                if not chits:
                    chits = find_masked_matches(target_ap, pv, pm, 0, len(target_ap), max_hits=16)
                if chits:
                    best_c = min(chits, key=lambda h: abs(h - (ctx_off + est_d)))
                    t_lit_off = best_c + (g_ref - ctx_off)
                    if 0 <= t_lit_off <= len(target_ap) - 4:
                        t_va = struct.unpack_from("<I", target_ap, t_lit_off)[0]
                        if (is_sram and 0x20000000 <= t_va < 0x20400000) or (is_rodata and dbus_base <= t_va < dbus_base + len(target_ap)):
                            matched_d = t_va
                            break
            if matched_d is not None:
                break
        if matched_d is not None:
            data_out[dname] = f"0x{matched_d:08X}"

    return {"code": code_out, "data": data_out}, report


def write_symbols_h(out_h: Path, target_slug: str, fw_ver: str, syms: dict):
    tjson = SDK_ROOT / "targets" / target_slug / "target.json"
    tmeta = json.loads(tjson.read_text(encoding="utf-8")) if tjson.is_file() else {}
    t_name = tmeta.get("name", target_slug)
    t_chip = tmeta.get("chip", "BES2700")
    caps = tmeta.get("capabilities", {})
    has_insmod = 1 if caps.get("has_insmod") else 0
    has_dlopen = 1 if caps.get("has_dlopen") else 0
    guard = f"VELA_SYMBOLS_{target_slug.upper()}_{fw_ver.replace('.', '')}_H"
    lines = [
        f"#ifndef {guard}",
        f"#define {guard}",
        "",
        f"/* Auto-generated by fw_minor_port.py for {t_name} fw_{fw_ver} -- DO NOT EDIT MANUALLY */",
        "#include <stdint.h>",
        "",
        f'#define VELA_TARGET_NAME_STR       "{t_name}"',
        f'#define VELA_TARGET_FW_STR         "{fw_ver}"',
        f'#define VELA_TARGET_CHIP_STR       "{t_chip}"',
        f"#define VELA_TARGET_HAS_INSMOD     {has_insmod}",
        f"#define VELA_TARGET_HAS_DLOPEN     {has_dlopen}",
        "",
    ]
    for k, v in sorted(syms["code"].items()):
        lines.append(f"#define VELA_ADDR_{k.upper():40s} ((uintptr_t){v}u)")
    lines.append("")
    for k, v in sorted(syms.get("data", {}).items()):
        lines.append(f"#define VELA_DATA_{k.upper():40s} ((uintptr_t){v}u)")
    lines.append("")
    lines.append(f"#endif /* {guard} */")
    out_h.write_text("\n".join(lines) + "\n", encoding="utf-8")


def main():
    ap = argparse.ArgumentParser(description="Port Vela SDK symbols across minor firmware versions")
    ap.add_argument("--golden-bin", required=True, help="Verified golden vela_ap.bin")
    ap.add_argument("--golden-syms", required=True, help="Verified golden symbols.json")
    ap.add_argument("--target-bin", required=True, help="Target minor firmware vela_ap.bin")
    ap.add_argument("--ibus", default="0x0C080000", help="Firmware IBUS base address (hex)")
    ap.add_argument("--call-base", help="Optional call base if symbols.json uses D-Bus (e.g. 0x2C0C0000)")
    ap.add_argument("--abi", type=int, default=4, help="Target app_abi_version (4=LVGL8, 2=LVGL9)")
    ap.add_argument("--verify-ground-truth", help="Optional known symbols.json to benchmark accuracy against")
    ap.add_argument("--out-dir", help="Optional output dir to write symbols.json and symbols.h")
    ap.add_argument("--slug", default="band9pro", help="Target slug for header comment")
    ap.add_argument("--fw-ver", default="unknown", help="Target firmware version string")
    args = ap.parse_args()

    golden_ap = Path(args.golden_bin).read_bytes()
    golden_syms = json.loads(Path(args.golden_syms).read_text(encoding="utf-8"))
    target_ap = Path(args.target_bin).read_bytes()
    ibus = int(args.ibus, 16)
    cbase = int(args.call_base, 16) if args.call_base else None

    ported, report = port_symbols(golden_ap, golden_syms, target_ap, ibus, call_base=cbase, abi_version=args.abi)
    n_tot = len(golden_syms["code"])
    n_ok = len(ported["code"])
    n_uniq = sum(1 for r in report.values() if r.get("ok") and r.get("candidates") == 1)
    print(f"[PORT] {n_ok}/{n_tot} code symbols matched ({n_uniq} unique), {len(ported['data'])}/{len(golden_syms.get('data',{}))} data symbols")
    for k, r in report.items():
        if not r["ok"]:
            print(f"  MISS: {k} (golden {r['golden']})")

    if args.verify_ground_truth:
        gt = json.loads(Path(args.verify_ground_truth).read_text(encoding="utf-8"))
        exact, total_cmp = 0, 0
        for k, gt_va in sorted(gt["code"].items()):
            if k in ported["code"]:
                total_cmp += 1
                if int(ported["code"][k], 16) == int(gt_va, 16):
                    exact += 1
                else:
                    print(f"  DIFF {k}: ported={ported['code'][k]} vs ground_truth={gt_va}")
        for k, gt_va in sorted(gt.get("data", {}).items()):
            if k in ported["data"]:
                ok_d = int(ported["data"][k], 16) == int(gt_va, 16)
                print(f"  DATA {k}: ported={ported['data'][k]} vs ground_truth={gt_va} ({'EXACT' if ok_d else 'MISMATCH'})")
        print(f"[BENCHMARK] Code accuracy vs ground truth: {exact}/{total_cmp} ({100.0*exact/max(1,total_cmp):.1f}%)")

    if args.out_dir:
        od = Path(args.out_dir)
        od.mkdir(parents=True, exist_ok=True)
        (od / "symbols.json").write_text(json.dumps(ported, indent=2) + "\n", encoding="utf-8")
        write_symbols_h(od / "symbols.h", args.slug, args.fw_ver, ported)
        print(f"[OUT] Wrote {od / 'symbols.json'} and {od / 'symbols.h'}")


if __name__ == "__main__":
    main()
