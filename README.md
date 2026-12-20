# Xiaomi Vela Native APP SDK

面向小米可穿戴设备（**Xiaomi Vela = Apache NuttX RTOS + LVGL 9 + MiWear**）的第三方 **C/C++ 原生应用开发套件**。

相比官方仅对第三方开放的 QuickApp（JavaScript 解释执行，存在明显的内存与帧率开销），本 SDK 允许开发者直接使用 **C/C++ + 硬件 FPU + 原生 LVGL 9** 编写高性能穿戴应用，并通过同一套代码同时编译为：

1. **ARM Cortex-M33 / M55 Thumb-2 `ET_REL` 可重定位内核模块（`.elf`）** —— 通过 `-r -T vela_module.ld` 与 `.init_array`/`.fini_array` 构造/析构表链接，零外部未定义符号、零 `libgcc` helper 泄漏，直连 NuttX `insmod` 加载器。
2. **Windows 原生 PC 模拟器（`*_sim.exe`）** —— 内置完整 LVGL 9.2.2 与设备屏幕遮罩（圆屏 / 药丸屏 / 方屏）、鼠标模拟触控、实时 FPS HUD 与无头自动截图，无需真机即可完成 UI 布局与交互调试。

> **当前验证状态（5/6 款设备已真实固件 QEMU 全链路通过 —— 含全部 3 款无 `insmod` 手环！）**
> - **小米手环 10 Pro (`band10pro-p67`, `fw 3.101.043`, `336×480`)**：`hello_native`（点击计数 `Native Taps: 1`）+ `perf_demo`（双模块共存、真实 `V` 图标、硬浮点 60Hz 频谱 **54–59 FPS**、`BOOST` 原生系统通知弹窗）+ 真机 LVGL 9 帧缓冲/触控/PSRAM `malloc`/`free` 全量验证通过；
> - **红米手表 6 (`redmi-watch6-p65`, `fw 3.100.043`, `432×514`)**：`hello_native`（点击计数 `Native Taps: 1`）+ `perf_demo`（双模块共存、应用宫格真实 `V` 图标、硬浮点 60Hz 频谱 `Frame #196 | 392 kFPU`）全部一次零崩溃通过（注：`BOOST` 通知弹窗因表冠唤醒触发 QEMU `board_reset` 断点暂未复测）；
> - **小米手环 11 (`band11`, `fw 4.100.155`, `212×520`, Vela 4 ABI v3，无原厂 `insmod`)**：**VNAP 自重定位扁平载荷 + 纯原生 NSH `mw`/`exec`** 全链路一次零崩溃通过！`hello_native.vnap` (`1,588 B`，点击计数 `Native Taps: 1`) 与 `perf_demo.vnap` (`2,628 B`，硬浮点 60Hz 7 柱频谱 `Frame #712 | 1424 kFPU`、`BOOST` Vela 4 原生系统通知) 全部通过（[qemu_real_band11_perf.png](docs/screenshots/qemu_real_band11_perf.png)）；
> - **小米手环 10 (`band10`, `fw 3.1.28`, `212×520`, ABI v2，无原厂 `insmod`)**：**VNAP + 纯原生 NSH `mw`/`exec`** 全链路首次零崩溃通过！`hello_native.vnap` (`1,636 B`，点击计数 `Native Taps: 1`，完整 `on_create`/`on_destroy`) 与 `perf_demo.vnap` (`2,676 B`，双应用共存、硬浮点 60Hz 7 柱频谱 `Frame #84 | 168 kFPU`、`BOOST` 弹出带真实橙色 `V` 图标的系统通知提醒) 全部通过（[qemu_real_band10_perf.png](docs/screenshots/qemu_real_band10_perf.png)）；
> - **小米手环 9 Pro (`band9pro`, `fw 3.1.190`, `336×480`, 混合 ABI v4，无原厂 `insmod`)**：**VNAP + 纯原生 NSH `mw`/`exec`** 全链路首次零崩溃通过！`hello_native.vnap` (`1,600 B`，点击计数 `Native Taps: 1`，完整 `on_create`/`on_destroy`) 与 `perf_demo.vnap` (`2,636 B`，双应用共存、硬浮点 60Hz 频谱 `Frame #876 | 1752 kFPU`、`BOOST` 弹出带真实橙色 `V` 图标的系统通知横幅) 全部通过（[qemu_real_band9pro_perf.png](docs/screenshots/qemu_real_band9pro_perf.png)）；
> - 仅剩 1 款设备（`redmiwatch5`）待真机/QEMU 联调，已完成全量固件符号提取、ARM 交叉编译与 PC 模拟器验证。

### 实机固件运行效果（QEMU 真实零售固件）

| 小米手环 10 Pro (`insmod`) | 小米手环 11 (`VNAP` 免 `insmod`, Vela 4) | 小米手环 10 (`VNAP` 免 `insmod`) | 小米手环 9 Pro (`VNAP` 免 `insmod`) |
| :---: | :---: | :---: | :---: |
| ![Band 10 Pro](docs/screenshots/qemu_real_band10pro_perf.png) | ![Band 11](docs/screenshots/qemu_real_band11_perf.png) | ![Band 10](docs/screenshots/qemu_real_band10_perf.png) | ![Band 9 Pro](docs/screenshots/qemu_real_band9pro_perf.png) |

> **⚠️ HyperOS 4 重要兼容性说明（已基于 Band 10 Pro OS4 `fw 4.103.053` 固件反汇编实证）**
> 升级至 **HyperOS 4（如 `p67cn` `4.103.053`）** 后，小米在表盘 Lua 运行时（`mlua pmain()`）中显式移除了 `os.execute`、`os.remove`、`os.rename`、`os.exit`、`os.tmpname`、`io.popen`、`io.tmpfile`（全部置 `nil`），并对 `io.open`/`lines`/`input`/`output` 加入了路径限制闭包。**因此零售真机通过 Lua 表盘安装/拉起原生应用的链路仅适用于 HyperOS 3（OS3）固件；已升级 OS4 的设备仅在 NSH / QEMU / 调试环境下可加载原生模块。**

---

## 目录

- [核心特性](#核心特性)
- [支持设备矩阵（6 款方屏 / 跑道屏）](#支持设备矩阵6-款方屏--跑道屏)
- [项目结构](#项目结构)
- [环境与工具链](#环境与工具链)
- [5 分钟快速上手](#5-分钟快速上手)
- [最小原生应用代码走读](#最小原生应用代码走读)
- [真机安装与部署指南](#真机安装与部署指南)
  - [HyperOS 4 固件限制与兼容性说明](#hyperos-4-固件限制与兼容性说明)
- [适配新固件与新设备](#适配新固件与新设备)
- [开发红线与常见问题 (FAQ)](#开发红线与常见问题-faq)

---

## 核心特性

- **一套源码，双端编译**：同一份 `main.c`（仅 `#include <vela/vela_sdk.h>`）既可用 `vela_cli.py sim` 编译到 Windows PC 实时调试，也可用 `vela_cli.py build` 交叉编译为目标芯片的 Thumb-2 `ET_REL` 模块。
- **幂等模块生命周期 (`VELA_DEFINE_MODULE`)**：自动生成带 `__attribute__((constructor, used))`（`.init_array`）与 `__attribute__((destructor, used))`（`.fini_array`）的模块生命周期入口，完美契合 NuttX 11 `modlib_insert` / `rmmod` 的真实调用链，并内置防重入保护。
- **统一能力裁剪宏 (`VELA_HAS_*`)**：通过 `VELA_HAS_SYSLOG`、`VELA_HAS_SNPRINTF`、`VELA_HAS_LV_TIMER`、`VELA_HAS_LVGL_UI`、`VELA_HAS_LV_BTN`、`VELA_HAS_LV_STYLE`、`VELA_HAS_LV_EVENTS`、`VELA_HAS_NOTIFY` 自动适配不同机型的符号覆盖等级与 PC 模拟器。
- **自动 ABI 安全闸门 (`verify_elf.py`)**：每次交叉编译后自动校验 `ELF32-ARM-LE`、`ET_REL`、非空 `.init_array`、`UndefSym == 0`、禁止 `__aeabi_*` 软浮点/除法符号泄漏。
- **全量固件自动解析管线**：`fw_fetch.py` 仅选择 `_full_` 全量包（自动规避 `add` 增量包），通过 HTTP Range 请求在数秒内只提取几 MB 的 `vela_ap.bin`（同时兼容标准 ZIP 与小米 `0x7E5A5A60`/`ZZZ~` 私有容器）。
- **版本锁定的 Lua 表盘安装器**：`vela_cli.py package` 自动产出带 `getprop ro.build.version` 强校验的 `watchface/app/lua/main.lua` 与 `module.fprj`，防止跨固件版本误调错误函数地址。

---

## 支持设备矩阵（6 款方屏 / 跑道屏）

以下全部基于各设备**全量固件（`full`）**或实机固件中的 `vela_ap.bin` 提取并校验（固件源：[hrk666666/firmware-archives-public](https://hrk666666.github.io/firmware-archives-public/)）：

| Target Slug | 设备名称（含兼容变体代码） | 已验证固件 & Hash | SoC / CPU / FPU | 屏幕规格 | 零售固件加载器 | Lua 5.4 | 符号覆盖 |
| :--- | :--- | :--- | :--- | :--- | :--- | :---: | :--- |
| `band10pro` | **小米手环 10 Pro** / 陶瓷版 (`p67cn`, `p67tc`) | `miwear.watch.p67cn_v3.101.043_full_a4ce8564.bin` (`a4ce8564`) | `BES2700iMP` / Cortex-M33 / `fpv5-sp-d16` | `336×480` 方屏 | **NSH `insmod`** (`ET_REL`) + `exec`/`mw` | 是 (OS3) | **107 code / 5 data** (`verified_full`，含真机触控 + PSRAM `malloc`/`free`，**已实机验证**) |
| `redmiwatch6` | **红米手表 6** (`miwear.watch.p65`) | `miwear.watch.p65_v3.100.043_full_662aa7db.bin` (`662aa7db`) | `BES2700iMP` / Cortex-M33 / `fpv5-sp-d16` | `432×514` 方屏 | **NSH `insmod`** (`ET_REL`) + `exec`/`mw` | 是 | **37 code** (`verified_core`，**已实机固件验证**) |
| `redmiwatch5` | **红米手表 5** (`miwear.watch.o65`) | `miwear.watch.o65_v3.100.105_full_987d7afe.bin` (`987d7afe`) | `BES2700iMP` / Cortex-M33 / `fpv5-sp-d16` | `432×514` 方屏 | **NSH `insmod`** (`ET_REL`) + `exec`/`mw` | 否 | **42 code** (`verified_core`，完整交互 UI + FPU，仅 NSH) |
| `band11` | **小米手环 11** / NFC (`q66cn`, `q66nfc`) | `fw 4.100.155` (QEMU 实机) & `v4.100.179_full_a93678a9.bin` | `BES2700iMP` / Cortex-M33 / `fpv5-sp-d16` | `212×520` 药丸屏 | **VNAP + NSH `mw`/`exec`**（无 `insmod`，Vela 4 ABI v3） | 是 | **49 code / 1 data** (`verified_core`，**已实机固件验证**) |
| `band10` | **小米手环 10** / NFC / 陶瓷 / 耀影金 (`o66cn`, `o66nfc`, `o66tc`, `o66lj`) | `fw 3.1.28` (QEMU 实机) & `v3.1.33_full_1426746f.bin` | `BES2700iMP` / Cortex-M33 / `fpv5-sp-d16` | `212×520` 药丸屏 | **VNAP + NSH `mw`/`exec`**（无 `insmod`） | 是 | **47 code** (`verified_core`，**已实机固件验证**) |
| `band9pro` | **小米手环 9 Pro** (`miwear.watch.n67cn`) | `miwear.watch.n67cn_v3.1.190_full_77174e6a.bin` (`77174e6a`) | `BES2700iMP` / Cortex-M33 / `fpv5-sp-d16` | `336×480` 方屏 | **VNAP + NSH `mw`/`exec`**（无 `insmod`，ABI v4） | 是 | **48 code / 1 data** (`verified_core`，**已实机固件验证**) |

> **变体共用说明**：经校验，小米手环 10 标准版与 NFC 版（`1426746f`）、小米手环 11 标准版与 NFC 版（`a93678a9`）、小米手环 10 Pro 标准版与陶瓷版（`a4ce8564`）使用**字节级完全一致的全量固件**，直接选用对应的基础 `slug` 即可。
> **设备现状说明**：
> - **`band10pro` / `redmiwatch6`**：零售全量固件同时内置 `insmod` 与 Lua 5.4，支持 NSH 与 Lua 表盘安装器两种路径。
> - **`redmiwatch5`**：零售全量固件内置 `insmod`，但未编译 Lua 5.4，需通过 NSH 路径加载。
> - **`band9pro` / `band10` / `band11`**：全量固件均完整内置 NuttX NSH（含 `exec` / `mw` / `dd` / `source`）与 Lua 5.4，未内置 `insmod`；SDK 提供自重定位扁平载荷 **`mk_vnap.py` (`.vnap`)** + 纯原生 NSH `mw`/`exec` 引导脚本，免 `insmod` 直接在 PSRAM 双总线（D-Bus `0x3Cxxxxxx` / I-Bus `0x1Cxxxxxx`）执行原生代码。

---

## 项目结构

```text
Vela-Native-SDK/
├── include/vela/               # 开发者面向的 C/C++ SDK 头文件
│   ├── vela_sdk.h              # 总入口头文件与 VELA_HAS_* 能力宏
│   ├── vela_types.h            # Thumb 跳转宏、vela_mod_info_t、VELA_DEFINE_MODULE
│   ├── vela_platform.h         # 按 -DVELA_TARGET 自动包含对应设备的 symbols.h
│   ├── vela_sys.h              # syslog / snprintf / 零依赖 memset/strncpy 工具
│   ├── vela_lvgl.h             # LVGL 9 绑定（真机直接宏跳转 / 模拟器直连真实 LVGL 9.2）
│   ├── vela_app.h              # MiWear PackageManager 与 Launcher 注册接口
│   ├── vela_screen.h           # 亮屏 / 息屏 / 屏保控制接口
│   ├── vela_notify.h           # 系统通知弹窗接口
│   ├── vela_sensor.h           # uORB 传感器（加速度/陀螺仪/磁力计/心率/GNSS）与 NFC 封装
│   └── vela_sim_bridge.h       # Windows 模拟器桥接层声明
├── cmake/                      # CMake 工具链、PIC 链接脚本与双端构建模板
│   ├── arm-vela-toolchain.cmake
│   ├── vela_module.ld
│   ├── vela_native_app.cmake
│   └── vela_simulator_app.cmake
├── simulator/                  # Windows Win32 + LVGL 9.2.2 本地模拟器后端
│   ├── lvgl/                   # LVGL 9.2.2 源码
│   ├── lv_conf.h
│   └── vela_sim_main.c
├── targets/                    # 6 款设备的分析结果（target.json + symbols.h）与 devices.json
├── tools/                      # 开发者命令行工具与逆向管线
│   ├── vela_cli.py             # 主 CLI：devices / bootstrap / new / sim / build / verify / package / analyze
│   ├── bootstrap.py            # 一键检查并拉取 LVGL 9.2.2、ARM/MinGW 工具链与可选固件
│   ├── verify_elf.py           # ELF ABI & 零未定义符号安全校验器
│   ├── fw_fetch.py             # HTTP Range 全量固件提取器（支持 ZIP 与 0x7E5A5A60）
│   └── fw_analyzer.py          # vela_ap.bin 内存布局 / NSH / 核心符号自动化分析器
├── examples/                   # 官方示例工程
│   ├── hello_native/           # 最小交互计数器示例（~3.9 KB）
│   └── perf_demo/              # 60Hz 硬件 FPU 频谱 + 按钮 + 系统通知示例（~5.4 KB）
├── docs/DEVELOPMENT_GUIDE.md   # 底层架构与开发进阶文档
├── firmware/                   # data.json 与已提取的各设备全量 vela_ap.bin
└── toolchains/                 # 内置便携版 ARM GCC 14.2 与 w64devkit GCC 16.2
```

---

## 环境与工具链

由于便携工具链、LVGL 源码与固件镜像体积较大，`.gitignore` 已排除 `toolchains/`、`simulator/lvgl/` 与 `firmware/`。**克隆仓库后只需运行引导脚本即可一键检查并拉取缺失依赖**：

```powershell
# 1. 安装 Python 依赖
pip install cmake ninja pyelftools capstone requests lz4 zstandard

# 2. 检查当前环境（不下载）
python tools/bootstrap.py --check

# 3. 自动下载缺失的 LVGL 9.2.2 与 ARM / Windows 模拟器工具链（也可用 python tools/vela_cli.py bootstrap）
python tools/bootstrap.py

# （可选）如需重新分析固件，额外拉取 firmware/data.json 并提取各设备全量 vela_ap.bin：
python tools/bootstrap.py --with-firmware
```

环境组件清单：
- **Python**：3.11+（`cmake`、`ninja`、`pyelftools`、`capstone`、`requests`、`lz4`、`zstandard`）
- **ARM 交叉编译器**：优先使用 `toolchains/bin/arm-none-eabi-gcc`（Arm GNU Toolchain 14.2.Rel1），若未放置则自动回退到系统 `PATH`
- **Windows PC 模拟器编译器**：优先使用 `toolchains/w64devkit/bin/gcc.exe`（w64devkit），自动回退到系统 `PATH`
- **模拟器 UI 引擎**：`simulator/lvgl/`（LVGL v9.2.2）

---

## 5 分钟快速上手

以下命令均在仓库根目录下执行（PowerShell / 终端均可）。

### 1. 查看支持的设备与全量固件版本

```powershell
python tools/vela_cli.py devices
```

### 2. 在 Windows PC 模拟器中实时运行示例（免真机）

```powershell
# 交互窗口运行 hello_native（小米手环 10 Pro 336x480 方屏）
python tools/vela_cli.py sim examples/hello_native -t band10pro

# 交互窗口运行 perf_demo（红米手表 6 432x514 方屏，60Hz 硬件浮点频谱）
python tools/vela_cli.py sim examples/perf_demo -t redmiwatch6

# 无头渲染并模拟点击坐标，导出 PNG 截图（适合 CI / 回归测试）
python tools/vela_cli.py sim examples/hello_native -t band10pro --frames 35 --click 168,304 --screenshot dist/sim_screenshots/hello_band10pro.png
python tools/vela_cli.py sim examples/perf_demo -t band11 --frames 30 --screenshot dist/sim_screenshots/perf_band11.png
```

### 3. 交叉编译为真机 ARM ELF 并自动校验 ABI

```powershell
# 编译 hello_native 到小米手环 10 Pro（输出 examples/hello_native/build/band10pro/hello_native.elf）
python tools/vela_cli.py build examples/hello_native -t band10pro

# 编译 perf_demo 到红米手表 6（Cortex-M33）
python tools/vela_cli.py build examples/perf_demo -t redmiwatch6
```

构建完成后会自动执行 `verify_elf.py`，确认输出如下安全指标才算通过：

- `ELF32 ARM Little-Endian` + `e_type = ET_REL`
- 存在非空 `.init_array`（NuttX `modlib_insert` 执行入口）与 `.fini_array`
- `UndefSym = 0`（零未定义外部符号，零 `__aeabi_*` 泄漏）

### 4. 创建你自己的 Native APP 项目

```powershell
python tools/vela_cli.py new apps/my_clock
python tools/vela_cli.py sim apps/my_clock -t band10pro
python tools/vela_cli.py build apps/my_clock -t band10pro
```

### 5. 一键打包真机部署包（NSH + Lua 表盘安装器）

```powershell
python tools/vela_cli.py package examples/hello_native/build/band10pro/hello_native.elf -t band10pro -o dist/hello_band10pro
```

打包产物结构：

```text
dist/hello_band10pro/
├── hello_native.elf                        # 供 NSH 直接推送到 /data/
├── DEPLOY.md                               # 当前目标设备的专属部署手册
└── watchface/                              # 完整 Lua 表盘安装器工程
    ├── module.fprj                         # 表盘工程元数据（屏幕分辨率/版本/入口）
    └── app/lua/
        ├── main.lua                        # 自动核验 ro.build.version 后执行 insmod
        └── hello_native_3.101.043.elf      # 绑定全量固件 3.101.043 的模块
```

---

## 最小原生应用代码走读

每个 Vela Native APP 只需引入 `<vela/vela_sdk.h>`，通过 `VELA_DEFINE_MODULE(init, exit)` 导出模块生命周期，并在 LVGL UI 线程定时器回调中向 MiWear PackageManager 注册应用与页面：

```c
#include <vela/vela_sdk.h>

#define APP_TAG    "com.vela.native.demo"
#define MY_APP_ID  (VELA_USER_APP_ID_BASE + 0x10u)

static miwear_app_t  g_app;
static miwear_page_t g_page;
#ifdef VELA_HAS_LV_TIMER
static void *g_boot_timer = NULL;
#endif

static char *demo_get_name(void) { return "Native Demo"; }

static int demo_on_create(void *page, lv_obj_t *root, void *data)
{
    (void)page; (void)data;
#ifdef VELA_HAS_LVGL_UI
    lv_obj_t *bg = lv_obj_create(root, NULL);
    lv_obj_set_size(bg, VELA_SCREEN_W, VELA_SCREEN_H);
#  ifdef VELA_HAS_LV_STYLE
    lv_obj_set_style_bg_color(bg, lv_color_hex(0x0D1117), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(bg, LV_OPA_COVER, LV_PART_MAIN);
#  endif
    lv_obj_t *lbl = lv_label_create(bg);
    lv_label_set_text(lbl, "Hello Vela Native!");
    lv_obj_align(lbl, LV_ALIGN_CENTER, 0, 0);
#else
    (void)root;
#endif
    return 0;
}

static int demo_on_destroy(void *page, lv_obj_t *root, void *data)
{
    (void)page; (void)root; (void)data;
    return 0;
}

static void register_on_ui_thread(lv_timer_t *timer)
{
    (void)timer;
#ifdef VELA_HAS_LV_TIMER
    if (g_boot_timer) { lv_timer_delete(g_boot_timer); g_boot_timer = NULL; }
#endif
    vela_memset(&g_app, 0, sizeof(g_app));
    g_app.name   = APP_TAG;
    g_app.app_id = MY_APP_ID;
#if defined(VELA_APP_ABI_VERSION) && (VELA_APP_ABI_VERSION == 1)
    g_app.get_app_name = demo_get_name;
#else
    g_app.app_get_name = demo_get_name;
#endif

    vela_memset(&g_page, 0, sizeof(g_page));
    g_page.page_name  = "main";
    g_page.page_id    = 0;
    g_page.app_id     = MY_APP_ID;
    g_page.layer      = 1;
    g_page.on_create  = demo_on_create;
    g_page.on_destroy = demo_on_destroy;

#if defined(vela_pm_install) && defined(app_launcher_add)
    miwear_page_t *pages[] = { &g_page };
    if (vela_pm_install(&g_app, pages, 1) == 0) {
        app_launcher_add(MY_APP_ID);
    }
#endif
}

static int demo_init(void)
{
#ifdef VELA_HAS_LV_TIMER
    g_boot_timer = lv_timer_create(register_on_ui_thread, 200, NULL);
#else
    register_on_ui_thread(NULL);
#endif
    return 0;
}

static void demo_exit(void)
{
#ifdef VELA_HAS_LV_TIMER
    if (g_boot_timer) { lv_timer_delete(g_boot_timer); g_boot_timer = NULL; }
#endif
}

VELA_DEFINE_MODULE(demo_init, demo_exit)
```

更多完整示例请参考：
- `examples/hello_native/main.c`（交互按钮计数）
- `examples/perf_demo/main.c`（60Hz FP32 DSP + 7 柱频谱 + 按钮切换 + 系统通知弹窗）

---

## 真机安装与部署指南

> **强制前提**：小米零售固件的内核符号表已被裁剪（`symtab` 为空），Native 模块通过固件内绝对地址调用系统函数。因此 **ELF 绑定的固件版本必须与真机 `getprop ro.build.version` 完全一致**，否则调用会跳转至错误地址并触发设备重启。

### 方式 A：NSH 命令行直接加载（适合串口 / ADB / 调试口开发）

适用设备：`band10pro`、`redmiwatch5`、`redmiwatch6`。

```sh
# 1. 核对真机固件版本
nsh> getprop ro.build.version

# 2. 将编译好的 .elf 推送至 /data/ 目录后加载
nsh> insmod /data/hello_native.elf hello_native

# 3. 确认模块已驻留内存
nsh> lsmod

# 4. 卸载模块（热更新覆盖 ELF 前必须先卸载）
nsh> rmmod hello_native
```

### 方式 B：Lua 表盘安装器（免拆机，仅适用于未封禁 `os.execute` 的 OS3 / 早期固件）

适用设备：`band10pro`（OS3 `3.101.043`）、`redmiwatch6`（OS3 `3.100.043`）等**未启用 HyperOS 4 Lua 沙箱加固**的固件。

1. 运行 `python tools/vela_cli.py package <app>.elf -t <slug> -o dist/<bundle>` 生成 `watchface/` 工程。
2. 使用社区表盘打包工具（如 EasyFace）将 `watchface/` 打包为 `.bin` 表盘文件。
3. 将表盘安装到手表/手环并切换为当前表盘。
4. 表盘界面会自动读取 `ro.build.version`：
   - **绿色提示 `Firmware matched`**：点击 **INSTALL & RUN**，脚本将 ELF 复制到 `/data/` 并执行 `rmmod` + `insmod`，完成后即可在系统应用列表中打开你的 Native APP。
   - **红色提示 `FW mismatch`**：安装器会自动阻止执行，避免崩溃。
5. 设备重启后内存模块会被清空（`/data/` 文件仍保留），切回该表盘再次点击 **INSTALL & RUN** 即可重新加载。

### HyperOS 4 固件限制与兼容性说明

经对 **小米手环 10 Pro HyperOS 4 全量固件（`miwear.watch.p67cn`，`fw 4.103.053`）** 的 `vela_ap.bin` 进行实证分析，升级至 HyperOS 4 后存在以下关键限制：

1. **表盘 Lua 沙箱已封堵命令执行与系统文件操作**：
   - 在 `mlua` 入口 `pmain()` 中，`os.execute`、`os.remove`、`os.rename`、`os.exit`、`os.tmpname` 均被显式置为 `nil`；
   - `io.popen`、`io.tmpfile` 同样被显式置为 `nil`；
   - `io.open`、`io.lines`、`io.input`、`io.output` 全部被路径校验 C 闭包接管限制访问范围。
   - **影响**：零售真机一旦升级至已包含该沙箱策略的 HyperOS 4 固件，**所有基于 Lua 表盘 `os.execute` 触发 NSH / `insmod` 的免拆机安装链路均会失效**（包含社区主流的 Lua 引导表盘与同类模块管理器激活入口）。
2. **QuickApp（AIOTJS / QuickJS）接口边界**：
   - OS4 内置的 QuickApp 运行时仅暴露标准 `system.*` / `service.*` 沙箱模块（如 `system.app`、`system.file`、`system.geolocation`、`system.sensor`、`system.storage` 等），未提供任何 NSH / 进程执行 / 内核模块加载接口，且未内置完整 WAMR/WebAssembly 运行时。
3. **OTA 固件包签名限制**：
   - 官方 OTA 包携带完整的 `META-INF/MANIFEST.MF`、`CERT.SF`、`CERT.RSA` 签名校验文件，零售机无法刷入未经官方签名的修改固件包。
4. **当前可用范围汇总**：
   - **OS3 / 未封禁 `os.execute` 的固件**：可正常使用 Lua 表盘免拆机部署与本 SDK 全部原生能力（**如需在零售真机上运行原生应用，请勿升级至 HyperOS 4**）；
   - **HyperOS 4（`4.103.053` 及更高版本）**：NuttX 内核中仍保留 NSH `insmod` / `rmmod` / `lsmod` 与 `posix_spawn`，因此仍可在 **QEMU 模拟器 / 串口 / 工程调试环境** 下开发与加载原生模块；面向无调试口的 OS4 零售真机分发应用则需走官方 **Vela QuickApp（`.rpk`）**。

### 方式 C：无 `insmod` 设备的 VNAP 自重定位载荷 + 纯原生 NSH（已验证：手环 11 / 10 / 9 Pro）

适用设备：`band11`、`band9pro`、`band10`（零售固件均无 `insmod`，但均带完整 NSH `mw` / `exec` / `source`）。

```powershell
# 1. 编译目标并打包自重定位扁平载荷 .vnap + 纯 NSH 引导脚本
python tools/vela_cli.py build examples/perf_demo -t band11
python tools/mk_vnap.py examples/perf_demo/build/band11/CMakeFiles/perf_demo.dir/main.c.obj dist/perf_band11/perf_demo.vnap targets/band11/fw_4.100.155/symbols.json /data/perf_demo.vnap dist/perf_band11/load_perf.sh
```

将 `perf_demo.vnap`、`load_perf.sh` 与 `assets/vela_app_icon.png` 推送至设备 `/data/` 后，**保持屏幕点亮**并在 NSH 中执行：

```sh
ap> source /data/load_perf.sh
# 160B 引导桩自动 open/malloc/read 至 PSRAM D-Bus (0x3Cxxxxxx)，
# 跳转 I-Bus 别名 (0x1Cxxxxxx | 1) 完成自重定位并注册到 MiWear 启动器
```

---

## 适配新固件与新设备

当官方发布新版本全量固件时，只需两步即可自动刷新目标配置：

```powershell
# 1. 仅拉取指定设备的最新 _full_ 全量固件中的 vela_ap.bin（自动跳过 add 增量包）
python tools/fw_fetch.py

# 2. 重新分析内存布局、NSH 命令表与核心符号，生成 targets/<slug>/target.json 与 symbols.h
python tools/vela_cli.py analyze
```

*(注：若需要针对某台具体机型将 `auto` 符号表扩展至 100+ LVGL/MiWear 符号，可参照 `targets/band10pro/symbols.h` 在 `tools/fw_analyzer.py` 的 curated overlay 中按 `(slug, fw_version)` 添加已校验地址表。)*

---

## 开发红线与常见问题 (FAQ)

### 1. 为什么必须使用全量（`full`）固件而不能用增量（`add`）固件？
增量 OTA 包仅包含二进制差分补丁，往往不包含完整的 `vela_ap.bin` 框架镜像或缺少完整代码段，无法还原准确的函数虚拟地址（VA）。本 SDK 的 `fw_fetch.py` 已内置策略，**严格仅选择文件名含 `_full_` 的全量固件**。

### 2. 为什么要求 `UndefSym == 0` 且禁止 `libgcc` 的 `__aeabi_*`？
零售 Vela 固件的 `modlib` 没有导出 libc/libgcc 符号表。一旦代码触发 64 位整数除法（`__aeabi_uldivmod`）、软浮点辅助函数或标准库 `memcpy`/`memset` 外部符号，真机 `insmod` 必然因无法解析符号而失败。SDK 已通过 `-ffreestanding -nostdlib`、硬件 FPU 编译参数以及 `vela_memset`/`vela_strncpy`/`vela_i32_to_str` 内联辅助函数规避此问题，并由 `verify_elf.py` 在编译阶段直接拦截。

### 3. 为什么必须在 `lv_timer_create` 回调里注册 App，而不是在 `module_initialize` 中直接创建 LVGL 控件？
`insmod` 运行在 NSH 线程上下文，而 LVGL 9 并非线程安全。直接在 `module_initialize()` 中调用 `lv_*` 或 MiWear UI 注册极易引发竞态崩溃。推荐做法是在 `module_initialize()` 中创建一个一次性 `lv_timer_create(..., 150~200, NULL)`，把应用注册与 UI 操作安全投递到 LVGL 主线程执行。

### 4. 如何在无 GUI 桌面或自动化脚本中测试模拟器界面？
Windows 模拟器采用动态加载 `user32.dll`/`gdi32.dll` 架构，传入 `--screenshot <path>.png` 时会进入纯内存无头模式，支持 `--frames N` 推进动画帧以及 `--click X,Y` 注入触控事件：

```powershell
python tools/vela_cli.py sim examples/hello_native -t band10pro --frames 35 --click 168,304 --screenshot dist/sim_screenshots/test.png
```

### 5. 已注册到系统启动器的模块可以直接 `rmmod` 吗？
`g_app` 与 `g_page` 结构体驻留在模块的 `.bss`/`.data` 堆内存中。如果模块已通过 `vela_pm_install` + `app_launcher_add` 注册到系统应用列表，**在未注销应用或未重启设备前直接 `rmmod`**，会导致系统启动器持有悬空指针。开发期建议通过重启或先反注册再热重载；无 UI 启动器注册的后台纯服务模块则可直接 `rmmod` 卸载（会自动执行 `.fini_array` 析构）。

---

## 致谢与参考

- 固件镜像归档：[hrk666666/firmware-archives-public](https://hrk666666.github.io/firmware-archives-public/)
- 社区 Vela / MiWear Native 模块机制与 `band10pro fw 3.101.043` 符号研究参考：[m0tral/MiWatchNativeApps](https://github.com/m0tral/MiWatchNativeApps)（MIT License）
- 底层 RTOS 与 UI 框架：[Apache NuttX](https://nuttx.apache.org/)、[Xiaomi OpenVela](https://github.com/open-vela)、[LVGL 9](https://lvgl.io/)
