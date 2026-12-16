/*
 * perf_demo -- High-performance Native C + Hardware FPU + LVGL 9 Showcase App.
 *
 * Compiles from the EXACT same source code to:
 *   1. ARM Cortex-M33 / M55 Thumb-2 ET_DYN ELF (`vela_cli.py build`)
 *   2. Native Windows Win32 LVGL 9.2 Simulator (`vela_cli.py sim`)
 */

#include <vela/vela_sdk.h>

#define APP_TAG      "com.vela.sdk.perfdemo"
#define APP_TITLE    "Native Perf"
#define PERF_APP_ID  (VELA_USER_APP_ID_BASE + 0x02u)

#define BAR_COUNT    7

static miwear_app_t  g_app;
static miwear_page_t g_page;

#ifdef VELA_HAS_LV_TIMER
static void     *g_boot_timer = NULL;
static void     *g_anim_timer = NULL;
#endif

#ifdef VELA_HAS_LVGL_UI
static lv_obj_t *g_title_lbl  = NULL;
static lv_obj_t *g_stat_lbl   = NULL;
static lv_obj_t *g_btn_mode   = NULL;
static lv_obj_t *g_btn_lbl    = NULL;
static lv_obj_t *g_bars[BAR_COUNT];

static uint32_t  g_frame_cnt  = 0;
static uint32_t  g_kflops_acc = 0;
static float     g_phase      = 0.0f;
static float     g_speed      = 0.14f;
static bool      g_paused     = false;
#endif

static char *perf_get_name(void)
{
    return APP_TITLE;
}

static float fast_sinf(float x)
{
    const float PI     = 3.14159265f;
    const float TWO_PI = 6.28318530f;
    while (x >  PI) x -= TWO_PI;
    while (x < -PI) x += TWO_PI;
    float x2 = x * x;
    return x * (1.0f - x2 * (0.16666667f - x2 * (0.00833333f - x2 * 0.00019841f)));
}

#ifdef VELA_HAS_LVGL_UI
static void update_status_text(void)
{
    if (!g_stat_lbl) return;
    char buf[64];
#  ifdef VELA_HAS_SNPRINTF
    snprintf(buf, sizeof(buf), "Frame #%lu | %lu kFPU",
             (unsigned long)g_frame_cnt, (unsigned long)g_kflops_acc);
#  else
    vela_strncpy(buf, "Frame #", sizeof(buf));
    vela_i32_to_str((int32_t)g_frame_cnt, buf + 7, sizeof(buf) - 7);
#  endif
    lv_label_set_text(g_stat_lbl, buf);
}

static void on_anim_tick(lv_timer_t *t)
{
    (void)t;
    if (g_paused) return;

    g_frame_cnt++;
    g_phase += g_speed;
    if (g_phase > 628.3f) g_phase -= 628.3f;

    float acc = 0.0f;
    for (int k = 0; k < 256; k++) {
        acc += fast_sinf(g_phase + (float)k * 0.03f);
    }
    if (acc > -1e9f) {
        g_kflops_acc += 2u;
    }

    int max_h = (VELA_SCREEN_H >= 460) ? 110 : 80;
    int bar_w = (VELA_SCREEN_W >= 320) ? 22 : 14;
    for (int i = 0; i < BAR_COUNT; i++) {
        if (!g_bars[i]) continue;
        float s = 0.5f + 0.5f * fast_sinf(g_phase + (float)i * 0.65f);
        int h = 18 + (int)(s * (float)max_h);
        lv_obj_set_size(g_bars[i], bar_w, h);
    }

    if ((g_frame_cnt & 3u) == 0u) {
        update_status_text();
    }
}

static void on_toggle_click(lv_event_t *e)
{
    (void)e;
    g_paused = !g_paused;
    if (g_btn_lbl) {
        lv_label_set_text(g_btn_lbl, g_paused ? "RESUME" : "PAUSE");
    }
#  ifdef VELA_HAS_SYSLOG
    syslog(LOG_WARN, "[%s] %s at frame %lu\n",
           APP_TAG, g_paused ? "paused" : "resumed", (unsigned long)g_frame_cnt);
#  endif
}

static void on_boost_click(lv_event_t *e)
{
    (void)e;
    g_speed = (g_speed < 0.25f) ? 0.34f : 0.14f;
#  ifdef VELA_HAS_SYSLOG
    syslog(LOG_WARN, "[%s] boost toggled -> frame %lu\n", APP_TAG, (unsigned long)g_frame_cnt);
#  endif
#  ifdef VELA_HAS_NOTIFY
    static char n_title[] = "Native Perf";
    static char n_src[]   = "Vela SDK";
    static char n_body[]  = "60Hz FPU speed toggled!";
    static char n_icon[]  = "/data/vela_app_icon.png";
    static vela_notification_msg_t msg;
    vela_memset(&msg, 0, sizeof(msg));
    msg.message_id      = UINT64_C(0x56454C41);
    msg.title           = n_title;
    msg.source          = n_src;
    msg.body            = n_body;
    msg.small_icon_path = n_icon;
    msg.large_icon_path = n_icon;
    msg.start_reminder  = 1u;
    lvx_notification_insert_message(&msg);
#  endif
}
#endif

static int perf_on_create(void *page, lv_obj_t *root, void *data)
{
    (void)page; (void)data;

#ifdef VELA_HAS_LVGL_UI
    g_frame_cnt  = 0;
    g_kflops_acc = 0;
    g_paused     = false;

    lv_obj_t *bg = lv_obj_create(root, NULL);
    lv_obj_set_size(bg, VELA_SCREEN_W, VELA_SCREEN_H);
#  ifdef VELA_HAS_LV_STYLE
    lv_obj_set_style_bg_color(bg, lv_color_hex(0x0B0F17), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(bg, LV_OPA_COVER, LV_PART_MAIN);
#  endif

    g_title_lbl = lv_label_create(bg);
    lv_label_set_text(g_title_lbl, (VELA_SCREEN_W >= 280) ? "VELA NATIVE 60Hz" : "VELA 60Hz");
    lv_obj_align(g_title_lbl, LV_ALIGN_TOP_MID, 0, (VELA_SCREEN_H >= 460) ? 72 : 42);

    g_stat_lbl = lv_label_create(bg);
    lv_label_set_text(g_stat_lbl, "Frame #0 | 0 kFPU");
    lv_obj_align(g_stat_lbl, LV_ALIGN_TOP_MID, 0, (VELA_SCREEN_H >= 460) ? 108 : 74);

    int bar_w   = (VELA_SCREEN_W >= 320) ? 22 : 14;
    int bar_gap = (VELA_SCREEN_W >= 320) ? 10 : 6;
    int total_w = BAR_COUNT * bar_w + (BAR_COUNT - 1) * bar_gap;
    int x0      = -(total_w / 2) + (bar_w / 2);

    static const uint32_t palette[BAR_COUNT] = {
        0xFF6900u, 0xFF8C1Au, 0xFFB000u, 0x38D39Fu, 0x22B8CFu, 0x4C6EF5u, 0x9775FAu
    };

    for (int i = 0; i < BAR_COUNT; i++) {
        lv_obj_t *bar = lv_obj_create(bg, NULL);
        lv_obj_set_size(bar, bar_w, 40);
        lv_obj_align(bar, LV_ALIGN_CENTER, x0 + i * (bar_w + bar_gap), -6);
#  ifdef VELA_HAS_LV_STYLE
        lv_obj_set_style_bg_color(bar, lv_color_hex(palette[i]), LV_PART_MAIN);
        lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, LV_PART_MAIN);
#  endif
        g_bars[i] = bar;
    }

#  ifdef VELA_HAS_LV_BTN
    int btn_w = (VELA_SCREEN_W >= 320) ? 116 : 82;
    int btn_y = (VELA_SCREEN_H >= 460) ? -80 : -48;

    g_btn_mode = lv_btn_create(bg);
    lv_obj_set_size(g_btn_mode, btn_w, 50);
    lv_obj_align(g_btn_mode, LV_ALIGN_BOTTOM_MID, -(btn_w / 2 + 8), btn_y);
#    ifdef VELA_HAS_LV_STYLE
    lv_obj_set_style_bg_color(g_btn_mode, lv_color_hex(0xFF6900), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(g_btn_mode, LV_OPA_COVER, LV_PART_MAIN);
#    endif
#    ifdef VELA_HAS_LV_EVENTS
    lv_obj_add_event_cb(g_btn_mode, on_toggle_click, LV_EVENT_CLICKED, NULL);
#    endif
    g_btn_lbl = lv_label_create(g_btn_mode);
    lv_label_set_text(g_btn_lbl, "PAUSE");
    lv_obj_align(g_btn_lbl, LV_ALIGN_CENTER, 0, 0);

    lv_obj_t *btn_boost = lv_btn_create(bg);
    lv_obj_set_size(btn_boost, btn_w, 50);
    lv_obj_align(btn_boost, LV_ALIGN_BOTTOM_MID, (btn_w / 2 + 8), btn_y);
#    ifdef VELA_HAS_LV_STYLE
    lv_obj_set_style_bg_color(btn_boost, lv_color_hex(0x238636), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(btn_boost, LV_OPA_COVER, LV_PART_MAIN);
#    endif
#    ifdef VELA_HAS_LV_EVENTS
    lv_obj_add_event_cb(btn_boost, on_boost_click, LV_EVENT_CLICKED, NULL);
#    endif
    lv_obj_t *b2_lbl = lv_label_create(btn_boost);
    lv_label_set_text(b2_lbl, "BOOST");
    lv_obj_align(b2_lbl, LV_ALIGN_CENTER, 0, 0);
#  endif

#  ifdef VELA_HAS_LV_TIMER
    g_anim_timer = lv_timer_create(on_anim_tick, 16, NULL);
#  endif
#else
    (void)root;
#endif
    return 0;
}

static int perf_on_signal(void *page, lv_obj_t *root, void *data)
{
    (void)page; (void)root; (void)data;
    return 0;
}

static int perf_on_destroy(void *page, lv_obj_t *root, void *data)
{
    (void)page; (void)root; (void)data;
#ifdef VELA_HAS_LV_TIMER
    if (g_anim_timer) {
        lv_timer_delete(g_anim_timer);
        g_anim_timer = NULL;
    }
#endif
    return 0;
}

static void register_on_ui_thread(lv_timer_t *t)
{
    (void)t;
#ifdef VELA_HAS_LV_TIMER
    if (g_boot_timer) {
        lv_timer_delete(g_boot_timer);
        g_boot_timer = NULL;
    }
#endif

#ifdef app_lookup
    if (app_lookup(PERF_APP_ID) != 0) {
#  ifdef VELA_HAS_SYSLOG
        syslog(LOG_WARN, "[%s] app_id 0x%X already registered\n", APP_TAG, PERF_APP_ID);
#  endif
        return;
    }
#endif

    vela_memset(&g_app, 0, sizeof(g_app));
    g_app.name   = APP_TAG;
    g_app.icon   = "/data/vela_app_icon.png";
    g_app.app_id = PERF_APP_ID;
#if defined(VELA_APP_ABI_VERSION) && (VELA_APP_ABI_VERSION == 1)
    g_app.get_app_name = perf_get_name;
#else
    g_app.app_get_name = perf_get_name;
#endif

    vela_memset(&g_page, 0, sizeof(g_page));
    g_page.page_name  = "main";
    g_page.page_id    = 0;
    g_page.app_id     = PERF_APP_ID;
    g_page.layer      = 1;
    g_page.on_signal  = perf_on_signal;
    g_page.on_create  = perf_on_create;
    g_page.on_destroy = perf_on_destroy;

#if defined(vela_pm_install) && defined(app_launcher_add)
    miwear_page_t *pages[] = { &g_page };
    int rc = vela_pm_install(&g_app, pages, 1);
    if (rc == 0) {
        int lrc = app_launcher_add(PERF_APP_ID);
#  ifdef VELA_HAS_SYSLOG
        syslog(LOG_WARN, "[%s] installed & added to launcher (rc=%d, lrc=%d)\n", APP_TAG, rc, lrc);
#  endif
    } else {
#  ifdef VELA_HAS_SYSLOG
        syslog(LOG_ERR, "[%s] pm install failed: %d\n", APP_TAG, rc);
#  endif
    }
#endif
}

static int perf_module_init(void)
{
#ifdef VELA_HAS_SYSLOG
    syslog(LOG_WARN, "[%s] loaded on %s (%s)\n", APP_TAG, VELA_TARGET_NAME_STR, VELA_TARGET_FW_STR);
#endif
#ifdef VELA_HAS_LV_TIMER
    g_boot_timer = lv_timer_create(register_on_ui_thread, 150, NULL);
#else
    register_on_ui_thread(NULL);
#endif
    return 0;
}

static void perf_module_exit(void)
{
#ifdef VELA_HAS_LV_TIMER
    if (g_anim_timer) { lv_timer_delete(g_anim_timer); g_anim_timer = NULL; }
    if (g_boot_timer) { lv_timer_delete(g_boot_timer); g_boot_timer = NULL; }
#endif
#ifdef VELA_HAS_SYSLOG
    syslog(LOG_WARN, "[%s] unloaded\n", APP_TAG);
#endif
}

VELA_DEFINE_MODULE(perf_module_init, perf_module_exit)
