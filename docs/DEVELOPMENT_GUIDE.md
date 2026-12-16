# Xiaomi Vela Native APP SDK 开发者指南

## 1. 为什么原生开发比 QuickApp 快一个数量级？

- **QuickApp (JS/QuickJS)**：JS 解析执行 + Yoga 布局树 + JS-to-C 桥接拷贝 + GC 抖动，在主频 192–320 MHz 的 Cortex-M33/M55 MCU 上极易掉帧。
- **Vela Native App (C/C++)**：直接编译为 ARM Thumb-2 机器码，零 GC、零解释器开销，直接调用硬件单/双精度 FPU（`fpv5-sp-d16` / `fpv5-d16`）与固件内置 LVGL 9 引擎。

---

## 2. 一份代码，双端编译（PC 模拟器 + 真机 ELF）

你的应用只需要一行头文件：
```c
#include <vela/vela_sdk.h>
```
同一个 `CMakeLists.txt` 与 `main.c` 支持两种构建模式：

### 2.1 Windows 本地 LVGL 9 模拟器（推荐日常开发）
```powershell
# 实时交互窗口（含设备圆屏/跑道屏/圆角方屏表壳遮罩 + 鼠标模拟触控 + 60 FPS 标题栏）
python tools/vela_cli.py sim examples/perf_demo --target band10pro
python tools/vela_cli.py sim examples/perf_demo --target watchs5
python tools/vela_cli.py sim examples/perf_demo --target band11

# 无头自动化截图测试（可模拟点击坐标）
python tools/vela_cli.py sim examples/hello_native --target band10pro --screenshot dist/out.bmp --frames 40 --click 168,304
```

### 2.2 真机 ARM 交叉编译 + ABI 安全校验
```powershell
python tools/vela_cli.py build examples/perf_demo --target band10pro
```
构建完成后会自动执行 `tools/verify_elf.py` 校验：
- 必须是 32 位小端 ARM ELF (`EM_ARM`)；
- `e_type` 必须符合目标固件 `modlib_load` 要求（`ET_DYN`）；
- `e_entry` 必须置位 Thumb 位（bit 0 = 1）；
- **`UndefSym` 必须为 0**（拦截任何意外引入的 `libc` / `libgcc` / `__aeabi_*` 符号）。

---

## 3. 必须遵守的 4 条真机安全铁律

1. **不要在 `module_initialize()` 中直接创建 LVGL 控件或安装 App**
   `insmod` 运行在 NSH Shell 线程，直接调用 UI / PackageManager API 会破坏 LVGL 线程状态导致重启。
   **正确做法**：在 `module_initialize()` 中用 `lv_timer_create(register_cb, 200, NULL)` 延迟到 LVGL 主循环线程执行，并在回调第一行调用 `lv_timer_delete()` 清理定时器。
2. **运行时赋值结构体内的函数指针**
   动态加载的 PIC `ET_DYN` 模块中，静态全局结构体初始化器里的函数指针可能不经过运行时重定位。请在 `register_cb` 中以代码语句给 `g_app.app_get_name`、`g_page.on_create` 等字段赋值。
3. **禁止隐式引入 `libc` 或软浮点 `__aeabi_*`**
   - 内存/字符串操作请使用 SDK 内联函数：`vela_memset`、`vela_memcpy`、`vela_strlen`、`vela_strcmp`、`vela_strncpy`、`vela_i32_to_str`。
   - 在 Cortex-M33 (`fpv5-sp-d16`) 设备上，优先使用 `float`（带 `f` 后缀常量如 `3.14f`），避免 `double` 触发 `__aeabi_dmul`/`__aeabi_dadd` 软浮点导入。
   - 在 Cortex-M55 (`fpv5-d16`，如 Watch S5) 上，单/双精度均为硬件指令。
4. **使用第三方安全 App ID 段**
   请使用 `VELA_USER_APP_ID_BASE` (`0xC0`) 及以上 ID（如 `0xC1`、`0xC2`），避免与系统内置应用（`0x01..0x5F`）冲突。

---

## 4. 适配新固件版本或新机型

1. 在 `tools/fw_fetch.py` 中添加新设备代号，运行 `python tools/fw_fetch.py <slug>` 极速抽取 `vela_ap.bin`；
2. 在 `tools/fw_analyzer.py` 的 `DEVICE_CATALOG` 中登记设备参数，运行 `python tools/fw_analyzer.py <slug>` 自动生成 `targets/<slug>/target.json`、`target.cmake` 和 `fw_<ver>/symbols.h`；
3. 如需补充更多 LVGL/MiWear 固件符号，可在 `CURATED_SYMBOLS` 中追加验证后的地址并重新运行 `fw_analyzer.py`。
