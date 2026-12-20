#!/usr/bin/env python3
"""
Vela Native APP SDK -- Developer CLI (`vela_cli.py`)

Commands:
  devices   List all supported Xiaomi Vela devices, chips, loaders & symbol coverage
  bootstrap Check or download LVGL 9.2.2, ARM/MinGW toolchains, and optional firmwares
  new       Scaffold a new Vela Native App C project
  build     Cross-compile and ABI-verify a Vela Native App for a target device
  sim       Build and launch Windows LVGL 9 PC simulator for a Native App
  verify    Run ELF ABI safety verification on an existing .elf binary
  package   Bundle a compiled .elf with a Lua watchface bootstrap script for deployment
  analyze   Re-run firmware analysis on extracted `vela_ap.bin` binaries
"""

import argparse
import json
import os
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TARGETS_DIR = ROOT / "targets"
CMAKE_TOOLCHAIN = ROOT / "cmake" / "arm-vela-toolchain.cmake"


def cmd_devices(_args):
    reg = json.loads((TARGETS_DIR / "devices.json").read_text(encoding="utf-8"))
    print(f"{'SLUG':12s} | {'DEVICE':24s} | {'FULL FW (HASH)':21s} | {'CHIP/CPU':22s} | {'SCREEN':11s} | {'LOADER':13s} | {'SYMS':9s} | {'TIER'}")
    print("-" * 136)
    for d in reg:
        scr = f"{d['screen']['width']}x{d['screen']['height']}({d['screen']['shape'][0]})"
        chip_cpu = f"{d['chip']}/{d['cpu']}"
        syms = f"{d['code_symbols']}c/{d['data_symbols']}d"
        fw_col = f"{d['fw_version']} ({d.get('fw_hash', '?')})"
        print(
            f"{d['slug']:12s} | {d['name']:24s} | {fw_col:21s} | "
            f"{chip_cpu:22s} | {scr:11s} | {d['loader']:13s} | {syms:9s} | {d['symbol_tier']}"
        )
    print("\nCompatible variants sharing identical full firmware hash:")
    for d in reg:
        codes = d.get("compatible_codes", [d["code"]])
        if len(codes) > 1:
            print(f"  - {d['slug']:12s} ({d.get('name_zh', d['name'])}): {', '.join(codes)}")


def cmd_new(args):
    app_dir = Path(args.path).resolve()
    app_name = app_dir.name
    app_dir.mkdir(parents=True, exist_ok=True)

    try:
        rel_sdk = Path(os.path.relpath(ROOT, app_dir)).as_posix()
        sdk_root_block = (
            'if(NOT DEFINED VELA_SDK_ROOT)\n'
            '    if(DEFINED ENV{VELA_SDK_ROOT} AND NOT "$ENV{VELA_SDK_ROOT}" STREQUAL "")\n'
            '        set(VELA_SDK_ROOT "$ENV{VELA_SDK_ROOT}" CACHE PATH "Path to Vela Native SDK")\n'
            '    else()\n'
            f'        get_filename_component(_VELA_SDK_REL "${{CMAKE_CURRENT_LIST_DIR}}/{rel_sdk}" ABSOLUTE)\n'
            '        set(VELA_SDK_ROOT "${_VELA_SDK_REL}" CACHE PATH "Path to Vela Native SDK")\n'
            '    endif()\n'
            'endif()'
        )
    except ValueError:
        sdk_root_block = (
            'if(NOT DEFINED VELA_SDK_ROOT)\n'
            '    if(DEFINED ENV{VELA_SDK_ROOT} AND NOT "$ENV{VELA_SDK_ROOT}" STREQUAL "")\n'
            '        set(VELA_SDK_ROOT "$ENV{VELA_SDK_ROOT}" CACHE PATH "Path to Vela Native SDK")\n'
            '    else()\n'
            f'        set(VELA_SDK_ROOT "{ROOT.as_posix()}" CACHE PATH "Path to Vela Native SDK")\n'
            '    endif()\n'
            'endif()'
        )

    (app_dir / "CMakeLists.txt").write_text(
        f"""cmake_minimum_required(VERSION 3.20)
project({app_name} C)

{sdk_root_block}
include("${{VELA_SDK_ROOT}}/cmake/vela_native_app.cmake")

vela_add_native_app({app_name}
    SOURCES main.c
)
""",
        encoding="utf-8",
    )

    (app_dir / "main.c").write_text(
        f"""#include <vela/vela_sdk.h>

#define APP_TAG      "com.vela.native.{app_name}"
#define APP_TITLE    "{app_name}"
#define MY_APP_ID    (VELA_USER_APP_ID_BASE + 0x10u)

static miwear_app_t  g_app;
static miwear_page_t g_page;
#ifdef VELA_HAS_LV_TIMER
static void         *g_boot_timer = NULL;
#endif

static char *my_app_get_name(void)
{{
    return APP_TITLE;
}}

static int my_page_on_create(void *page, lv_obj_t *root, void *data)
{{
    (void)page; (void)data;
#ifdef VELA_HAS_LVGL_UI
    lv_obj_t *bg = lv_obj_create(root, NULL);
    lv_obj_set_size(bg, VELA_SCREEN_W, VELA_SCREEN_H);
#  ifdef VELA_HAS_LV_STYLE
    lv_obj_set_style_bg_color(bg, lv_color_hex(0x101820), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(bg, LV_OPA_COVER, LV_PART_MAIN);
#  endif
    lv_obj_t *lbl = lv_label_create(bg);
    lv_label_set_text(lbl, "Hello from Vela Native SDK!");
    lv_obj_align(lbl, LV_ALIGN_CENTER, 0, 0);
#else
    (void)root;
#endif
    return 0;
}}

static int my_page_on_signal(void *page, lv_obj_t *root, void *data)
{{
    (void)page; (void)root; (void)data;
    return 0;
}}

static int my_page_on_destroy(void *page, lv_obj_t *root, void *data)
{{
    (void)page; (void)root; (void)data;
    return 0;
}}

static void register_on_ui_thread(lv_timer_t *timer)
{{
    (void)timer;
#ifdef VELA_HAS_LV_TIMER
    if (g_boot_timer) {{
        lv_timer_delete(g_boot_timer);
        g_boot_timer = NULL;
    }}
#endif
    vela_memset(&g_app, 0, sizeof(g_app));
    g_app.name   = APP_TAG;
    g_app.icon   = "/data/vela_app_icon.png";
    g_app.app_id = MY_APP_ID;
#if defined(VELA_APP_ABI_VERSION) && (VELA_APP_ABI_VERSION == 1)
    g_app.get_app_name = my_app_get_name;
#else
    g_app.app_get_name = my_app_get_name;
#endif

    vela_memset(&g_page, 0, sizeof(g_page));
    g_page.page_name  = "main";
    g_page.page_id    = 0;
    g_page.app_id     = MY_APP_ID;
    g_page.layer      = 1;
    g_page.on_signal  = my_page_on_signal;
    g_page.on_create  = my_page_on_create;
    g_page.on_destroy = my_page_on_destroy;

#if defined(vela_pm_install) && defined(app_launcher_add)
    miwear_page_t *pages[] = {{ &g_page }};
    int rc = vela_pm_install(&g_app, pages, 1);
    if (rc == 0) {{
        app_launcher_add(MY_APP_ID);
    }}
#  ifdef VELA_HAS_SYSLOG
    syslog(LOG_WARN, "[%s] install rc=%d\\n", APP_TAG, rc);
#  endif
#endif
}}

static int app_module_init(void)
{{
#ifdef VELA_HAS_SYSLOG
    syslog(LOG_WARN, "[%s] loaded on %s fw_%s\\n",
           APP_TAG, VELA_TARGET_NAME_STR, VELA_TARGET_FW_STR);
#endif
#ifdef VELA_HAS_LV_TIMER
    g_boot_timer = lv_timer_create(register_on_ui_thread, 200, NULL);
#else
    register_on_ui_thread(NULL);
#endif
    return 0;
}}

static void app_module_exit(void)
{{
#ifdef VELA_HAS_LV_TIMER
    if (g_boot_timer) {{
        lv_timer_delete(g_boot_timer);
        g_boot_timer = NULL;
    }}
#endif
#ifdef VELA_HAS_SYSLOG
    syslog(LOG_WARN, "[%s] unloaded\\n", APP_TAG);
#endif
}}

VELA_DEFINE_MODULE(app_module_init, app_module_exit)
""",
        encoding="utf-8",
    )
    print(f"Created Vela Native App project at: {app_dir}")


def cmd_build(args):
    src_dir = Path(args.app_dir).resolve()
    target = args.target
    build_dir = src_dir / "build" / target
    tmp_dir = build_dir / "tmp"
    tmp_dir.mkdir(parents=True, exist_ok=True)
    env = os.environ.copy()
    env["TEMP"] = str(tmp_dir)
    env["TMP"] = str(tmp_dir)
    env["TMPDIR"] = str(tmp_dir)

    py_scripts = Path(sys.executable).parent / "Scripts"
    env["PATH"] = str(py_scripts) + os.pathsep + env.get("PATH", "")

    cmake_exe = shutil.which("cmake", path=env["PATH"]) or str(py_scripts / "cmake.exe")
    ninja_exe = shutil.which("ninja", path=env["PATH"]) or str(py_scripts / "ninja.exe")

    cfg_cmd = [
        cmake_exe,
        "-G", "Ninja",
        f"-DCMAKE_MAKE_PROGRAM={ninja_exe}",
        f"-DCMAKE_TOOLCHAIN_FILE={CMAKE_TOOLCHAIN}",
        f"-DPython3_EXECUTABLE={sys.executable}",
        f"-DVELA_SDK_ROOT={ROOT}",
        f"-DVELA_TARGET={target}",
        "-S", str(src_dir),
        "-B", str(build_dir),
    ]
    print(">>", " ".join(cfg_cmd))
    subprocess.check_call(cfg_cmd, env=env)

    bld_cmd = [cmake_exe, "--build", str(build_dir)]
    print(">>", " ".join(bld_cmd))
    subprocess.check_call(bld_cmd, env=env)


def cmd_verify(args):
    cmd = [sys.executable, str(ROOT / "tools" / "verify_elf.py"), str(args.elf), "--expected-type", args.expected_type]
    sys.exit(subprocess.call(cmd))


def cmd_package(args):
    elf_path = Path(args.elf).resolve()
    out_dir = Path(args.out).resolve()
    target = args.target
    tmeta = json.loads((TARGETS_DIR / target / "target.json").read_text(encoding="utf-8"))
    mod_name = elf_path.stem
    fw_ver = tmeta["fw_version"]
    fw_file = tmeta.get("fw_file", f"{tmeta['code']}_v{fw_ver}_full.bin")
    fw_hash = tmeta.get("fw_hash", "unknown")
    ro_ver = tmeta.get("properties", {}).get("ro.build.version", fw_ver)
    scr_w = tmeta["screen"]["width"]
    scr_h = tmeta["screen"]["height"]
    caps = tmeta["capabilities"]
    has_insmod = caps.get("has_insmod", False)
    has_lua = caps.get("has_lua", False)
    has_lua_os_exec = caps.get("has_lua_os_execute", has_lua)

    out_dir.mkdir(parents=True, exist_ok=True)
    shutil.copy2(elf_path, out_dir / elf_path.name)
    default_icon = ROOT / "assets" / "vela_app_icon.png"
    if default_icon.exists():
        shutil.copy2(default_icon, out_dir / "vela_app_icon.png")

    tagged_elf_name = f"{mod_name}_{fw_ver}.elf"
    if has_lua_os_exec:
        # Create Lua watchface installer project layout:
        #   <out>/<mod_name>.elf                  (for NSH direct push)
        #   <out>/watchface/app/lua/<mod>_<fw>.elf
        #   <out>/watchface/app/lua/main.lua      (firmware-locked Lua installer UI)
        #   <out>/watchface/module.fprj           (EasyFace / Mi Watchface project descriptor)
        #   <out>/DEPLOY.md
        wf_lua_dir = out_dir / "watchface" / "app" / "lua"
        wf_lua_dir.mkdir(parents=True, exist_ok=True)

        shutil.copy2(elf_path, wf_lua_dir / tagged_elf_name)
        if default_icon.exists():
            shutil.copy2(default_icon, wf_lua_dir / "vela_app_icon.png")

        lua_loader = f"""-- ============================================================================
-- Auto-generated Xiaomi Vela Native SDK -- Lua Watchface Installer
-- App      : {mod_name}
-- Target   : {tmeta['name']} ({tmeta['code']})
-- Firmware : {fw_ver} (full hash: {fw_hash})
-- Loader   : {caps['loader']} ({caps['elf_type']})
--
-- SAFETY: This installer strictly verifies `ro.build.version` before calling
-- `insmod`, preventing execution against mismatched firmware symbol addresses.
-- ============================================================================

local lvgl = require("lvgl")

local MOD_NAME = "{mod_name}"
local ELF_DST  = "/data/" .. MOD_NAME .. ".elf"
local FW_TO_ELF = {{
    ["{ro_ver}"] = "{tagged_elf_name}",
}}

local function read_prop(key)
    local f = io.popen("getprop " .. key)
    if not f then return "" end
    local v = f:read("*l") or ""
    f:close()
    return v:gsub("%s+", "")
end

local function script_dir()
    local src = debug.getinfo(1, "S").source or ""
    local dir = src:match("^@(.*/)")
    return dir or "./"
end

local cur_fw = read_prop("ro.build.version")
local matched_elf = FW_TO_ELF[cur_fw]

local root = lvgl.Object(nil, {{
    w = {scr_w},
    h = {scr_h},
    bg_color = 0x0D1117,
    bg_opa = 255,
}})

local title = lvgl.Label(root, {{
    text = "{mod_name} Installer",
    text_color = 0xFFFFFF,
    align = lvgl.ALIGN.TOP_MID,
    y = 48,
}})

local fw_lbl = lvgl.Label(root, {{
    text = "FW: " .. (cur_fw ~= "" and cur_fw or "unknown"),
    text_color = matched_elf and 0x38D39F or 0xFF5555,
    align = lvgl.ALIGN.TOP_MID,
    y = 92,
}})

local status_lbl = lvgl.Label(root, {{
    text = matched_elf and "Firmware matched. Tap START." or "FW mismatch! Expected {ro_ver}",
    text_color = matched_elf and 0xCCCCCC or 0xFF7B72,
    align = lvgl.ALIGN.CENTER,
    y = -24,
}})

if matched_elf then
    local btn = lvgl.Object(root, {{
        w = 180,
        h = 58,
        bg_color = 0xFF6900,
        bg_opa = 255,
        radius = 12,
        align = lvgl.ALIGN.CENTER,
        y = 56,
    }})
    lvgl.Label(btn, {{
        text = "INSTALL & RUN",
        text_color = 0xFFFFFF,
        align = lvgl.ALIGN.CENTER,
    }})

    btn:onevent(lvgl.EVENT.CLICKED, function()
        local base = script_dir()
        local src_elf = base .. matched_elf
        status_lbl:set({{ text = "Copying ELF & icon to /data..." }})
        os.execute("cp " .. base .. "vela_app_icon.png /data/vela_app_icon.png >/dev/null 2>&1")
        local cp_ok = os.execute("cp " .. src_elf .. " " .. ELF_DST)
        if not cp_ok then
            status_lbl:set({{ text = "Copy failed: check /data", text_color = 0xFF5555 }})
            return
        end
        local ins_ok = os.execute("insmod " .. ELF_DST .. " " .. MOD_NAME)
        if ins_ok then
            status_lbl:set({{ text = "Loaded! Open from App List.", text_color = 0x38D39F }})
        else
            status_lbl:set({{ text = "insmod failed (check syslog)", text_color = 0xFF5555 }})
        end
    end)
end
"""
        (wf_lua_dir / "main.lua").write_text(lua_loader, encoding="utf-8")

        fprj = {
            "name": f"{mod_name}_installer",
            "title": f"{mod_name} Native Installer",
            "target": tmeta["slug"],
            "device_code": tmeta["code"],
            "compatible_codes": tmeta.get("compatible_codes", [tmeta["code"]]),
            "fw_version": fw_ver,
            "fw_hash": fw_hash,
            "screen": {"width": scr_w, "height": scr_h, "shape": tmeta["screen"]["shape"]},
            "entry": "app/lua/main.lua",
            "payload": f"app/lua/{tagged_elf_name}",
        }
        (out_dir / "watchface" / "module.fprj").write_text(
            json.dumps(fprj, indent=2, ensure_ascii=False), encoding="utf-8"
        )

    warnings = []
    if not has_insmod:
        warnings.append(
            f"> **警告**：零售版 `{tmeta['name']}` (`{fw_file}`) 未编译 NSH `insmod` 模块加载器，"
            "需在带有 `insmod` 支持的工程/自定义内核或 PC 模拟器中运行。"
        )
    if has_insmod and not has_lua:
        warnings.append(
            f"> **注意**：`{tmeta['name']}` (`{fw_file}`) 包含 `insmod` 但未包含 Lua 5.4 运行时，"
            "请直接使用下方 **方式 A（NSH 命令行加载）**。"
        )
    elif has_insmod and has_lua and not has_lua_os_exec:
        warnings.append(
            f"> **注意**：`{tmeta['name']}` (`{fw_file}`) 的 OS4 Lua 表盘已移除 `os.execute`，"
            "因此本包**不生成**依赖 `os.execute` 的 Lua 表盘安装器；请仅使用下方 **方式 A（NSH `insmod` 加载）**。"
        )
    warn_block = ("\n" + "\n\n".join(warnings) + "\n") if warnings else ""

    method_b_md = ""
    if has_lua_os_exec:
        method_b_md = f"""
## 方式 B：Lua 表盘安装器（免拆机，适合支持 Lua + insmod 的设备）

本目录的 `watchface/` 文件夹已自动生成完整表盘安装器工程：

```text
watchface/
├── module.fprj
└── app/lua/
    ├── main.lua                # 自动校验 ro.build.version，点击 INSTALL & RUN 执行 insmod
    └── {tagged_elf_name}       # 绑定 fw {fw_ver} 的 ARM Thumb-2 {caps['elf_type']} 模块
```

1. 使用社区表盘工具（如 EasyFace）将 `watchface/` 打包为 `.bin` 表盘文件。
2. 通过小米运动健康（自定义表盘）或社区表盘工具安装到设备并切换为当前表盘。
3. 在表盘界面确认版本号显示为绿色，点击 **INSTALL & RUN**；加载成功后即可在系统应用列表中打开。
4. 若设备重启（`/data` 文件保留但内存模块需重载），再次切回该表盘点击 **INSTALL & RUN** 即可。
"""
    else:
        method_b_md = """
## 方式 B：Lua 表盘安装器（当前目标不支持）

该固件版本未开放 Lua 表盘 `os.execute`，为避免提供无效安装器，本包仅包含 NSH 部署所需的 `.elf`、图标和说明文档。
"""

    deploy_md = f"""# 部署 `{elf_path.name}` 到 {tmeta.get('name_zh', tmeta['name'])}

- **设备标识**：`{tmeta['code']}`（兼容变体：`{', '.join(tmeta.get('compatible_codes', [tmeta['code']]))}`）
- **绑定全量固件**：`{fw_file}`（`ro.build.version = {ro_ver}`，hash `{fw_hash}`）
- **芯片与 ABI**：`{tmeta['chip']}`（`{tmeta['cpu']}` / `-mfloat-abi={tmeta['float_abi']} -mfpu={tmeta['fpu']}`）
- **屏幕规格**：`{scr_w}x{scr_h}`（`{tmeta['screen']['shape']}`）
- **固件能力**：`loader={caps['loader']}`、`elf_type={caps['elf_type']}`、`has_lua={has_lua}`、`has_lua_os_execute={has_lua_os_exec}`
{warn_block}
---

## 方式 A：NSH 调试口直接加载（最快，适合开发者）

将 `{elf_path.name}` 推送到设备 `/data/{elf_path.name}` 后，在 NuttX NSH 终端执行：

```sh
# 1. 确认设备固件版本与本包严格一致
nsh> getprop ro.build.version
# 预期输出: {ro_ver}

# 2. 加载 Native 模块
nsh> insmod /data/{elf_path.name} {mod_name}
nsh> lsmod

# 3. 卸载模块（热更新前先卸载）
nsh> rmmod {mod_name}
```
{method_b_md}"""
    (out_dir / "DEPLOY.md").write_text(deploy_md, encoding="utf-8")
    if has_lua_os_exec:
        print(f"Packaged NSH ELF + Lua Watchface Installer in: {out_dir}")
    else:
        print(f"Packaged NSH-only ELF bundle in: {out_dir} (Lua os.execute unavailable)")
    if not has_insmod:
        print(f"  [NOTE] Stock retail firmware for '{target}' does not include `insmod`.")
    elif not has_lua:
        print(f"  [NOTE] Stock retail firmware for '{target}' has `insmod` but no Lua 5.4; use NSH deployment.")
    elif not has_lua_os_exec:
        print(f"  [NOTE] Stock retail firmware for '{target}' strips Lua watchface `os.execute`; use NSH `insmod` deployment only.")


def cmd_analyze(args):
    cmd = [sys.executable, str(ROOT / "tools" / "fw_analyzer.py")] + args.devices
    sys.exit(subprocess.call(cmd))


def find_host_mingw_gcc() -> str:
    candidates = [
        str(ROOT / "toolchains" / "w64devkit" / "bin" / "gcc.exe"),
        r"C:\mingw64\bin\gcc.exe",
        r"C:\msys64\ucrt64\bin\gcc.exe",
        r"C:\msys64\mingw64\bin\gcc.exe",
    ]
    for c in candidates:
        if os.path.exists(c):
            return c
    found = shutil.which("gcc") or shutil.which("x86_64-w64-mingw32-gcc")
    if found:
        return found
    raise RuntimeError("No Windows host GCC (MinGW-w64) found. Install w64devkit into toolchains/w64devkit.")


def cmd_sim(args):
    src_dir = Path(args.app_dir).resolve()
    target = args.target
    build_dir = src_dir / "build" / f"sim_{target}"
    tmp_dir = build_dir / "tmp"
    tmp_dir.mkdir(parents=True, exist_ok=True)

    gcc_exe = find_host_mingw_gcc()
    mingw_bin = str(Path(gcc_exe).parent)

    env = os.environ.copy()
    py_scripts = Path(sys.executable).parent / "Scripts"
    env["PATH"] = mingw_bin + os.pathsep + str(py_scripts) + os.pathsep + env.get("PATH", "")
    env["TEMP"] = str(tmp_dir)
    env["TMP"] = str(tmp_dir)
    env["TMPDIR"] = str(tmp_dir)

    cmake_exe = shutil.which("cmake", path=env["PATH"]) or str(py_scripts / "cmake.exe")
    ninja_exe = shutil.which("ninja", path=env["PATH"]) or str(py_scripts / "ninja.exe")

    cfg_cmd = [
        cmake_exe,
        "-G", "Ninja",
        f"-DCMAKE_MAKE_PROGRAM={ninja_exe}",
        f"-DCMAKE_C_COMPILER={gcc_exe}",
        f"-DPython3_EXECUTABLE={sys.executable}",
        f"-DVELA_SDK_ROOT={ROOT}",
        f"-DVELA_TARGET={target}",
        "-DVELA_BUILD_SIMULATOR=ON",
        "-S", str(src_dir),
        "-B", str(build_dir),
    ]
    print(">>", " ".join(cfg_cmd))
    subprocess.check_call(cfg_cmd, env=env)

    bld_cmd = [cmake_exe, "--build", str(build_dir)]
    print(">>", " ".join(bld_cmd))
    subprocess.check_call(bld_cmd, env=env)

    # Locate built *_sim.exe
    exes = list(build_dir.glob("*_sim.exe"))
    if not exes:
        raise RuntimeError(f"Simulator executable not found in {build_dir}")
    sim_exe = exes[0]
    print(f"Simulator built: {sim_exe}")

    if args.no_run:
        return

    run_cmd = [str(sim_exe)]
    bmp_tmp = None
    final_shot = Path(args.screenshot).resolve() if args.screenshot else None
    if final_shot:
        if final_shot.suffix.lower() == ".png":
            bmp_tmp = final_shot.with_suffix(".tmp.bmp")
            run_cmd += ["--screenshot", str(bmp_tmp)]
        else:
            run_cmd += ["--screenshot", str(final_shot)]
    if args.frames:
        run_cmd += ["--frames", str(args.frames)]
    if args.click:
        run_cmd += ["--click", args.click]
    print(">>", " ".join(run_cmd))
    subprocess.check_call(run_cmd, env=env)

    if bmp_tmp and bmp_tmp.exists():
        bmp_to_png(bmp_tmp, final_shot)
        bmp_tmp.unlink()
        print(f"Converted screenshot to PNG: {final_shot}")


def bmp_to_png(bmp_path: Path, png_path: Path):
    """Convert top-down 32-bit BGRA BMP to standard RGBA PNG using stdlib zlib only."""
    import struct, zlib
    raw = bmp_path.read_bytes()
    w = struct.unpack_from("<i", raw, 18)[0]
    h_raw = struct.unpack_from("<i", raw, 22)[0]
    h = abs(h_raw)
    pix_off = struct.unpack_from("<I", raw, 10)[0]
    pix = raw[pix_off:]
    rows = []
    for y in range(h):
        src_y = y if h_raw < 0 else (h - 1 - y)
        row = bytearray([0])  # PNG filter type 0
        off = src_y * w * 4
        for x in range(w):
            b, g, r, a = pix[off : off + 4]
            row.extend((r, g, b, 255))
            off += 4
        rows.append(bytes(row))

    def chunk(tag: bytes, data: bytes) -> bytes:
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)

    ihdr = struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0)
    idat = zlib.compress(b"".join(rows), 6)
    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) + chunk(b"IDAT", idat) + chunk(b"IEND", b"")
    png_path.write_bytes(png)


def main():
    ap = argparse.ArgumentParser(prog="vela_cli", description="Xiaomi Vela Native APP SDK CLI")
    sub = ap.add_subparsers(dest="cmd", required=True)

    sub.add_parser("devices", help="List supported Xiaomi Vela target devices")

    p_boot = sub.add_parser("bootstrap", help="Check or download LVGL 9.2.2, ARM/MinGW toolchains, and optional firmwares")

    p_new = sub.add_parser("new", help="Create a new Vela Native App project")
    p_new.add_argument("path", help="Destination directory for new app")

    p_bld = sub.add_parser("build", help="Cross-compile and verify a Native App")
    p_bld.add_argument("app_dir", help="App directory containing CMakeLists.txt")
    p_bld.add_argument("--target", "-t", default="band10pro", help="Target device slug")

    p_sim = sub.add_parser("sim", help="Build and launch Windows LVGL 9 PC simulator for a Native App")
    p_sim.add_argument("app_dir", help="App directory containing CMakeLists.txt")
    p_sim.add_argument("--target", "-t", default="band10pro", help="Simulated target device profile (resolution/shape)")
    p_sim.add_argument("--no-run", action="store_true", help="Build simulator executable without launching")
    p_sim.add_argument("--screenshot", help="Render headlessly and save screenshot to path (.png auto-converted from BMP, or raw .bmp)")
    p_sim.add_argument("--frames", type=int, default=0, help="Frames to render in screenshot mode")
    p_sim.add_argument("--click", help="Simulate touch click at X,Y in screenshot mode (e.g. 168,304)")

    p_ver = sub.add_parser("verify", help="Verify an ELF module's ABI and imports")
    p_ver.add_argument("elf", help="Path to .elf file")
    p_ver.add_argument("--expected-type", default="ET_REL")

    p_pkg = sub.add_parser("package", help="Package ELF + Lua bootstrap loader")
    p_pkg.add_argument("elf", help="Path to compiled .elf file")
    p_pkg.add_argument("--target", "-t", default="band10pro")
    p_pkg.add_argument("--out", "-o", default="dist")

    p_ana = sub.add_parser("analyze", help="Analyze extracted firmwares and regenerate target profiles")
    p_ana.add_argument("devices", nargs="*")

    if len(sys.argv) >= 2 and sys.argv[1] == "bootstrap":
        subprocess.check_call([sys.executable, str(ROOT / "tools" / "bootstrap.py"), *sys.argv[2:]])
        return

    args = ap.parse_args()
    {
        "devices": cmd_devices,
        "new": cmd_new,
        "build": cmd_build,
        "sim": cmd_sim,
        "verify": cmd_verify,
        "package": cmd_package,
        "analyze": cmd_analyze,
    }[args.cmd](args)


if __name__ == "__main__":
    main()
