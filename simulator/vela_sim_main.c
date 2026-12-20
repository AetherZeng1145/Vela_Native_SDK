/*
 * vela_sim_main.c -- Native Windows (Win32 GDI) LVGL 9.2 Simulator Backend
 * for Xiaomi Vela Native APP SDK.
 *
 * Features:
 *   - Compiles the exact same Native App C source code unmodified (-DVELA_SIMULATOR=1)
 *   - Pure Win32 GDI (CreateDIBSection + BitBlt) — zero external SDL2 DLLs required
 *   - Realistic wearable bezel & screen mask (circle / pill / rounded rect)
 *   - Mouse-as-touch input, live syslog console, FPS title bar HUD
 *   - Simulated MiWear PackageManager + Launcher + Notification toast banner
 *   - Automated `--screenshot <path.bmp> [--frames N] [--click X,Y]` mode for CI/testing
 */

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <math.h>

#include <vela/vela_sdk.h>

/* App module entry points (defined by the user's Native App TU) */
extern int module_initialize(void);
extern void module_uninitialize(void);

#ifndef VELA_SIM_BEZEL_PAD
#  define VELA_SIM_BEZEL_PAD 28
#endif

#ifndef VELA_SCREEN_SHAPE_STR
#  define VELA_SCREEN_SHAPE_STR "rect"
#endif

/* ============================================================================
 * Simulated Wearable Framebuffer & Win32 State
 * ============================================================================ */

static const int g_scr_w = VELA_SCREEN_W;
static const int g_scr_h = VELA_SCREEN_H;
static const int g_win_w = VELA_SCREEN_W + VELA_SIM_BEZEL_PAD * 2;
static const int g_win_h = VELA_SCREEN_H + VELA_SIM_BEZEL_PAD * 2;

static uint32_t *g_lv_fb   = NULL; /* ARGB8888 rendered by LVGL (g_scr_w * g_scr_h) */
static uint32_t *g_win_fb  = NULL; /* DIBSection pixels with bezel + mask (g_win_w * g_win_h) */
static uint8_t  *g_mask    = NULL; /* 0=outside, 1=screen, 2=bezel rim */

static HWND      g_hwnd    = NULL;
static HDC       g_mem_dc  = NULL;
static HBITMAP   g_dib     = NULL;
static volatile bool g_running = true;

/* Dynamically loaded Win32 GUI functions (avoid static USER32/GDI32 import so
 * headless `--screenshot` mode runs cleanly even in non-interactive CI/SSH sessions!) */
typedef ATOM     (WINAPI *pfn_RegisterClassA)(const WNDCLASSA *);
typedef HWND     (WINAPI *pfn_CreateWindowExA)(DWORD, LPCSTR, LPCSTR, DWORD, int, int, int, int, HWND, HMENU, HINSTANCE, LPVOID);
typedef BOOL     (WINAPI *pfn_AdjustWindowRect)(LPRECT, DWORD, BOOL);
typedef BOOL     (WINAPI *pfn_ShowWindow)(HWND, int);
typedef BOOL     (WINAPI *pfn_UpdateWindow)(HWND);
typedef HDC      (WINAPI *pfn_GetDC)(HWND);
typedef int      (WINAPI *pfn_ReleaseDC)(HWND, HDC);
typedef HDC      (WINAPI *pfn_BeginPaint)(HWND, LPPAINTSTRUCT);
typedef BOOL     (WINAPI *pfn_EndPaint)(HWND, const PAINTSTRUCT *);
typedef BOOL     (WINAPI *pfn_InvalidateRect)(HWND, const RECT *, BOOL);
typedef BOOL     (WINAPI *pfn_PeekMessageA)(LPMSG, HWND, UINT, UINT, UINT);
typedef BOOL     (WINAPI *pfn_TranslateMessage)(const MSG *);
typedef LRESULT  (WINAPI *pfn_DispatchMessageA)(const MSG *);
typedef LRESULT  (WINAPI *pfn_DefWindowProcA)(HWND, UINT, WPARAM, LPARAM);
typedef BOOL     (WINAPI *pfn_DestroyWindow)(HWND);
typedef VOID     (WINAPI *pfn_PostQuitMessage)(int);
typedef HWND     (WINAPI *pfn_SetCapture)(HWND);
typedef BOOL     (WINAPI *pfn_ReleaseCapture)(void);
typedef HCURSOR  (WINAPI *pfn_LoadCursorA)(HINSTANCE, LPCSTR);
typedef BOOL     (WINAPI *pfn_SetWindowTextA)(HWND, LPCSTR);

typedef HDC      (WINAPI *pfn_CreateCompatibleDC)(HDC);
typedef HBITMAP  (WINAPI *pfn_CreateDIBSection)(HDC, const BITMAPINFO *, UINT, VOID **, HANDLE, DWORD);
typedef HGDIOBJ  (WINAPI *pfn_SelectObject)(HDC, HGDIOBJ);
typedef BOOL     (WINAPI *pfn_BitBlt)(HDC, int, int, int, int, HDC, int, int, DWORD);
typedef BOOL     (WINAPI *pfn_DeleteObject)(HGDIOBJ);
typedef BOOL     (WINAPI *pfn_DeleteDC)(HDC);

static struct {
    pfn_RegisterClassA     RegisterClassA;
    pfn_CreateWindowExA    CreateWindowExA;
    pfn_AdjustWindowRect   AdjustWindowRect;
    pfn_ShowWindow         ShowWindow;
    pfn_UpdateWindow       UpdateWindow;
    pfn_GetDC              GetDC;
    pfn_ReleaseDC          ReleaseDC;
    pfn_BeginPaint         BeginPaint;
    pfn_EndPaint           EndPaint;
    pfn_InvalidateRect     InvalidateRect;
    pfn_PeekMessageA       PeekMessageA;
    pfn_TranslateMessage   TranslateMessage;
    pfn_DispatchMessageA   DispatchMessageA;
    pfn_DefWindowProcA     DefWindowProcA;
    pfn_DestroyWindow      DestroyWindow;
    pfn_PostQuitMessage    PostQuitMessage;
    pfn_SetCapture         SetCapture;
    pfn_ReleaseCapture     ReleaseCapture;
    pfn_LoadCursorA        LoadCursorA;
    pfn_SetWindowTextA     SetWindowTextA;
    pfn_CreateCompatibleDC CreateCompatibleDC;
    pfn_CreateDIBSection   CreateDIBSection;
    pfn_SelectObject       SelectObject;
    pfn_BitBlt             BitBlt;
    pfn_DeleteObject       DeleteObject;
    pfn_DeleteDC           DeleteDC;
} g_win;

static bool load_win32_gui(void)
{
    HMODULE u32 = LoadLibraryA("user32.dll");
    HMODULE g32 = LoadLibraryA("gdi32.dll");
    if (!u32 || !g32) return false;
#define LOAD_SYM(mod, name) g_win.name = (pfn_##name)(void *)GetProcAddress((mod), #name)
    LOAD_SYM(u32, RegisterClassA);
    LOAD_SYM(u32, CreateWindowExA);
    LOAD_SYM(u32, AdjustWindowRect);
    LOAD_SYM(u32, ShowWindow);
    LOAD_SYM(u32, UpdateWindow);
    LOAD_SYM(u32, GetDC);
    LOAD_SYM(u32, ReleaseDC);
    LOAD_SYM(u32, BeginPaint);
    LOAD_SYM(u32, EndPaint);
    LOAD_SYM(u32, InvalidateRect);
    LOAD_SYM(u32, PeekMessageA);
    LOAD_SYM(u32, TranslateMessage);
    LOAD_SYM(u32, DispatchMessageA);
    LOAD_SYM(u32, DefWindowProcA);
    LOAD_SYM(u32, DestroyWindow);
    LOAD_SYM(u32, PostQuitMessage);
    LOAD_SYM(u32, SetCapture);
    LOAD_SYM(u32, ReleaseCapture);
    LOAD_SYM(u32, LoadCursorA);
    LOAD_SYM(u32, SetWindowTextA);
    LOAD_SYM(g32, CreateCompatibleDC);
    LOAD_SYM(g32, CreateDIBSection);
    LOAD_SYM(g32, SelectObject);
    LOAD_SYM(g32, BitBlt);
    LOAD_SYM(g32, DeleteObject);
    LOAD_SYM(g32, DeleteDC);
#undef LOAD_SYM
    return g_win.CreateWindowExA && g_win.CreateDIBSection && g_win.BitBlt;
}

/* Touch, two-finger pinch/rotate/tilt & IME keyboard input state */
static int32_t   g_touch_x = 0;
static int32_t   g_touch_y = 0;
static bool      g_touch_pressed = false;
static int       g_pinch_mode = 0; /* 0=none, 1=pinch+rotate, 2=2-finger 3D pitch tilt */
static float     g_pinch_last_dist = 0.0f;
static float     g_pinch_last_ang  = 0.0f;
static int32_t   g_pinch_last_y    = 0;
static float     g_pinch_pending_scale = 1.0f;
static float     g_pinch_pending_drot  = 0.0f;
static float     g_pinch_pending_dtilt = 0.0f;
static int32_t   g_pinch_cx = 0;
static int32_t   g_pinch_cy = 0;

static char      g_key_ring[32];
static int       g_key_head = 0;
static int       g_key_tail = 0;

static void sim_push_key(char ch)
{
    int next = (g_key_head + 1) & 31;
    if (next != g_key_tail) {
        g_key_ring[g_key_head] = ch;
        g_key_head = next;
    }
}

int vela_sim_poll_key(char *out_ch)
{
    if (g_key_head == g_key_tail) return 0;
    if (out_ch) *out_ch = g_key_ring[g_key_tail];
    g_key_tail = (g_key_tail + 1) & 31;
    return 1;
}

int vela_sim_poll_pinch(float *out_scale, float *out_drot, float *out_dtilt, int32_t *out_cx, int32_t *out_cy)
{
    bool has_s = (g_pinch_pending_scale < 0.999f || g_pinch_pending_scale > 1.001f);
    bool has_r = (fabsf(g_pinch_pending_drot) > 0.0005f);
    bool has_t = (fabsf(g_pinch_pending_dtilt) > 0.0005f);
    if (!has_s && !has_r && !has_t) return 0;
    if (out_scale) *out_scale = g_pinch_pending_scale;
    if (out_drot)  *out_drot  = g_pinch_pending_drot;
    if (out_dtilt) *out_dtilt = g_pinch_pending_dtilt;
    if (out_cx)    *out_cx    = g_pinch_cx;
    if (out_cy)    *out_cy    = g_pinch_cy;
    g_pinch_pending_scale = 1.0f;
    g_pinch_pending_drot  = 0.0f;
    g_pinch_pending_dtilt = 0.0f;
    return 1;
}

/* Built-in MiWear text styles */
static lv_style_t g_style_small;
static lv_style_t g_style_medium;
static lv_style_t g_style_large;
static bool       g_styles_init = false;

/* Virtual MiWear PackageManager state */
typedef struct {
    miwear_app_t  *app;
    miwear_page_t *main_page;
    uint16_t       app_id;
    bool           in_launcher;
    bool           launched;
} sim_app_entry_t;

static sim_app_entry_t g_sim_apps[8];
static int             g_sim_app_count = 0;
static lv_obj_t       *g_app_root = NULL;

/* ============================================================================
 * Screen Shape Mask Generator (circle / pill / rounded-rect)
 * ============================================================================ */

static void build_device_mask(void)
{
    g_mask = (uint8_t *)calloc((size_t)g_win_w * (size_t)g_win_h, 1);
    float cx = g_win_w * 0.5f;
    float cy = g_win_h * 0.5f;
    float hw = g_scr_w * 0.5f;
    float hh = g_scr_h * 0.5f;

    float corner_r = 44.0f; /* default rounded-rect watch/band */
    if (strcmp(VELA_SCREEN_SHAPE_STR, "circle") == 0) {
        corner_r = (hw < hh ? hw : hh);
    } else if (strcmp(VELA_SCREEN_SHAPE_STR, "pill") == 0) {
        corner_r = (hw < hh ? hw : hh);
    }

    float bx = hw - corner_r;
    float by = hh - corner_r;
    if (bx < 0.0f) bx = 0.0f;
    if (by < 0.0f) by = 0.0f;

    for (int y = 0; y < g_win_h; y++) {
        for (int x = 0; x < g_win_w; x++) {
            float dx = fabsf((x + 0.5f) - cx) - bx;
            float dy = fabsf((y + 0.5f) - cy) - by;
            float ox = dx > 0.0f ? dx : 0.0f;
            float oy = dy > 0.0f ? dy : 0.0f;
            float dist = sqrtf(ox * ox + oy * oy) - corner_r;

            uint8_t m = 0;
            if (dist <= 0.0f) {
                m = 1; /* active screen pixel */
            } else if (dist <= 3.0f) {
                m = 2; /* subtle metallic bezel rim */
            } else if (dist <= 16.0f) {
                m = 3; /* watch casing body */
            }
            g_mask[y * g_win_w + x] = m;
        }
    }
}

static void composite_to_window_fb(void)
{
    if (!g_win_fb || !g_lv_fb || !g_mask) return;

    for (int y = 0; y < g_win_h; y++) {
        uint32_t *dst = g_win_fb + (size_t)y * g_win_w;
        const uint8_t *mrow = g_mask + (size_t)y * g_win_w;
        int sy = y - VELA_SIM_BEZEL_PAD;

        for (int x = 0; x < g_win_w; x++) {
            uint8_t m = mrow[x];
            if (m == 1) {
                int sx = x - VELA_SIM_BEZEL_PAD;
                if (sx >= 0 && sx < g_scr_w && sy >= 0 && sy < g_scr_h) {
                    dst[x] = g_lv_fb[(size_t)sy * g_scr_w + sx];
                } else {
                    dst[x] = 0xFF000000u;
                }
            } else if (m == 2) {
                dst[x] = 0xFF3A4250u; /* bezel rim */
            } else if (m == 3) {
                dst[x] = 0xFF1A1E24u; /* watch casing */
            } else {
                dst[x] = 0xFF0B0D11u; /* outer backdrop */
            }
        }
    }
}

/* Save composited 32-bit BGRA framebuffer to a standard Windows BMP file */
static bool save_bmp(const char *path)
{
    composite_to_window_fb();
    FILE *fp = fopen(path, "wb");
    if (!fp) return false;

    uint32_t img_size = (uint32_t)(g_win_w * g_win_h * 4);
    uint32_t file_size = 54 + img_size;
    uint8_t hdr[54];
    memset(hdr, 0, sizeof(hdr));
    hdr[0] = 'B'; hdr[1] = 'M';
    memcpy(hdr + 2, &file_size, 4);
    uint32_t pix_off = 54;
    memcpy(hdr + 10, &pix_off, 4);
    uint32_t dib_sz = 40;
    memcpy(hdr + 14, &dib_sz, 4);
    int32_t w = g_win_w;
    int32_t h = -g_win_h; /* top-down DIB */
    memcpy(hdr + 18, &w, 4);
    memcpy(hdr + 22, &h, 4);
    uint16_t planes = 1, bpp = 32;
    memcpy(hdr + 26, &planes, 2);
    memcpy(hdr + 28, &bpp, 2);
    memcpy(hdr + 34, &img_size, 4);

    fwrite(hdr, 1, sizeof(hdr), fp);
    fwrite(g_win_fb, 1, img_size, fp);
    fclose(fp);
    return true;
}

/* ============================================================================
 * LVGL 9 Display & Pointer Input Callbacks
 * ============================================================================ */

static void sim_flush_cb(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map)
{
    const uint32_t *src = (const uint32_t *)px_map;
    for (int32_t y = area->y1; y <= area->y2; y++) {
        uint32_t *dst = g_lv_fb + (size_t)y * g_scr_w + area->x1;
        size_t w = (size_t)(area->x2 - area->x1 + 1);
        memcpy(dst, src, w * sizeof(uint32_t));
        src += w;
    }
    lv_display_flush_ready(disp);
}

static void sim_indev_read_cb(lv_indev_t *indev, lv_indev_data_t *data)
{
    (void)indev;
    data->point.x = g_touch_x;
    data->point.y = g_touch_y;
    data->state   = g_touch_pressed ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

/* ============================================================================
 * Win32 Window Procedure
 * ============================================================================ */

static void update_touch_from_lparam(LPARAM lParam)
{
    int x = GET_X_LPARAM(lParam) - VELA_SIM_BEZEL_PAD;
    int y = GET_Y_LPARAM(lParam) - VELA_SIM_BEZEL_PAD;
    if (x < 0) x = 0;
    if (x >= g_scr_w) x = g_scr_w - 1;
    if (y < 0) y = 0;
    if (y >= g_scr_h) y = g_scr_h - 1;
    g_touch_x = x;
    g_touch_y = y;
}

static LRESULT CALLBACK sim_wnd_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
        case WM_LBUTTONDOWN:
            g_win.SetCapture(hwnd);
            update_touch_from_lparam(lParam);
            if ((wParam & MK_CONTROL) != 0) {
                /* Ctrl + Left-drag: 2-finger simultaneous Pinch + 360° Twist Rotate */
                float dx = (float)(g_touch_x - g_scr_w / 2);
                float dy = (float)(g_touch_y - g_scr_h / 2);
                g_pinch_last_dist = sqrtf(dx * dx + dy * dy);
                if (g_pinch_last_dist < 12.0f) g_pinch_last_dist = 12.0f;
                g_pinch_last_ang = atan2f(dy, dx);
                g_pinch_mode = 1;
            } else if ((wParam & MK_SHIFT) != 0) {
                /* Shift + Left-drag: 2-finger vertical 3D pitch tilt */
                g_pinch_last_y = g_touch_y;
                g_pinch_mode = 2;
            } else {
                g_touch_pressed = true;
            }
            return 0;
        case WM_RBUTTONDOWN: {
            /* Right-drag: 2-finger simultaneous Pinch + 360° Rotate (Shift+Right = 3D pitch tilt) */
            g_win.SetCapture(hwnd);
            update_touch_from_lparam(lParam);
            if ((wParam & MK_SHIFT) != 0) {
                g_pinch_last_y = g_touch_y;
                g_pinch_mode = 2;
            } else {
                float dx = (float)(g_touch_x - g_scr_w / 2);
                float dy = (float)(g_touch_y - g_scr_h / 2);
                g_pinch_last_dist = sqrtf(dx * dx + dy * dy);
                if (g_pinch_last_dist < 12.0f) g_pinch_last_dist = 12.0f;
                g_pinch_last_ang = atan2f(dy, dx);
                g_pinch_mode = 1;
            }
            return 0;
        }
        case WM_MOUSEMOVE:
            if (g_pinch_mode == 1) {
                update_touch_from_lparam(lParam);
                float dx = (float)(g_touch_x - g_scr_w / 2);
                float dy = (float)(g_touch_y - g_scr_h / 2);
                float dist = sqrtf(dx * dx + dy * dy);
                if (dist < 12.0f) dist = 12.0f;
                float ang = atan2f(dy, dx);
                float ratio = dist / g_pinch_last_dist;
                float dang = ang - g_pinch_last_ang;
                if (dang > 3.1415926f)  dang -= 6.2831853f;
                if (dang < -3.1415926f) dang += 6.2831853f;
                if (ratio > 0.5f && ratio < 2.0f) {
                    g_pinch_pending_scale *= ratio;
                    g_pinch_pending_drot  += dang;
                    g_pinch_cx = g_scr_w / 2;
                    g_pinch_cy = g_scr_h / 2;
                }
                g_pinch_last_dist = dist;
                g_pinch_last_ang  = ang;
            } else if (g_pinch_mode == 2) {
                update_touch_from_lparam(lParam);
                int dy = g_touch_y - g_pinch_last_y;
                g_pinch_pending_dtilt -= (float)dy / 140.0f;
                g_pinch_last_y = g_touch_y;
            } else if (g_touch_pressed) {
                update_touch_from_lparam(lParam);
            }
            return 0;
        case WM_LBUTTONUP:
            update_touch_from_lparam(lParam);
            g_touch_pressed = false;
            g_pinch_mode = 0;
            g_win.ReleaseCapture();
            return 0;
        case WM_RBUTTONUP:
            g_pinch_mode = 0;
            g_win.ReleaseCapture();
            return 0;
        case WM_MOUSEWHEEL: {
            int delta = GET_WHEEL_DELTA_WPARAM(wParam);
            float factor = (delta > 0) ? 1.15f : (1.0f / 1.15f);
            g_pinch_pending_scale *= factor;
            g_pinch_cx = g_scr_w / 2;
            g_pinch_cy = g_scr_h / 2;
            return 0;
        }
        case WM_CHAR: {
            unsigned int ch = (unsigned int)wParam;
            if ((ch >= 32 && ch <= 126) || ch == 8 || ch == 13 || ch == 27) {
                sim_push_key((char)ch);
            }
            return 0;
        }
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = g_win.BeginPaint(hwnd, &ps);
            if (g_mem_dc) {
                g_win.BitBlt(hdc, 0, 0, g_win_w, g_win_h, g_mem_dc, 0, 0, SRCCOPY);
            }
            g_win.EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_CLOSE:
            g_running = false;
            g_win.DestroyWindow(hwnd);
            return 0;
        case WM_DESTROY:
            g_running = false;
            g_win.PostQuitMessage(0);
            return 0;
        default:
            return g_win.DefWindowProcA(hwnd, msg, wParam, lParam);
    }
}

/* ============================================================================
 * Simulated MiWear / NuttX / Screen / Notification Bridge APIs
 * ============================================================================ */

lv_style_t *vela_sim_text_style(int level)
{
    if (!g_styles_init) {
        lv_style_init(&g_style_small);
        lv_style_set_text_font(&g_style_small, &lv_font_montserrat_16);
        lv_style_set_text_color(&g_style_small, lv_color_hex(0xE6EDF3));

        lv_style_init(&g_style_medium);
        lv_style_set_text_font(&g_style_medium, &lv_font_montserrat_24);
        lv_style_set_text_color(&g_style_medium, lv_color_hex(0xFFFFFF));

        lv_style_init(&g_style_large);
        lv_style_set_text_font(&g_style_large, &lv_font_montserrat_32);
        lv_style_set_text_color(&g_style_large, lv_color_hex(0xFFFFFF));
        g_styles_init = true;
    }
    if (level <= 1) return &g_style_small;
    if (level == 2) return &g_style_medium;
    return &g_style_large;
}

int vela_sim_syslog(int priority, const char *fmt, ...)
{
    static const char *lvl[] = {"EMERG", "ALERT", "CRIT", "ERR", "WARN", "NOTICE", "INFO", "DBG"};
    const char *tag = (priority >= 0 && priority <= 7) ? lvl[priority] : "LOG";
    fprintf(stdout, "[VELA:%s] ", tag);
    va_list ap;
    va_start(ap, fmt);
    int n = vfprintf(stdout, fmt, ap);
    va_end(ap);
    size_t flen = strlen(fmt);
    if (flen == 0 || fmt[flen - 1] != '\n') {
        fputc('\n', stdout);
    }
    fflush(stdout);
    return n;
}

static void launch_app_entry(sim_app_entry_t *e)
{
    if (!e || e->launched || !e->main_page || !e->main_page->on_create) return;
    e->launched = true;
    vela_sim_syslog(VELA_LOG_INFO, "[sim_pm] Launching Native App 0x%X (%s)",
                    e->app_id, (e->app && e->app->name) ? e->app->name : "unknown");
    e->main_page->root_object = g_app_root;
    e->main_page->on_create(e->main_page, g_app_root, NULL);
}

int vela_sim_pm_install(void *app_ptr, void *pages_arr, int count)
{
    miwear_app_t *app = (miwear_app_t *)app_ptr;
    miwear_page_t **pages = (miwear_page_t **)pages_arr;
    if (!app || !pages || count <= 0) return -1;
    if (g_sim_app_count >= 8) return -2;

    sim_app_entry_t *e = &g_sim_apps[g_sim_app_count++];
    e->app         = app;
    e->main_page   = pages[0];
    e->app_id      = app->app_id;
    e->in_launcher = false;
    e->launched    = false;

    vela_sim_syslog(VELA_LOG_INFO, "[sim_pm] Installed app '%s' (id=0x%X, pages=%d)",
                    app->name ? app->name : "?", app->app_id, count);
    return 0;
}

int vela_sim_pm_uninstall(void *app_ptr)
{
    miwear_app_t *app = (miwear_app_t *)app_ptr;
    if (!app) return -1;
    for (int i = 0; i < g_sim_app_count; i++) {
        if (g_sim_apps[i].app == app) {
            if (g_sim_apps[i].main_page && g_sim_apps[i].main_page->on_destroy) {
                g_sim_apps[i].main_page->on_destroy(g_sim_apps[i].main_page, g_app_root, NULL);
            }
            g_sim_apps[i].launched = false;
            return 0;
        }
    }
    return -1;
}

int vela_sim_app_launcher_add(uint16_t app_id)
{
    for (int i = 0; i < g_sim_app_count; i++) {
        if (g_sim_apps[i].app_id == app_id) {
            g_sim_apps[i].in_launcher = true;
            launch_app_entry(&g_sim_apps[i]);
            return 0;
        }
    }
    return -1;
}

int vela_sim_app_lookup(uint16_t app_id)
{
    for (int i = 0; i < g_sim_app_count; i++) {
        if (g_sim_apps[i].app_id == app_id) return 1;
    }
    return 0;
}

static void toast_dismiss_cb(lv_timer_t *t)
{
    lv_obj_t *toast = (lv_obj_t *)lv_timer_get_user_data(t);
    if (toast) lv_obj_delete(toast);
    lv_timer_delete(t);
}

int vela_sim_notification_insert(const void *msg_ptr)
{
    const vela_notification_msg_t *m = (const vela_notification_msg_t *)msg_ptr;
    if (!m) return -1;
    vela_sim_syslog(VELA_LOG_INFO, "[sim_notify] %s | %s",
                    m->title ? m->title : "", m->body ? m->body : "");

    bool is_circle = (strcmp(VELA_SCREEN_SHAPE_STR, "circle") == 0);
    int toast_w = is_circle ? (g_scr_w - 156) : (g_scr_w - 36);
    int toast_y = is_circle ? 38 : 14;

    lv_obj_t *toast = lv_obj_create(lv_layer_top(), NULL);
    lv_obj_set_size(toast, toast_w, 60);
    lv_obj_align(toast, LV_ALIGN_TOP_MID, 0, toast_y);
    lv_obj_set_style_bg_color(toast, lv_color_hex(0x1C222B), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(toast, LV_OPA_90, LV_PART_MAIN);
    lv_obj_set_style_radius(toast, 16, LV_PART_MAIN);
    lv_obj_set_style_border_color(toast, lv_color_hex(0xFF6900), LV_PART_MAIN);
    lv_obj_set_style_border_width(toast, 2, LV_PART_MAIN);

    lv_obj_t *lbl = lv_label_create(toast);
    char txt[128];
    snprintf(txt, sizeof(txt), "%s\n%s", m->title ? m->title : "Notice", m->body ? m->body : "");
    lv_label_set_text(lbl, txt);
    lv_obj_set_style_text_font(lbl, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_align(lbl, LV_ALIGN_CENTER, 0, 0);

    lv_timer_create(toast_dismiss_cb, 2500, toast);
    return 0;
}

int vela_sim_screen_turn_on(const char *tag, int param)
{
    vela_sim_syslog(VELA_LOG_INFO, "[sim_screen] turn_on(%s, %d)", tag ? tag : "", param);
    return 0;
}

const char *vela_sim_screen_turn_off(const char *tag)
{
    vela_sim_syslog(VELA_LOG_INFO, "[sim_screen] turn_off(%s)", tag ? tag : "");
    return tag;
}

const char *vela_sim_screen_set_keepon(const char *tag, int enable)
{
    vela_sim_syslog(VELA_LOG_INFO, "[sim_screen] set_keepon(%s, %d)", tag ? tag : "", enable);
    return tag;
}

/* ============================================================================
 * Main Entry Point
 * ============================================================================ */

int main(int argc, char **argv)
{
    const char *screenshot_path = NULL;
    const char *sim_type_str = NULL;
    float sim_rot_deg = 0.0f;
    int max_frames = 0;
    int click_xs[8], click_ys[8];
    int click_count = 0;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--screenshot") == 0 && i + 1 < argc) {
            screenshot_path = argv[++i];
            if (max_frames == 0) max_frames = 35;
        } else if (strcmp(argv[i], "--frames") == 0 && i + 1 < argc) {
            max_frames = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--type") == 0 && i + 1 < argc) {
            sim_type_str = argv[++i];
        } else if (strcmp(argv[i], "--rotate") == 0 && i + 1 < argc) {
            sim_rot_deg = (float)atof(argv[++i]);
        } else if (strcmp(argv[i], "--click") == 0 && i + 1 < argc) {
            const char *p = argv[++i];
            while (*p && click_count < 8) {
                int cx = 0, cy = 0;
                if (sscanf(p, "%d,%d", &cx, &cy) == 2) {
                    click_xs[click_count] = cx;
                    click_ys[click_count] = cy;
                    click_count++;
                }
                const char *sep = strchr(p, ';');
                if (!sep) break;
                p = sep + 1;
            }
        }
    }

    bool headless = (screenshot_path != NULL);

    /* Allocate LVGL framebuffer and bezel mask */
    g_lv_fb = (uint32_t *)calloc((size_t)g_scr_w * (size_t)g_scr_h, sizeof(uint32_t));
    build_device_mask();

    if (!headless) {
        if (!load_win32_gui()) {
            vela_sim_syslog(VELA_LOG_ERR, "Failed to load user32.dll/gdi32.dll (run in interactive desktop or use --screenshot)");
            return 1;
        }
        HINSTANCE hInst = GetModuleHandleA(NULL);
        WNDCLASSA wc;
        memset(&wc, 0, sizeof(wc));
        wc.lpfnWndProc   = sim_wnd_proc;
        wc.hInstance     = hInst;
        wc.hCursor       = g_win.LoadCursorA(NULL, IDC_ARROW);
        wc.lpszClassName = "VelaNativeSimWindow";
        g_win.RegisterClassA(&wc);

        RECT rc = {0, 0, g_win_w, g_win_h};
        DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
        g_win.AdjustWindowRect(&rc, style, FALSE);

        char title[160];
        snprintf(title, sizeof(title), "Vela Native Simulator | %s (%dx%d %s)",
                 VELA_TARGET_NAME_STR, g_scr_w, g_scr_h, VELA_SCREEN_SHAPE_STR);

        g_hwnd = g_win.CreateWindowExA(
            0, wc.lpszClassName, title, style,
            CW_USEDEFAULT, CW_USEDEFAULT,
            rc.right - rc.left, rc.bottom - rc.top,
            NULL, NULL, hInst, NULL
        );

        HDC hdc = g_win.GetDC(g_hwnd);
        g_mem_dc = g_win.CreateCompatibleDC(hdc);
        BITMAPINFO bmi;
        memset(&bmi, 0, sizeof(bmi));
        bmi.bmiHeader.biSize        = sizeof(BITMAPINFOHEADER);
        bmi.bmiHeader.biWidth       = g_win_w;
        bmi.bmiHeader.biHeight      = -g_win_h; /* top-down */
        bmi.bmiHeader.biPlanes      = 1;
        bmi.bmiHeader.biBitCount    = 32;
        bmi.bmiHeader.biCompression = BI_RGB;
        g_dib = g_win.CreateDIBSection(g_mem_dc, &bmi, DIB_RGB_COLORS, (void **)&g_win_fb, NULL, 0);
        g_win.SelectObject(g_mem_dc, g_dib);
        g_win.ReleaseDC(g_hwnd, hdc);

        g_win.ShowWindow(g_hwnd, SW_SHOW);
        g_win.UpdateWindow(g_hwnd);
    } else {
        g_win_fb = (uint32_t *)calloc((size_t)g_win_w * (size_t)g_win_h, sizeof(uint32_t));
    }

    /* Initialize LVGL 9.2 */
    lv_init();
    lv_display_t *disp = lv_display_create(g_scr_w, g_scr_h);
    size_t draw_buf_bytes = (size_t)g_scr_w * (size_t)g_scr_h * 4u;
    void *draw_buf = malloc(draw_buf_bytes);
    lv_display_set_buffers(disp, draw_buf, NULL, (uint32_t)draw_buf_bytes, LV_DISPLAY_RENDER_MODE_FULL);
    lv_display_set_flush_cb(disp, sim_flush_cb);

    lv_indev_t *indev = lv_indev_create();
    lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(indev, sim_indev_read_cb);

    /* Root container simulating MiWear screen */
    g_app_root = lv_screen_active();
    lv_obj_set_style_bg_color(g_app_root, lv_color_hex(0x000000), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(g_app_root, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_remove_flag(g_app_root, LV_OBJ_FLAG_SCROLLABLE);

    /* Boot the user's Native App module! */
    vela_sim_syslog(VELA_LOG_INFO, "=== Booting Vela Native Simulator (%s %dx%d %s) ===",
                    VELA_TARGET_NAME_STR, g_scr_w, g_scr_h, VELA_SCREEN_SHAPE_STR);
    module_initialize();

    DWORD last_tick = GetTickCount();
    DWORD fps_tick = last_tick;
    int fps_frames = 0;
    int total_frames = 0;

    while (g_running) {
        if (!headless) {
            MSG msg;
            while (g_win.PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
                if (msg.message == WM_QUIT) {
                    g_running = false;
                }
                g_win.TranslateMessage(&msg);
                g_win.DispatchMessageA(&msg);
            }
            if (!g_running) break;
        }

        if (headless) {
            /* Deterministic 16ms tick step for fast headless verification */
            lv_tick_inc(16);
            for (int ci = 0; ci < click_count; ci++) {
                int start_f = 22 + ci * 18;
                if (total_frames == start_f) {
                    g_touch_x = click_xs[ci];
                    g_touch_y = click_ys[ci];
                    g_touch_pressed = true;
                } else if (total_frames == start_f + 2) {
                    g_touch_pressed = false;
                }
            }
            if (sim_type_str && total_frames == 22 + click_count * 18) {
                for (const char *tp = sim_type_str; *tp; tp++) sim_push_key(*tp);
            }
            if (sim_rot_deg != 0.0f && total_frames == 26) {
                g_pinch_pending_drot += sim_rot_deg * 0.01745329f;
            }
        } else {
            DWORD now = GetTickCount();
            uint32_t dt = (uint32_t)(now - last_tick);
            if (dt > 0) {
                lv_tick_inc(dt);
                last_tick = now;
            }
        }

        lv_timer_handler();
        total_frames++;
        fps_frames++;

        if (!headless) {
            composite_to_window_fb();
            g_win.InvalidateRect(g_hwnd, NULL, FALSE);

            DWORD now = GetTickCount();
            if (now - fps_tick >= 500) {
                float fps = (fps_frames * 1000.0f) / (float)(now - fps_tick);
                char title[192];
                snprintf(title, sizeof(title), "Vela Native Simulator | %s (%dx%d %s) | %.0f FPS",
                         VELA_TARGET_NAME_STR, g_scr_w, g_scr_h, VELA_SCREEN_SHAPE_STR, fps);
                g_win.SetWindowTextA(g_hwnd, title);
                fps_frames = 0;
                fps_tick = now;
            }
            Sleep(10);
        } else if (max_frames > 0 && total_frames >= max_frames) {
            break;
        }
    }

    if (screenshot_path) {
        if (save_bmp(screenshot_path)) {
            vela_sim_syslog(VELA_LOG_INFO, "Saved simulator screenshot -> %s (%dx%d, %d frames)",
                            screenshot_path, g_win_w, g_win_h, total_frames);
        } else {
            vela_sim_syslog(VELA_LOG_ERR, "Failed to save screenshot -> %s", screenshot_path);
        }
    }

    /* Cleanly tear down pages and unload module */
    for (int i = 0; i < g_sim_app_count; i++) {
        if (g_sim_apps[i].launched && g_sim_apps[i].main_page && g_sim_apps[i].main_page->on_destroy) {
            g_sim_apps[i].main_page->on_destroy(g_sim_apps[i].main_page, g_app_root, NULL);
        }
    }
    module_uninitialize();

    free(draw_buf);
    free(g_lv_fb);
    free(g_mask);
    if (headless) {
        free(g_win_fb);
    } else {
        if (g_dib) g_win.DeleteObject(g_dib);
        if (g_mem_dc) g_win.DeleteDC(g_mem_dc);
    }
    return 0;
}
