#!/usr/bin/env python3
"""
Xiaomi Vela Native APP SDK -- Environment Bootstrap Script (`tools/bootstrap.py`)

Populates git-ignored build & simulation dependencies on a fresh clone:
  1. Python dependencies check (cmake, ninja, pyelftools, capstone, requests, lz4, zstandard)
  2. LVGL v9.2.2 source -> simulator/lvgl/
  3. Arm GNU Toolchain 14.2.Rel1 (arm-none-eabi-gcc) -> toolchains/
  4. w64devkit (Windows MinGW-w64 GCC for PC Simulator) -> toolchains/w64devkit/
  5. Optional (--with-firmware): firmware/data.json + full vela_ap.bin extraction via fw_fetch.py

Usage:
  python tools/bootstrap.py --check                # Inspect environment status without downloading
  python tools/bootstrap.py                        # Fetch missing LVGL + toolchains
  python tools/bootstrap.py --install-pip          # Also run pip install for missing Python packages
  python tools/bootstrap.py --with-firmware        # Also fetch firmware index & extract vela_ap.bin
  python tools/bootstrap.py --proxy http://127.0.0.1:10808
"""

import argparse
import importlib.util
import json
import os
import platform
import shutil
import subprocess
import sys
import tarfile
import tempfile
import urllib.request
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
LVGL_DIR = ROOT / "simulator" / "lvgl"
TOOLCHAINS_DIR = ROOT / "toolchains"
W64DEVKIT_DIR = TOOLCHAINS_DIR / "w64devkit"
FIRMWARE_DATA_JSON = ROOT / "firmware" / "data.json"

LVGL_TAG = "v9.2.2"
LVGL_TARBALL_URL = f"https://github.com/lvgl/lvgl/archive/refs/tags/{LVGL_TAG}.tar.gz"
LVGL_GIT_URL = "https://github.com/lvgl/lvgl.git"

ARM_TOOLCHAIN_URLS = {
    ("Windows", "AMD64"): (
        "https://developer.arm.com/-/media/Files/downloads/gnu/14.2.rel1/binrel/"
        "arm-gnu-toolchain-14.2.rel1-mingw-w64-i686-arm-none-eabi.zip",
        "zip",
    ),
    ("Linux", "x86_64"): (
        "https://developer.arm.com/-/media/Files/downloads/gnu/14.2.rel1/binrel/"
        "arm-gnu-toolchain-14.2.rel1-x86_64-arm-none-eabi.tar.xz",
        "tar.xz",
    ),
    ("Darwin", "arm64"): (
        "https://developer.arm.com/-/media/Files/downloads/gnu/14.2.rel1/binrel/"
        "arm-gnu-toolchain-14.2.rel1-darwin-arm64-arm-none-eabi.tar.xz",
        "tar.xz",
    ),
    ("Darwin", "x86_64"): (
        "https://developer.arm.com/-/media/Files/downloads/gnu/14.2.rel1/binrel/"
        "arm-gnu-toolchain-14.2.rel1-darwin-x86_64-arm-none-eabi.tar.xz",
        "tar.xz",
    ),
}

W64DEVKIT_API_URL = "https://api.github.com/repos/skeeto/w64devkit/releases/latest"
W64DEVKIT_FALLBACK_URL = (
    "https://github.com/skeeto/w64devkit/releases/download/v2.1.0/w64devkit-x64-2.1.0.exe"
)
FIRMWARE_INDEX_URL = "https://hrk666666.github.io/firmware-archives-public/data.json"

PYTHON_DEPS = [
    ("cmake", "cmake"),
    ("ninja", "ninja"),
    ("elftools", "pyelftools"),
    ("capstone", "capstone"),
    ("requests", "requests"),
    ("lz4", "lz4"),
    ("zstandard", "zstandard"),
]


def make_opener(proxy: str | None):
    handlers = []
    if proxy:
        handlers.append(urllib.request.ProxyHandler({"http": proxy, "https": proxy}))
    opener = urllib.request.build_opener(*handlers)
    opener.addheaders = [("User-Agent", "Vela-Native-SDK-Bootstrap/1.0")]
    return opener


def download_file(url: str, dest: Path, opener) -> Path:
    dest.parent.mkdir(parents=True, exist_ok=True)
    print(f"  Downloading {url} ...")
    with opener.open(url, timeout=60) as resp, open(dest, "wb") as out:
        total = int(resp.headers.get("Content-Length") or 0)
        done = 0
        last_pct = -10
        while True:
            chunk = resp.read(256 * 1024)
            if not chunk:
                break
            out.write(chunk)
            done += len(chunk)
            if total > 0:
                pct = int(done * 100 / total)
                if pct >= last_pct + 10:
                    print(f"    {pct:3d}% ({done / (1024 * 1024):.1f} / {total / (1024 * 1024):.1f} MB)")
                    last_pct = pct
    print(f"  Saved {dest.name} ({dest.stat().st_size / (1024 * 1024):.1f} MB)")
    return dest


def check_python_deps(install_pip: bool, check_only: bool) -> list[str]:
    missing = []
    for mod, pkg in PYTHON_DEPS:
        if importlib.util.find_spec(mod) is None:
            missing.append(pkg)
    if not missing:
        print("[OK]   Python packages: all required packages installed")
        return []
    print(f"[MISS] Python packages missing: {', '.join(missing)}")
    if install_pip and not check_only:
        cmd = [sys.executable, "-m", "pip", "install", *missing]
        print("  >>", " ".join(cmd))
        subprocess.check_call(cmd)
        return []
    print(f"       Install via: pip install {' '.join(missing)}")
    return missing


def find_arm_gcc() -> Path | None:
    exe = "arm-none-eabi-gcc.exe" if os.name == "nt" else "arm-none-eabi-gcc"
    bundled = TOOLCHAINS_DIR / "bin" / exe
    if bundled.exists():
        return bundled
    sys_gcc = shutil.which("arm-none-eabi-gcc")
    return Path(sys_gcc) if sys_gcc else None


def find_sim_gcc() -> Path | None:
    if os.name != "nt":
        sys_gcc = shutil.which("gcc")
        return Path(sys_gcc) if sys_gcc else None
    for cand in [
        W64DEVKIT_DIR / "bin" / "gcc.exe",
        W64DEVKIT_DIR / "w64devkit" / "bin" / "gcc.exe",
    ]:
        if cand.exists():
            return cand
    sys_gcc = shutil.which("gcc")
    return Path(sys_gcc) if sys_gcc else None


def ensure_lvgl(opener, force: bool, check_only: bool) -> bool:
    if (LVGL_DIR / "lvgl.h").exists() and not force:
        print(f"[OK]   LVGL {LVGL_TAG}: {LVGL_DIR}")
        return True
    print(f"[MISS] LVGL {LVGL_TAG}: not found at {LVGL_DIR}")
    if check_only:
        return False

    if LVGL_DIR.exists():
        shutil.rmtree(LVGL_DIR)
    LVGL_DIR.parent.mkdir(parents=True, exist_ok=True)

    # Prefer shallow git clone if git is available and no explicit archive fallback needed
    git_exe = shutil.which("git")
    if git_exe:
        env = os.environ.copy()
        try:
            cmd = [git_exe, "clone", "--depth", "1", "--branch", LVGL_TAG, LVGL_GIT_URL, str(LVGL_DIR)]
            print("  >>", " ".join(cmd))
            subprocess.check_call(cmd, env=env)
            if (LVGL_DIR / "lvgl.h").exists():
                print(f"[OK]   LVGL {LVGL_TAG} cloned to {LVGL_DIR}")
                return True
        except subprocess.CalledProcessError:
            print("  git clone failed, falling back to tarball download...")
            if LVGL_DIR.exists():
                shutil.rmtree(LVGL_DIR)

    with tempfile.TemporaryDirectory() as td:
        tgz = download_file(LVGL_TARBALL_URL, Path(td) / f"lvgl-{LVGL_TAG}.tar.gz", opener)
        print("  Extracting LVGL archive...")
        with tarfile.open(tgz, "r:gz") as tf:
            tf.extractall(td)
        extracted = [p for p in Path(td).iterdir() if p.is_dir() and p.name.startswith("lvgl-")]
        if not extracted:
            raise RuntimeError("Unexpected LVGL tarball structure")
        shutil.move(str(extracted[0]), str(LVGL_DIR))
    print(f"[OK]   LVGL {LVGL_TAG} installed to {LVGL_DIR}")
    return True


def ensure_arm_toolchain(opener, force: bool, check_only: bool) -> bool:
    found = find_arm_gcc()
    if found and not force:
        print(f"[OK]   ARM GNU Toolchain: {found}")
        return True
    print(f"[MISS] ARM GNU Toolchain (arm-none-eabi-gcc): not found in {TOOLCHAINS_DIR / 'bin'} or PATH")
    if check_only:
        return False

    key = (platform.system(), platform.machine())
    if key not in ARM_TOOLCHAIN_URLS:
        print(f"  Unsupported host platform for auto-download: {key}. Please install arm-none-eabi-gcc manually.")
        return False

    url, fmt = ARM_TOOLCHAIN_URLS[key]
    TOOLCHAINS_DIR.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as td:
        arc = download_file(url, Path(td) / f"arm-toolchain.{fmt}", opener)
        extract_root = Path(td) / "ext"
        extract_root.mkdir()
        print("  Extracting ARM GNU Toolchain (this may take a minute)...")
        if fmt == "zip":
            with zipfile.ZipFile(arc, "r") as zf:
                zf.extractall(extract_root)
        else:
            with tarfile.open(arc, "r:xz") as tf:
                tf.extractall(extract_root)

        # Locate the inner directory containing bin/arm-none-eabi-gcc*
        top_dirs = [p for p in extract_root.iterdir() if p.is_dir()]
        src_root = top_dirs[0] if len(top_dirs) == 1 and (top_dirs[0] / "bin").exists() else extract_root
        for item in src_root.iterdir():
            dst = TOOLCHAINS_DIR / item.name
            if dst.exists():
                if dst.is_dir():
                    shutil.rmtree(dst)
                else:
                    dst.unlink()
            shutil.move(str(item), str(dst))
    print(f"[OK]   ARM GNU Toolchain installed to {TOOLCHAINS_DIR}")
    return True


def resolve_w64devkit_zip_url(opener) -> str | None:
    try:
        with opener.open(W64DEVKIT_API_URL, timeout=20) as resp:
            data = json.loads(resp.read().decode("utf-8"))
        for asset in data.get("assets", []):
            name = asset.get("name", "")
            if name.startswith("w64devkit-x64-") and name.endswith(".zip"):
                return asset["browser_download_url"]
        for asset in data.get("assets", []):
            name = asset.get("name", "")
            if "w64devkit" in name and name.endswith(".zip") and "i686" not in name:
                return asset["browser_download_url"]
    except Exception as exc:
        print(f"  Warning: could not query GitHub releases for w64devkit ({exc})")
    return None


def ensure_sim_toolchain(opener, force: bool, check_only: bool) -> bool:
    found = find_sim_gcc()
    if found and not force:
        print(f"[OK]   Simulator Host GCC: {found}")
        return True
    if os.name != "nt":
        print("[MISS] Host gcc not found on PATH; install gcc via your system package manager.")
        return False
    print(f"[MISS] Windows Simulator GCC (w64devkit): not found in {W64DEVKIT_DIR} or PATH")
    if check_only:
        return False

    zip_url = resolve_w64devkit_zip_url(opener)
    if not zip_url:
        print("  Could not resolve w64devkit .zip download URL.")
        print(f"  Please download w64devkit manually from https://github.com/skeeto/w64devkit/releases and extract to {W64DEVKIT_DIR}")
        return False

    W64DEVKIT_DIR.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as td:
        zf_path = download_file(zip_url, Path(td) / "w64devkit.zip", opener)
        extract_root = Path(td) / "ext"
        extract_root.mkdir()
        print("  Extracting w64devkit...")
        with zipfile.ZipFile(zf_path, "r") as zf:
            zf.extractall(extract_root)
        inner = extract_root / "w64devkit"
        src_root = inner if inner.is_dir() else extract_root
        if W64DEVKIT_DIR.exists():
            shutil.rmtree(W64DEVKIT_DIR)
        shutil.move(str(src_root), str(W64DEVKIT_DIR))
    print(f"[OK]   w64devkit installed to {W64DEVKIT_DIR}")
    return True


def ensure_firmware(opener, check_only: bool) -> bool:
    if FIRMWARE_DATA_JSON.exists():
        print(f"[OK]   Firmware index: {FIRMWARE_DATA_JSON}")
    else:
        print(f"[MISS] Firmware index: {FIRMWARE_DATA_JSON} (optional, only needed for `fw_fetch.py` / `analyze`)")
        if check_only:
            return False
        download_file(FIRMWARE_INDEX_URL, FIRMWARE_DATA_JSON, opener)

    if not check_only:
        cmd = [sys.executable, str(ROOT / "tools" / "fw_fetch.py")]
        print("  >>", " ".join(cmd))
        subprocess.check_call(cmd)
    return True


def main():
    ap = argparse.ArgumentParser(description="Bootstrap Xiaomi Vela Native APP SDK dependencies")
    ap.add_argument("--check", action="store_true", help="Only check dependency status without downloading")
    ap.add_argument("--force", action="store_true", help="Re-download existing LVGL/toolchains")
    ap.add_argument("--install-pip", action="store_true", help="Run pip install for missing Python packages")
    ap.add_argument("--proxy", help="HTTP/HTTPS proxy URL (e.g. http://127.0.0.1:10808)")
    ap.add_argument("--skip-lvgl", action="store_true", help="Skip LVGL 9.2.2 setup")
    ap.add_argument("--skip-arm", action="store_true", help="Skip ARM GNU Toolchain setup")
    ap.add_argument("--skip-sim", action="store_true", help="Skip Windows PC Simulator GCC (w64devkit) setup")
    ap.add_argument("--with-firmware", action="store_true", help="Also download firmware/data.json and extract full vela_ap.bin files")
    args = ap.parse_args()

    proxy = args.proxy or os.environ.get("HTTPS_PROXY") or os.environ.get("HTTP_PROXY")
    opener = make_opener(proxy)

    print(f"=== Vela Native SDK Bootstrap ({ROOT}) ===")
    missing_pip = check_python_deps(args.install_pip, args.check)
    ok_lvgl = True if args.skip_lvgl else ensure_lvgl(opener, args.force, args.check)
    ok_arm = True if args.skip_arm else ensure_arm_toolchain(opener, args.force, args.check)
    ok_sim = True if args.skip_sim else ensure_sim_toolchain(opener, args.force, args.check)
    ok_fw = True
    if args.with_firmware:
        ok_fw = ensure_firmware(opener, args.check)

    all_ok = (not missing_pip) and ok_lvgl and ok_arm and ok_sim and ok_fw
    print("=== Summary:", "READY ===" if all_ok else "INCOMPLETE (see [MISS] items above) ===")
    if args.check and not all_ok:
        sys.exit(1)


if __name__ == "__main__":
    main()
