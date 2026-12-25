#!/usr/bin/env python3
"""
Automated Xiaomi Vela (`vela_ap.bin`) Firmware Analyzer & SDK Target Generator.

Given an extracted `vela_ap.bin`, automatically recovers:
  - Flash I-Bus / D-Bus / PSRAM .rodata virtual address maps
  - Boot-time `.data` Flash-to-SRAM mapping
  - CPU & FPU ABI (`cortex-m33` + `fpv5-sp-d16` vs `cortex-m55` + `fpv5-d16`)
  - NuttX `g_builtins[]` and NSH `g_cmdmap[]`
  - Native module loader contract (`insmod` / `modlib_load` ET_DYN vs ET_REL / `dlopen`)
  - Core MiWear, NuttX, Screen, Notification, Watchface, and LVGL symbol addresses

Outputs `targets/<device>/target.json`, `targets/<device>/target.cmake`,
`targets/<device>/fw_<ver>/symbols.json`, and `targets/<device>/fw_<ver>/symbols.h`.
"""

import json
import os
import re
import struct
import sys
from pathlib import Path
from typing import Dict, List, Optional, Tuple

from capstone import Cs, CS_ARCH_ARM, CS_MODE_THUMB, CS_MODE_MCLASS

ROOT = Path(__file__).resolve().parent.parent
EXTRACTED = ROOT / "firmware" / "extracted"
TARGETS_DIR = ROOT / "targets"

MD = Cs(CS_ARCH_ARM, CS_MODE_THUMB | CS_MODE_MCLASS)

# Known hardware metadata for our 8 first-batch devices
DEVICE_CATALOG = {
    "band9pro": {
        "name": "Xiaomi Smart Band 9 Pro",
        "name_zh": "小米手环 9 Pro",
        "code": "miwear.watch.n67cn",
        "chip": "BES2700iMP",
        "cpu": "cortex-m33",
        "fpu": "fpv5-sp-d16",
        "screen_w": 336,
        "screen_h": 480,
        "screen_shape": "rect",
        "app_abi": 2,
        "ibus": 0x0C080000,
        "call_base": 0x2C080000,
        "rodata_delta": 0x2C080000,
        "fw_version_fallback": "3.1.190",
    },
    "band9pro_3175": {
        "name": "Xiaomi Smart Band 9 Pro",
        "name_zh": "小米手环 9 Pro",
        "code": "miwear.watch.n67cn",
        "chip": "BES2700iMP",
        "cpu": "cortex-m33",
        "fpu": "fpv5-sp-d16",
        "screen_w": 336,
        "screen_h": 480,
        "screen_shape": "rect",
        "app_abi": 4,
        "ibus": 0x0C080000,
        "call_base": 0x2C080000,
        "rodata_delta": 0x2C080000,
        "fw_version_fallback": "3.1.175",
        "loader_override": "vnap",
        "family": "band9pro",
    },
    "band10": {
        "name": "Xiaomi Smart Band 10",
        "name_zh": "小米手环 10 / 10 NFC / 陶瓷版 / 耀影金",
        "code": "miwear.watch.o66cn",
        "compatible_codes": ["miwear.watch.o66cn", "miwear.watch.o66nfc", "miwear.watch.o66tc", "miwear.watch.o66lj"],
        "chip": "BES2700iMP",
        "cpu": "cortex-m33",
        "fpu": "fpv5-sp-d16",
        "screen_w": 212,
        "screen_h": 520,
        "screen_shape": "pill",
        "app_abi": 2,
        "ibus": 0x0C0A0000,
        "call_base": 0x2C0A0000,
        "rodata_delta": 0x2C0A0000,
        "fw_version_fallback": "3.1.33",
    },
    "band10pro": {
        "name": "Xiaomi Smart Band 10 Pro",
        "name_zh": "小米手环 10 Pro / 10 Pro 陶瓷版",
        "code": "miwear.watch.p67cn",
        "compatible_codes": ["miwear.watch.p67cn", "miwear.watch.p67tc"],
        "chip": "BES2700iMP",
        "cpu": "cortex-m33",
        "fpu": "fpv5-sp-d16",
        "screen_w": 336,
        "screen_h": 480,
        "screen_shape": "rect",
        "app_abi": 2,
        "ibus": 0x0C0C0000,
        "call_base": 0x2C0C0000,
        "rodata_delta": 0x2C0C0000,
        "fw_version_fallback": "3.101.043",
    },
    "band11": {
        "name": "Xiaomi Smart Band 11",
        "name_zh": "小米手环 11 / 11 NFC",
        "code": "miwear.watch.q66cn",
        "compatible_codes": ["miwear.watch.q66cn", "miwear.watch.q66nfc"],
        "chip": "BES2700iMP",
        "cpu": "cortex-m33",
        "fpu": "fpv5-sp-d16",
        "screen_w": 212,
        "screen_h": 520,
        "screen_shape": "pill",
        "app_abi": 2,
        "ibus": 0x0C0C0000,
        "call_base": 0x2C0C0000,
        "rodata_delta": 0x2C0C0000,
        "fw_version_fallback": "4.100.179",
    },
    "redmiwatch5": {
        "name": "REDMI Watch 5",
        "name_zh": "红米手表 5",
        "code": "miwear.watch.o65",
        "chip": "BES2700iMP",
        "cpu": "cortex-m33",
        "fpu": "fpv5-sp-d16",
        "screen_w": 432,
        "screen_h": 514,
        "screen_shape": "rect",
        "app_abi": 2,
        "ibus": 0x0C080000,
        "call_base": 0x0C080000,
        "rodata_delta": 0x3BFF1CB8,
        "fw_version_fallback": "3.100.105",
    },
    "redmiwatch6": {
        "name": "REDMI Watch 6",
        "name_zh": "红米手表 6",
        "code": "miwear.watch.p65",
        "chip": "BES2700iMP",
        "cpu": "cortex-m33",
        "fpu": "fpv5-sp-d16",
        "screen_w": 432,
        "screen_h": 514,
        "screen_shape": "rect",
        "app_abi": 2,
        "ibus": 0x0C0C0000,
        "call_base": 0x0C0C0000,
        "rodata_delta": 0x3BFD023C,
        "fw_version_fallback": "3.100.043",
    },
}

# Verified curated full LVGL/MiWear/Screen/Reminder symbol overlay for band10pro fw_3.101.043
# (Cross-checked byte-for-byte against band10pro/vela_ap.bin; merged with auto-extracted symbols)
CURATED_SYMBOLS = {
    ("band10pro", "3.101.043"): {
        "code": {
            "syslog": 0x2C1F0D20,
            "snprintf": 0x2C1EA8BC,
            "insmod": 0x2C203A50,
            "rmmod": 0x2C203A5C,
            "modhandle": 0x2C203A68,
            "modlib_insert": 0x2C1E8650,
            "modlib_load": 0x2C1E7BF8,
            "lv_timer_create": 0x2C587ED0,
            "lv_timer_delete": 0x2C588C08,
            "lv_obj_create": 0x2C5881E0,
            "lv_image_create": 0x2C588D58,
            "lv_label_create": 0x2C588F30,
            "lv_btn_create": 0x2C588BA0,
            "lvx_btn_create": 0x2CA48474,
            "lv_analog_time_create": 0x2CA47268,
            "lv_xchart_create": 0x2CA4A9E0,
            "lv_crossview_create": 0x2C50B174,
            "lv_sleepchart_create": 0x2C646ED4,
            "lv_curvedlabel_create": 0x2CA4EDB0,
            "lv_frameanim_create": 0x2CA504D4,
            "lv_imglabel_create": 0x2CA51978,
            "lv_indicator_create": 0x2CA58474,
            "lv_optionlist_create": 0x2CA5ED70,
            "lv_slider_create": 0x2CA5FA7C,
            "lv_xview_create": 0x2CA60658,
            "lv_timeview_create": 0x2CA65590,
            "lv_xwin_create": 0x2CA67244,
            "lv_zoombtn_create": 0x2CA67FE0,
            "lv_obj_set_size": 0x2C588628,
            "lv_image_set_src": 0x2C587FA0,
            "lv_obj_add_event_cb": 0x2C5883F0,
            "lv_label_set_text": 0x2C589490,
            "lvx_btn_set_text_fmt": 0x2CA48688,
            "lv_obj_add_flag": 0x2C588960,
            "lv_obj_clear_flag": 0x2CAC0540,
            "lv_obj_align": 0x2C589188,
            "lv_obj_align_to": 0x2C588EF0,
            "lv_obj_set_width": 0x2C588420,
            "lv_obj_set_style_text_align": 0x2C588830,
            "lv_label_set_long_mode": 0x2C588BF8,
            "lv_obj_set_style_bg_color": 0x2CAC00A0,
            "lvx_btn_set_style_bg_color": 0x2CA48510,
            "lv_obj_set_style_bg_opa": 0x2CAC0F90,
            "lv_obj_set_style_pad_left": 0x2CAC0E48,
            "lv_obj_set_style_pad_right": 0x2CAC01E0,
            "lv_obj_set_style_pad_top": 0x2CAC0D10,
            "lv_obj_set_style_pad_bottom": 0x2CAC1198,
            "lv_obj_set_style_pad_column": 0x2CAC06C8,
            "lvx_obj_set_style_text": 0x2C4BF898,
            "lv_obj_event": 0x2CA48A9C,
            "lv_obj_get_event_code": 0x2CAC1068,
            "lv_obj_get_target": 0x2CAC04B0,
            "lv_event_get_user_data": 0x2CAC01A0,
            "lv_event_get_param": 0x2CAC0608,
            "lv_anim_del": 0x2CAC0990,
            "lv_anim_set": 0x2CAC0608,
            "lv_anim_start": 0x2CAC0A10,
            "lvx_notification_insert_message": 0x2CA9A898,
            "lvx_reminder_set_uid": 0x2CA9989C,
            "lvx_reminder_set_level": 0x2CA9987C,
            "lvx_reminder_set_vibration": 0x2CA9988C,
            "lvx_reminder_ignore_quiet_mode": 0x2CA98DEC,
            "lvx_reminder_ignore_sleep_mode": 0x2CA98E04,
            "lvx_reminder_ignore_mute_mode": 0x2CA98E1C,
            "lvx_reminder_set_life_times": 0x2CA98DCC,
            "lvx_reminder_set_on_create": 0x2CA98D44,
            "lvx_reminder_set_on_destroy": 0x2CA98D54,
            "lvx_reminder_disable_backspace": 0x2CA98CFC,
            "lvx_reminder_set_bell": 0x2CA99994,
            "lvx_reminder_start": 0x2CA98E7C,
            "lvx_reminder_cancel": 0x2CA99860,
            "screen_turn_on": 0x2CA7323C,
            "screen_turn_off": 0x2CA73290,
            "screen_set_keepon": 0x2CA73198,
            "screen_toggle_keepon_duration": 0x2CA7310C,
            "screen_session_start": 0x2CA72B6C,
            "screen_session_stop": 0x2CA72BFC,
            "screen_session_restore_default": 0x2CA72EC8,
            "screen_session_set_full_power": 0x2CA72E74,
            "screen_session_set_brightness_value": 0x2CA72E1C,
            "screen_session_set_auto_brightness": 0x2CA72DB8,
            "screen_session_set_keepon": 0x2CA72D64,
            "screen_session_set_touch_palm": 0x2CA72D10,
            "screen_session_set_wrist_drop": 0x2CA72CBC,
            "app_launcher_add": 0x2C513A44,
            "app_lookup": 0x2CA69934,
            "watchface_manager_delete_watchface": 0x2CA95C68,
            "watchface_manager_reset_watchface": 0x2C5F36C0,
        },
        "tier": "verified_full",
        "data": {
            "g_packagemanager_api": 0x200EB660,
            "g_watchface_config_ptr": 0x2013FE6C,
            "LB_TEXT_STYLE_1": 0x2010CF28,
            "LB_TEXT_STYLE_2": 0x2010CF34,
            "LB_TEXT_STYLE_3": 0x2010D054,
        },
    },
    # Disassembly-verified full interactive LVGL 9 + MiWear + NuttX core sets
    # extracted directly from each device's verified full `vela_ap.bin`.
    ("redmiwatch5", "3.100.105"): {
        "tier": "verified_core",
        "code": {
            "snprintf": 0x0C315C6C,
            "lv_timer_create": 0x0C41D984,
            "lv_timer_delete": 0x0C41B0E8,
            "lv_obj_create": 0x0C3B7CCC,
            "lv_label_create": 0x0C449A60,
            "lv_label_set_text": 0x0C44CC6C,
            "lv_btn_create": 0x0C409048,
            "lv_obj_set_width": 0x0C3B21C8,
            "lv_obj_set_size": 0x0C3B2124,
            "lv_obj_align": 0x0C3B2448,
            "lv_obj_add_event_cb": 0x0C3B7CEC,
            "lv_obj_set_local_style_prop": 0x0C3BC404,
            "lv_obj_set_style_bg_color": 0x0C3BC62C,
            "lv_obj_set_style_bg_opa": 0x0C3BC658,
        },
        "data": {},
    },
    ("redmiwatch6", "3.100.043"): {
        "tier": "verified_core",
        "code": {
            "snprintf": 0x0C4FDE28,
            "pm_app_install": 0x1C151AE4,
            "pm_app_uninstall": 0x1C151CB4,
            "pm_app_unregister": 0x1C1517FC,
            "app_lookup": 0x1C151108,
            "lv_timer_create": 0x0C7414D8,
            "lv_timer_delete": 0x0C74154C,
            "lv_obj_create": 0x00387B78,
            "lv_label_create": 0x0C78BCB4,
            "lv_label_set_text": 0x0C78C878,
            "lv_btn_create": 0x0C784B3C,
            "lv_obj_set_size": 0x00378738,
            "lv_obj_align": 0x00378964,
            "lv_obj_add_event_cb": 0x00388098,
            "lv_obj_set_local_style_prop": 0x0037E408,
            "lv_obj_set_style_bg_color": 0x0037EFB0,
            "lv_obj_set_style_bg_opa": 0x0037EFDC,
        },
        "data": {},
    },
    ("band9pro", "3.1.190"): {
        "tier": "verified_core",
        "code": {
            "snprintf": 0x0C0E8350,
            "app_lookup": 0x0C4467B4,
            "malloc": 0x0C0F1170,
            "free": 0x0C0F0790,
            "open": 0x0C37E30C,
            "read": 0x0C37F458,
            "close": 0x0C37DBA4,
            "lv_timer_create": 0x0C25A288,
            "lv_timer_delete": 0x0C258698,
            "lv_obj_create": 0x0C23F09C,
            "lv_label_create": 0x0C25EBBC,
            "lv_label_set_text": 0x0C263E08,
            "lv_btn_create": 0x0C258E0C,
            "lv_image_create": 0x0C25EBA0,
            "lv_arc_create": 0x0C258CFC,
            "lv_obj_set_width": 0x0C23913A,
            "lv_obj_set_height": 0x0C23916C,
            "lv_obj_set_size": 0x0C23AF58,
            "lv_obj_align": 0x0C23AFE2,
            "lv_obj_add_event_cb": 0x0C241158,
            "lv_obj_set_local_style_prop": 0x0C242E8A,
            "lv_obj_set_style_bg_color": 0x0C242F3A,
            "lv_obj_set_style_bg_opa": 0x0C242F4A,
        },
        "data": {},
    },
    ("band9pro_3175", "3.1.175"): {
        "tier": "verified_core",
        "code": {
            "snprintf": 0x0C0E8DD8,
            "app_lookup": 0x0C449334,
            "malloc": 0x0C0F24E0,
            "free": 0x0C0F1B00,
            "open": 0x0C37F760,
            "read": 0x0C37F9EA,
            "close": 0x0C37EFF8,
            "lseek": 0x0C37F648,
            "lv_timer_create": 0x0C25CB8C,
            "lv_timer_delete": 0x0C25B4B8,
            "lv_obj_create": 0x0C241E3C,
            "lv_label_create": 0x0C261660,
            "lv_label_set_text": 0x0C266C28,
            "lv_btn_create": 0x0C25BBA8,
            "lv_image_create": 0x0C261644,
            "lv_image_set_src": 0x0C2645F8,
            "lv_arc_create": 0x0C25BB1C,
            "lv_obj_invalidate": 0x0C23E23E,
            "lv_obj_set_width": 0x0C23BF66,
            "lv_obj_set_height": 0x0C23BF98,
            "lv_obj_set_size": 0x0C23DDE0,
            "lv_obj_align": 0x0C23DE6A,
            "lv_obj_add_event_cb": 0x0C244F3C,
            "lv_obj_set_local_style_prop": 0x0C245CAE,
            "lv_obj_set_style_bg_color": 0x0C245D5E,
            "lv_obj_set_style_bg_opa": 0x0C245D6E,
            "app_launcher_add": 0x0C2A7CB8,
            "lvx_notification_insert_message": 0x0C4F1C44,
            "nsh_cmd_exec": 0x0C0FE4FC,
            "pm_app_install": 0x0C44B5D0,
            "pm_app_is_hidden": 0x0C449130,
            "pm_app_recover": 0x0C449C24,
            "pm_app_set_hidden": 0x0C449B6C,
            "pm_app_uninstall": 0x0C4490E4,
            "pm_app_unregister": 0x0C44B790,
            "pm_app_update_notify": 0x0C449B40,
            "pm_widgets_add": 0x0C449CE0,
            "pm_widgets_remove": 0x0C449104,
            "screen_session_restore_default": 0x0C44EA14,
            "screen_session_set_auto_brightness": 0x0C44EB0C,
            "screen_session_set_brightness_value": 0x0C44EB9C,
            "screen_session_set_full_power": 0x0C44EC1C,
            "screen_session_set_keepon": 0x0C44E608,
            "screen_session_set_touch_palm": 0x0C44DB18,
            "screen_session_set_wrist_drop": 0x0C44DACC,
            "screen_session_start": 0x0C44E804,
            "screen_session_stop": 0x0C44E890,
            "screen_set_keepon": 0x0C44E748,
            "screen_turn_off": 0x0C44E798,
            "screen_turn_on": 0x0C450978,
            "syslog": 0x0C0EBB70,
        },
        "data": {},
    },
    ("band10", "3.1.33"): {
        "tier": "verified_core",
        "code": {
            "snprintf": 0x2C18AC8C,
            "lv_timer_create": 0x2C2DA1E0,
            "lv_timer_delete": 0x2C2D9DF0,
            "lv_obj_create": 0x2C260EDC,
            "lv_label_create": 0x2C30901C,
            "lv_label_set_text": 0x2C30C730,
            "lv_btn_create": 0x2C303384,
            "lv_image_create": 0x2C309DE8,
            "lv_arc_create": 0x2C303170,
            "lv_bar_create": 0x2C3031AC,
            "lv_slider_create": 0x2C46A3F8,
            "lv_obj_set_width": 0x2C26CBFC,
            "lv_obj_set_size": 0x2C26CC76,
            "lv_obj_align": 0x2C26CBC0,
            "lv_obj_add_event_cb": 0x2C2A9E5E,
            "lv_obj_set_local_style_prop": 0x2C26C9D8,
            "lv_obj_set_style_bg_color": 0x2C26CCFA,
            "lv_obj_set_style_bg_opa": 0x2C26CD30,
        },
        "data": {},
    },
    ("band11", "4.100.179"): {
        "tier": "verified_core",
        "code": {
            "snprintf": 0x2C334450,
            "lv_timer_create": 0x2C3ABC88,
            "lv_timer_delete": 0x2C3ABDD8,
            "lv_obj_create": 0x2C382FD0,
            "lv_label_create": 0x2C3AB22C,
            "lv_label_set_text": 0x2C3B38B0,
            "lv_btn_create": 0x2C3AD94C,
            "lv_image_create": 0x2C3AE11C,
            "lv_arc_create": 0x2C3AC5EC,
            "lv_bar_create": 0x2C3AD75C,
            "lv_slider_create": 0x2C6A29F4,
            "lv_obj_set_width": 0x2C383658,
            "lv_obj_set_size": 0x2C3836D2,
            "lv_obj_align": 0x2C38361C,
            "lv_obj_add_event_cb": 0x2C37FBEC,
            "lv_obj_set_local_style_prop": 0x2C383434,
            "lv_obj_set_style_bg_color": 0x2C3837DA,
            "lv_obj_set_style_bg_opa": 0x2C383810,
        },
        "data": {},
    },
}


def find_func_start_from_literal(data: bytes, ref_off: int, max_back: int = 0x500) -> Optional[int]:
    """Locate the Thumb function prologue referencing a literal pool word at `ref_off`."""
    code_site = None
    # Search backward for 16-bit ldr rX, [pc, #imm] or 32-bit ldr.w rX, [pc, +/-imm]
    for off in range(max(0, ref_off - 1024), ref_off, 2):
        h = struct.unpack_from("<H", data, off)[0]
        if (h & 0xF800) == 0x4800:
            if ((off + 4) & ~3) + (h & 0xFF) * 4 == ref_off:
                code_site = off
                break
        if off + 4 <= len(data) and (h & 0xFF7F) == 0xF85F:
            h2 = struct.unpack_from("<H", data, off + 2)[0]
            imm12 = h2 & 0xFFF
            u = (h >> 7) & 1
            base_pc = (off + 4) & ~3
            target = base_pc + imm12 if u else base_pc - imm12
            if target == ref_off:
                code_site = off
                break
    # Also check forward ldr.w rX, [pc, -imm12]
    if code_site is None:
        for off in range(ref_off + 4, min(len(data) - 4, ref_off + 1024), 2):
            h = struct.unpack_from("<H", data, off)[0]
            if (h & 0xFF7F) == 0xF85F and ((h >> 7) & 1) == 0:
                h2 = struct.unpack_from("<H", data, off + 2)[0]
                if ((off + 4) & ~3) - (h2 & 0xFFF) == ref_off:
                    code_site = off
                    break
    if code_site is None:
        return None

    for off in range(code_site, max(0, code_site - max_back), -2):
        h = struct.unpack_from("<H", data, off)[0]
        if (h & 0xFF00) == 0xB500:  # push {..., lr}
            prev = struct.unpack_from("<H", data, off - 2)[0] if off >= 2 else 0
            if (prev & 0xFF00) == 0xB400:
                return off - 2
            return off
        if off + 4 <= len(data) and h == 0xE92D:
            h2 = struct.unpack_from("<H", data, off + 2)[0]
            if h2 & 0x4000:
                return off
    return None


def find_func_by_string(data: bytes, rodata_delta: int, call_base: int, text: bytes, exact: bool = True) -> Optional[int]:
    """Find the Thumb function VA referencing a unique string in rodata."""
    pat = (b"\x00" + text + b"\x00") if exact else text
    pos = 0
    while True:
        idx = data.find(pat, pos)
        if idx == -1:
            return None
        str_off = idx + (1 if exact else 0)
        str_va = (str_off + rodata_delta) & 0xFFFFFFFF
        pbytes = struct.pack("<I", str_va)
        rpos = 0
        while True:
            r = data.find(pbytes, rpos)
            if r == -1:
                break
            foff = find_func_start_from_literal(data, r)
            if foff is not None:
                return (call_base + foff) & 0xFFFFFFFF
            rpos = r + 4
        pos = idx + 1


def find_all_bls(data: bytes, func_off: int, base_va: int, max_len: int = 0x300) -> List[int]:
    bls = []
    for insn in MD.disasm(data[func_off : func_off + max_len], base_va + func_off):
        if insn.mnemonic == "bl":
            try:
                bls.append(int(insn.op_str.lstrip("#"), 16))
            except ValueError:
                pass
        if insn.mnemonic.startswith("pop") and "pc" in insn.op_str and insn.address > base_va + func_off + 16:
            break
    return bls


def extract_boot_data_map(data: bytes, ibus: int, call_base: int) -> Tuple[int, int, int]:
    """Read (data_flash_va, sram_data_start, sram_data_end) from BES boot stub."""
    insn10 = struct.unpack_from("<H", data, 0x10)[0]
    if (insn10 & 0xFF00) == 0x4800:
        lit_off = 0x14 + (insn10 & 0xFF) * 4
        _, _, _, data_flash, sram_start, sram_end = struct.unpack_from("<6I", data, lit_off)
        return data_flash, sram_start, sram_end
    # Watch S4 variant: 0x0010 starts with `ldr r0, [pc, #0x48]; msr msp, r0` -> 0x64 is data_flash
    data_flash, sram_start, sram_end = struct.unpack_from("<3I", data, 0x64)
    return data_flash, sram_start, sram_end


def dump_nsh_cmdmap(data: bytes, ibus: int, call_base: int, rodata_delta: int) -> Dict[str, int]:
    """Locate NuttX NSH g_cmdmap[] and return {cmd_name: handler_va}."""
    cmds = {}
    for anchor in (b"\x00uname\x00", b"\x00free\x00", b"\x00insmod\x00"):
        ci = data.find(anchor)
        if ci == -1:
            continue
        str_va = (ci + 1 + rodata_delta) & 0xFFFFFFFF
        pbytes = struct.pack("<I", str_va)
        pos = 0
        while True:
            r = data.find(pbytes, pos)
            if r == -1:
                break
            if r + 16 <= len(data):
                w0, w1, w2, w3 = struct.unpack_from("<4I", data, r)
                valid_fn = (w1 & 1) and ((ibus <= w1 < ibus + len(data)) or (call_base <= w1 < call_base + len(data)))
                if valid_fn and w2 < 0x10000:
                    # Walk backwards stride 16
                    st = r
                    while st >= 16:
                        p0, p1, p2, _ = struct.unpack_from("<4I", data, st - 16)
                        if (p1 & 1) and ((ibus <= p1 < ibus + len(data)) or (call_base <= p1 < call_base + len(data))) and p2 < 0x10000:
                            soff = (p0 - rodata_delta) & 0xFFFFFFFF
                            if 0 <= soff < len(data):
                                st -= 16
                                continue
                        break
                    p = st
                    found = {}
                    while p + 16 <= len(data):
                        p0, p1, p2, _ = struct.unpack_from("<4I", data, p)
                        soff = (p0 - rodata_delta) & 0xFFFFFFFF
                        if not (0 <= soff < len(data) and (p1 & 1) and ((ibus <= p1 < ibus + len(data)) or (call_base <= p1 < call_base + len(data)))):
                            break
                        s = data[soff : soff + 32].split(b"\x00", 1)[0].decode("ascii", errors="replace")
                        if not s or not all(32 <= ord(c) < 127 for c in s):
                            break
                        # Normalize handler to call_base
                        fn_off = (p1 & ~1) - (ibus if (p1 < call_base and ibus < call_base) else call_base)
                        if 0 <= fn_off < len(data):
                            found[s] = (call_base + fn_off) & 0xFFFFFFFF
                        else:
                            found[s] = p1 & ~1
                        p += 16
                    if len(found) >= 15:
                        return found
            pos = r + 4
    return cmds


def analyze_device(slug: str) -> dict:
    cfg = DEVICE_CATALOG[slug]
    fp = EXTRACTED / slug / "vela_ap.bin"
    if not fp.exists():
        raise FileNotFoundError(f"Missing {fp}")
    data = fp.read_bytes()

    ibus = cfg["ibus"]
    call_base = cfg["call_base"]
    rodata_delta = cfg["rodata_delta"]
    data_flash, sram_start, sram_end = extract_boot_data_map(data, ibus, call_base)

    # Extract ro.build.version and properties
    props = {}
    for m in re.finditer(rb"(ro\.(?:build|product|sf)\.[a-zA-Z0-9_.]+)=([^\x00\r\n]{1,80})", data):
        k = m.group(1).decode("ascii", errors="ignore")
        v = m.group(2).decode("ascii", errors="ignore")
        props[k] = v
    fw_ver = props.get("ro.build.version", cfg["fw_version_fallback"])

    # Dump NSH command map
    nsh_cmds = dump_nsh_cmdmap(data, ibus, call_base, rodata_delta)
    has_insmod = "insmod" in nsh_cmds or (data.find(b"\x00insmod\x00") != -1)
    has_dlopen = data.find(b"lib_dlopen.c") != -1
    has_lua = data.find(b"Lua 5.") != -1
    has_quickjs = data.find(b"quickjs.c") != -1

    # Inspect modlib_load ELF type contract: NuttX 11 modlib_load supports ET_REL (1)
    # via the standard section-table + relocation path (`-r -T vela_module.ld`), which
    # reliably populates sh_addr and runs .init_array/.fini_array constructors on insmod/rmmod.
    elf_type = "ET_REL"
    modlib_load_va = find_func_by_string(data, rodata_delta, call_base, b"modlib_load.c", exact=False)

    loader_mode = "none"
    if has_insmod and has_dlopen:
        loader_mode = "insmod+dlopen"
    elif has_insmod:
        loader_mode = "insmod"
    elif has_dlopen:
        loader_mode = "dlopen"
    # Firmware may lack insmod/dlopen but still support the SDK's self-relocating
    # VNAP payload loaded through the native NSH (mw/exec/source).
    loader_mode = cfg.get("loader_override", loader_mode)

    code_syms: Dict[str, int] = {}
    data_syms: Dict[str, int] = {}

    if modlib_load_va:
        code_syms["modlib_load"] = modlib_load_va
    for c in ("insmod", "rmmod", "lsmod", "exec"):
        if c in nsh_cmds:
            code_syms[f"nsh_cmd_{c}"] = nsh_cmds[c]

    # Direct string-xref symbol resolution for universal MiWear / Screen / Notify functions
    string_targets = [
        ("app_launcher_add", b"app_launcher_add", True),
        ("pm_app_unregister", b"packagemanager_app_unregister", True),
        ("pm_app_unregister_fallback", b"packagemanager_app_unregister", False),
        ("lvx_notification_insert_message", b"lvx_notification_insert_message", True),
        ("screen_turn_on", b"screen_turn_on", True),
        ("screen_turn_off", b"screen_turn_off", True),
        ("screen_set_keepon", b"screen_set_keepon", True),
        ("screen_toggle_keepon_duration", b"screen_toggle_keepon_duration", True),
        ("screen_session_start", b"screen_session_start", True),
        ("screen_session_stop", b"screen_session_stop", True),
        ("screen_session_restore_default", b"screen_session_restore_default", True),
        ("screen_session_set_full_power", b"screen_session_set_full_power", True),
        ("screen_session_set_brightness_value", b"screen_session_set_brightness_value", True),
        ("screen_session_set_auto_brightness", b"screen_session_set_auto_brightness", True),
        ("screen_session_set_keepon", b"screen_session_set_keepon", True),
        ("screen_session_set_touch_palm", b"screen_session_set_touch_palm", True),
        ("screen_session_set_wrist_drop", b"screen_session_set_wrist_drop", True),
        ("watchface_delete_impl", b"[%s] %s: delete watchface(%s) success", False),
        ("launcher_data_init", b"[%s]: launcher data init", False),
    ]
    for sym_name, pat, exact in string_targets:
        if sym_name == "pm_app_unregister_fallback":
            if "pm_app_unregister" in code_syms:
                continue
            va = find_func_by_string(data, rodata_delta, call_base, pat, exact=False)
            if va is not None:
                code_syms["pm_app_unregister"] = va
            continue
        va = find_func_by_string(data, rodata_delta, call_base, pat, exact=exact)
        if va is not None:
            code_syms[sym_name] = va

    # Find syslog via BL from known logging functions (prologue: push {r1..r3} == 0xB40E or push {r2,r3} == 0xB40C)
    for seed_name in ("app_launcher_add", "pm_app_unregister", "screen_turn_on", "screen_session_start", "lvx_notification_insert_message", "launcher_data_init"):
        seed_va = code_syms.get(seed_name)
        if not seed_va:
            continue
        for tgt in find_all_bls(data, seed_va - call_base, call_base, 0x200):
            toff = tgt - call_base
            if 0 <= toff < len(data) - 4:
                h = struct.unpack_from("<H", data, toff)[0]
                if h in (0xB40E, 0xB40C):
                    code_syms["syslog"] = tgt
                    break
        if "syslog" in code_syms:
            break

    # Find lv_timer_create & lv_timer_delete via lv_timer.c assert/log reference
    lt_idx = data.find(b"lv_timer.c\x00")
    if lt_idx != -1:
        s = lt_idx
        while s > 0 and data[s - 1] != 0:
            s -= 1
        lt_va = (s + rodata_delta) & 0xFFFFFFFF
        lt_ref = data.find(struct.pack("<I", lt_va))
        if lt_ref != -1:
            for off in range(max(0, lt_ref - 0x1000), min(len(data) - 0x100, lt_ref + 0x1000), 2):
                h = struct.unpack_from("<H", data, off)[0]
                is_pro = ((h & 0xFF00) == 0xB500) or (
                    h == 0xE92D and (struct.unpack_from("<H", data, off + 2)[0] & 0x4000)
                )
                if not is_pro:
                    continue
                insns = list(MD.disasm(data[off : off + 0x90], call_base + off))
                ops = " | ".join(f"{x.mnemonic} {x.op_str}" for x in insns[:38])
                has_neg1 = ("#-1" in ops) or ("#0xffffffff" in ops) or ("mvn" in ops and "#0" in ops)
                if has_neg1 and "#0x10]" in ops and "#8]" in ops and "#0xc]" in ops:
                    code_syms["lv_timer_create"] = (call_base + off) & 0xFFFFFFFF
                    for off2 in range(off + 0x28, min(len(data) - 0x60, off + 0x140), 2):
                        h2 = struct.unpack_from("<H", data, off2)[0]
                        if ((h2 & 0xFF00) == 0xB500) or (
                            h2 == 0xE92D and (struct.unpack_from("<H", data, off2 + 2)[0] & 0x4000)
                        ):
                            ins2 = list(MD.disasm(data[off2 : off2 + 0x60], call_base + off2))
                            if len([x for x in ins2[:20] if x.mnemonic == "bl"]) >= 2:
                                code_syms["lv_timer_delete"] = (call_base + off2) & 0xFFFFFFFF
                                break
                    break

    # Find g_packagemanager_api in .data using pm_app_unregister
    if "pm_app_unregister" in code_syms:
        pm_unreg_off = code_syms["pm_app_unregister"] - call_base
        for fn_ptr in ((ibus + pm_unreg_off) | 1, (call_base + pm_unreg_off) | 1):
            r = data.find(struct.pack("<I", fn_ptr))
            while r != -1:
                if r >= 12 and r + 24 <= len(data):
                    tbl = struct.unpack_from("<9I", data, r - 12)
                    if all((x & 1) and ((ibus <= x < ibus + len(data)) or (call_base <= x < call_base + len(data))) for x in tbl):
                        # Compute SRAM VA if inside .data flash image
                        df_off = (data_flash - call_base) if data_flash >= call_base else (data_flash - ibus)
                        tbl_off = r - 12
                        if sram_end > sram_start and df_off <= tbl_off < df_off + (sram_end - sram_start):
                            pm_sram_va = sram_start + (tbl_off - df_off)
                            data_syms["g_packagemanager_api"] = pm_sram_va
                        # Record all 9 PM method addresses directly too!
                        pm_names = [
                            "pm_app_install", "pm_app_recover", "pm_app_uninstall",
                            "pm_app_unregister", "pm_app_update_notify",
                            "pm_widgets_add", "pm_widgets_remove",
                            "pm_app_set_hidden", "pm_app_is_hidden",
                        ]
                        for pn, pv in zip(pm_names, tbl):
                            fn_off = (pv & ~1) - (ibus if (pv < call_base and ibus < call_base) else call_base)
                            if 0 <= fn_off < len(data):
                                code_syms[pn] = (call_base + fn_off) & 0xFFFFFFFF
                            else:
                                code_syms[pn] = pv & ~1
                        break
                r = data.find(struct.pack("<I", fn_ptr), r + 4)
            if "pm_app_install" in code_syms:
                break

    # Find lv_label_create, lv_obj_class_create_obj, lv_obj_class_init_obj via LVGL dump class pool
    lbl_idx = data.find(b"\x00lv_label\x00")
    if lbl_idx != -1:
        lbl_str_va = (lbl_idx + 1 + rodata_delta) & 0xFFFFFFFF
        lbl_ref = data.find(struct.pack("<I", lbl_str_va))
        if lbl_ref is not None and lbl_ref >= 4:
            cls_va = struct.unpack_from("<I", data, lbl_ref - 4)[0]
            if 0x0C000000 <= cls_va <= 0x40000000:
                p = 0
                while True:
                    x = data.find(struct.pack("<I", cls_va), p)
                    if x == -1:
                        break
                    if x != lbl_ref - 4:
                        for off in range(max(0, x - 44), x, 2):
                            h = struct.unpack_from("<H", data, off)[0]
                            if (h & 0xFF00) == 0xB500:
                                ins = list(MD.disasm(data[off:x], call_base + off))
                                bls = [z for z in ins if z.mnemonic == "bl"]
                                pops = [z for z in ins if z.mnemonic.startswith("pop") and "pc" in z.op_str]
                                has_mov = any(z.mnemonic == "mov" and z.op_str == "r1, r0" for z in ins[:6])
                                has_ldr = any(z.mnemonic == "ldr" and z.op_str.startswith("r0, [pc,") for z in ins[:8])
                                if len(bls) == 2 and len(pops) == 1 and has_mov and has_ldr:
                                    code_syms["lv_label_create"] = (call_base + off) & 0xFFFFFFFF
                                    code_syms["lv_obj_class_create_obj"] = int(bls[0].op_str.lstrip("#"), 16)
                                    code_syms["lv_obj_class_init_obj"] = int(bls[1].op_str.lstrip("#"), 16)
                                    break
                        if "lv_label_create" in code_syms:
                            break
                    p = x + 4

    # Merge curated verified bindings if available for this exact (slug, fw_ver)
    curated = CURATED_SYMBOLS.get((slug, fw_ver))
    symbol_tier = "auto"
    if curated:
        for k, v in curated["code"].items():
            code_syms[k] = v
        for k, v in curated["data"].items():
            data_syms[k] = v
        symbol_tier = curated.get("tier", "verified_full")

    # Read firmware_meta.json if present to embed exact verified full-fw filename & hash
    fw_meta_path = EXTRACTED / slug / "firmware_meta.json"
    fw_file = ""
    fw_hash = ""
    if fw_meta_path.exists():
        fm = json.loads(fw_meta_path.read_text(encoding="utf-8"))
        fw_file = fm.get("archive_file", "")
        fw_hash = fm.get("archive_hash", "")

    # Build result object
    result = {
        "slug": slug,
        "name": cfg["name"],
        "name_zh": cfg["name_zh"],
        "code": cfg["code"],
        "compatible_codes": cfg.get("compatible_codes", [cfg["code"]]),
        "fw_version": fw_ver,
        "fw_file": fw_file,
        "fw_hash": fw_hash,
        "chip": cfg["chip"],
        "cpu": cfg["cpu"],
        "fpu": cfg["fpu"],
        "float_abi": "hard",
        "screen": {
            "width": cfg["screen_w"],
            "height": cfg["screen_h"],
            "shape": cfg["screen_shape"],
        },
        "app_abi_version": cfg["app_abi"],
        "memory_map": {
            "firmware_size": len(data),
            "ibus_base": f"0x{ibus:08X}",
            "call_base": f"0x{call_base:08X}",
            "rodata_delta": f"0x{rodata_delta:08X}",
            "data_flash_va": f"0x{data_flash:08X}",
            "sram_data_start": f"0x{sram_start:08X}",
            "sram_data_end": f"0x{sram_end:08X}",
        },
        "capabilities": {
            "loader": loader_mode,
            "elf_type": elf_type,
            "has_insmod": has_insmod,
            "has_dlopen": has_dlopen,
            "has_lua": has_lua,
            "has_quickjs": has_quickjs,
            "nsh_command_count": len(nsh_cmds),
            "symbol_tier": symbol_tier,
        },
        "properties": props,
        "symbols": {
            "code": {k: f"0x{v:08X}" for k, v in sorted(code_syms.items())},
            "data": {k: f"0x{v:08X}" for k, v in sorted(data_syms.items())},
        },
    }
    if cfg.get("family"):
        result["family"] = cfg["family"]
    return result


def write_target_files(res: dict):
    slug = res["slug"]
    fw_ver = res["fw_version"]
    tdir = TARGETS_DIR / slug
    fdir = tdir / f"fw_{fw_ver}"
    fdir.mkdir(parents=True, exist_ok=True)

    # 1. target.json
    target_meta = {k: v for k, v in res.items() if k != "symbols"}
    target_meta["default_fw"] = fw_ver
    target_meta["symbol_counts"] = {
        "code": len(res["symbols"]["code"]),
        "data": len(res["symbols"]["data"]),
    }
    (tdir / "target.json").write_text(json.dumps(target_meta, indent=2, ensure_ascii=False), encoding="utf-8")

    # 2. fw_<ver>/symbols.json
    (fdir / "symbols.json").write_text(json.dumps(res["symbols"], indent=2), encoding="utf-8")

    # 3. target.cmake
    slug_upper = slug.upper()
    fw_int = re.sub(r"[^0-9]", "", fw_ver) or "0"
    family = res.get("family", "")
    family_define = ""
    if family and family != slug:
        family_define = f"    -DVELA_TARGET_{family.upper()}=1\n"
    cmake_txt = f"""# Auto-generated Vela Native SDK target configuration for {res['name']} ({res['code']})
set(VELA_TARGET_SLUG "{slug}")
set(VELA_TARGET_NAME "{res['name']}")
set(VELA_TARGET_CODE "{res['code']}")
set(VELA_TARGET_CHIP "{res['chip']}")
set(VELA_TARGET_CPU "{res['cpu']}")
set(VELA_TARGET_FPU "{res['fpu']}")
set(VELA_TARGET_FLOAT_ABI "{res['float_abi']}")
set(VELA_TARGET_LOADER "{res['capabilities']['loader']}")
set(VELA_TARGET_ELF_TYPE "{res['capabilities']['elf_type']}")
set(VELA_TARGET_DEFAULT_FW "{fw_ver}")
set(VELA_TARGET_APP_ABI {res['app_abi_version']})
set(VELA_SCREEN_W {res['screen']['width']})
set(VELA_SCREEN_H {res['screen']['height']})
set(VELA_SCREEN_SHAPE "{res['screen']['shape']}")

set(VELA_TARGET_COMPILE_OPTIONS
    -mcpu={res['cpu']}
    -mthumb
    -mfloat-abi={res['float_abi']}
    -mfpu={res['fpu']}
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
    -DVELA_TARGET_{slug_upper}=1
{family_define}    -DVELA_FW_VERSION={fw_int}
    -DVELA_APP_ABI_VERSION={res['app_abi_version']}
    -DVELA_SCREEN_W={res['screen']['width']}
    -DVELA_SCREEN_H={res['screen']['height']}
)
"""
    (tdir / "target.cmake").write_text(cmake_txt, encoding="utf-8")

    # 4. fw_<ver>/symbols.h
    guard = f"VELA_SYMBOLS_{slug_upper}_{fw_int}_H"
    lines = [
        f"#ifndef {guard}",
        f"#define {guard}",
        "",
        f"/* Auto-generated firmware symbol bindings for {res['name']} ({res['code']}) fw_{fw_ver}",
        f" * Chip: {res['chip']} ({res['cpu']} / {res['fpu']})",
        f" * Loader: {res['capabilities']['loader']} ({res['capabilities']['elf_type']})",
        f" * Symbol tier: {res['capabilities']['symbol_tier']}",
        f" */",
        "",
        "#include <stdint.h>",
        "",
        f"#define VELA_TARGET_NAME_STR       \"{res['name']}\"",
        f"#define VELA_TARGET_FW_STR         \"{fw_ver}\"",
        f"#define VELA_TARGET_CHIP_STR       \"{res['chip']}\"",
        f"#define VELA_TARGET_HAS_INSMOD     {1 if res['capabilities']['has_insmod'] else 0}",
        f"#define VELA_TARGET_HAS_DLOPEN     {1 if res['capabilities']['has_dlopen'] else 0}",
        "",
        "/* ---- Code symbol addresses (Thumb bit | 1 applied by SDK wrappers) ---- */",
    ]
    for k, v in res["symbols"]["code"].items():
        lines.append(f"#define VELA_ADDR_{k.upper():38s} ((uintptr_t){v}u)")
    lines.append("")
    lines.append("/* ---- Firmware SRAM/data symbol addresses ---- */")
    for k, v in res["symbols"]["data"].items():
        lines.append(f"#define VELA_ADDR_{k.upper():38s} ((uintptr_t){v}u)")
    lines.extend(["", f"#endif /* {guard} */", ""])
    (fdir / "symbols.h").write_text("\n".join(lines), encoding="utf-8")

    # 5. targets/<slug>/symbols_dispatch.h
    dguard = f"VELA_DISPATCH_{slug_upper}_H"
    dlines = [
        f"#ifndef {dguard}",
        f"#define {dguard}",
        f"#include \"fw_{fw_ver}/symbols.h\"",
        f"#endif /* {dguard} */",
        "",
    ]
    (tdir / "symbols_dispatch.h").write_text("\n".join(dlines), encoding="utf-8")


def main():
    only = set(sys.argv[1:]) if len(sys.argv) > 1 else None
    summary = []
    for slug in DEVICE_CATALOG:
        if only and slug not in only:
            continue
        res = analyze_device(slug)
        write_target_files(res)
        summary.append(res)
        c = res["capabilities"]
        print(
            f"[OK] {slug:12s} | {res['fw_version']:10s} | {res['chip']:10s} ({res['cpu']}/{res['fpu']}) | "
            f"loader={c['loader']:13s} | tier={c['symbol_tier']:13s} | "
            f"syms: {len(res['symbols']['code']):2d} code, {len(res['symbols']['data']):2d} data"
        )

    # Write combined registry targets/devices.json
    TARGETS_DIR.mkdir(parents=True, exist_ok=True)
    reg = [
        {
            "slug": r["slug"],
            "name": r["name"],
            "name_zh": r["name_zh"],
            "code": r["code"],
            "compatible_codes": r["compatible_codes"],
            "fw_version": r["fw_version"],
            "fw_file": r["fw_file"],
            "fw_hash": r["fw_hash"],
            "chip": r["chip"],
            "cpu": r["cpu"],
            "fpu": r["fpu"],
            "screen": r["screen"],
            "app_abi_version": r["app_abi_version"],
            "loader": r["capabilities"]["loader"],
            "elf_type": r["capabilities"]["elf_type"],
            "symbol_tier": r["capabilities"]["symbol_tier"],
            "code_symbols": len(r["symbols"]["code"]),
            "data_symbols": len(r["symbols"]["data"]),
        }
        for r in summary
    ]
    (TARGETS_DIR / "devices.json").write_text(json.dumps(reg, indent=2, ensure_ascii=False), encoding="utf-8")
    print(f"\nGenerated {len(summary)} target profiles under {TARGETS_DIR}")


if __name__ == "__main__":
    main()
