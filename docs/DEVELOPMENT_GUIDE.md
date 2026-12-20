# Xiaomi Vela Native APP SDK 开发者指南

## 1. 为什么原生开发比 QuickApp 快一个数量级？

- **QuickApp (JS/QuickJS)**：JS 解析执行 + 布局引擎 + JS-to-C 桥接拷贝 + GC 抖动，在主频 192–320 MHz 的 Cortex-M33 MCU 上极易掉帧。
- **Vela Native App (C/C++)**：直接编译为 ARM Thumb-2 机器码，零 GC、零解释器开销，直接调用硬件单精度 FPU（`fpv5-sp-d16`）与固件内置 LVGL 9 引擎。

---

## 2. 首次克隆环境初始化

仓库不包含体积较大的 `toolchains/`、`simulator/lvgl/` 与 `firmware/`，克隆后运行引导脚本自动检测或拉取依赖：

```powershell
# 仅检查当前环境（Python 依赖、LVGL 9.2.2、ARM GCC、Windows 模拟器 GCC）
python tools/bootstrap.py --check

# 自动拉取缺失的 LVGL 9.2.2 与便携工具链（可选追加 --with-firmware 拉取固件表并提取 vela_ap.bin）
python tools/bootstrap.py
```

---

## 3. 一份代码，双端编译（PC 模拟器 + 真机模块）

你的应用只需要一行头文件：
```c
#include <vela/vela_sdk.h>
```
同一个 `CMakeLists.txt` 与 `main.c` 支持两种构建模式，覆盖全部 **6 款方屏/跑道屏目标设备**：
`band10pro`、`redmiwatch6`、`redmiwatch5`、`band11`、`band10`、`band9pro`。

### 3.1 Windows 本地 LVGL 9 模拟器（推荐日常开发）
```powershell
# 实时交互窗口（含设备跑道屏/圆角方屏表壳遮罩 + 鼠标模拟触控 + 60 FPS 标题栏）
python tools/vela_cli.py sim examples/perf_demo --target band10pro
python tools/vela_cli.py sim examples/perf_demo --target redmiwatch6
python tools/vela_cli.py sim examples/perf_demo --target band11

# 无头自动化截图测试（支持直接输出 PNG 或 BMP，并可模拟点击坐标）
python tools/vela_cli.py sim examples/hello_native --target band10pro --screenshot dist/out.png --frames 40 --click 168,304
```

### 3.2 真机 ARM 交叉编译 + ABI 安全校验
```powershell
python tools/vela_cli.py build examples/perf_demo --target band10pro
python tools/vela_cli.py build examples/perf_demo --target redmiwatch6
```
构建完成后会自动执行 `tools/verify_elf.py` 校验：
- 必须是 32 位小端 ARM ELF (`EM_ARM`)；
- `e_type` 必须符合 NuttX `modlib_load` 要求（**`ET_REL`** 可重定位内核模块）；
- 必须包含非空 `.init_array`（`VELA_DEFINE_MODULE` 导出的构造表）与合法 Thumb 入口；
- **`UndefSym` 必须为 0**（拦截任何意外引入的 `libc` / `libgcc` / `__aeabi_*` 符号）。

对于零售固件未内置 `insmod` 的设备（`band11`、`band10`、`band9pro`），编译完成后可使用 `tools/mk_vnap.py` 将目标 `.obj` 打包为自重定位 `.vnap` 载荷，经由 NSH `mw`/`exec`/`source` 在 PSRAM 中加载运行（详见根目录 `README.md`）。

---

## 4. 必须遵守的 4 条真机安全铁律

1. **不要在 `module_initialize()` 中直接创建 LVGL 控件或安装 App**
   `insmod` 运行在 NSH Shell 线程，直接调用 UI / PackageManager API 会破坏 LVGL 线程状态导致重启。
   **正确做法**：在 `module_initialize()` 中用 `lv_timer_create(register_cb, 200, NULL)` 延迟到 LVGL 主循环线程执行，并在回调第一行调用 `lv_timer_delete()` 清理定时器。
2. **运行时赋值结构体内的函数指针**
   在可重定位 `ET_REL` / 自重定位 `VNAP` 模块中，静态全局结构体初始化器里的函数指针可能不经过目标环境的运行时重定位。请在 `register_cb` 中以代码语句给 `g_app.app_get_name`、`g_page.on_create`、`g_page.on_destroy` 等字段赋值。
3. **禁止隐式引入 `libc` 或软浮点 `__aeabi_*`**
   - 内存/字符串操作请使用 SDK 内联函数：`vela_memset`、`vela_memcpy`、`vela_strlen`、`vela_strcmp`、`vela_strncpy`、`vela_i32_to_str`。
   - 在当前全部 6 款 BES2700iMP（Cortex-M33 / `fpv5-sp-d16`）设备上，务必使用单精度 `float`（带 `f` 后缀常量如 `3.14f`），避免 `double` 触发 `__aeabi_dmul`/`__aeabi_dadd` 软浮点外部符号。
4. **使用第三方安全 App ID 段 & 留意 HyperOS 4 限制**
   - 请使用 `VELA_USER_APP_ID_BASE` (`0xC0`) 及以上 ID（如 `0xC1`、`0xC2`），避免与系统内置应用（`0x01..0x5F`）冲突。
   - **HyperOS 4 提示**：如 `README.md` 所述，HyperOS 4（如 Band 10 Pro `4.103.053`）已在表盘 Lua 沙箱中移除了 `os.execute` / `io.popen`，零售真机通过 Lua 表盘安装仅适用于未封禁该接口的 OS3 / 早期固件；OS4 设备仅支持 NSH / QEMU / 调试环境加载。

---

## 5. 适配新固件版本或新机型

1. 在 `tools/fw_fetch.py` 中添加新设备代号，运行 `python tools/fw_fetch.py <slug>` 极速抽取全量固件中的 `vela_ap.bin`；
2. 在 `tools/fw_analyzer.py` 的 `DEVICE_CATALOG` 中登记设备参数，运行 `python tools/fw_analyzer.py <slug>` 自动生成 `targets/<slug>/target.json`、`target.cmake` 和 `fw_<ver>/symbols.h`；
3. 如需补充更多 LVGL/MiWear 固件符号，可在 `CURATED_SYMBOLS` 中追加验证后的地址并重新运行 `fw_analyzer.py`。
