/*
 * hello_native -- Minimal interactive Xiaomi Vela Native APP SDK example.
 *
 * Compiles from the EXACT same source code to:
 *   1. ARM Cortex-M33 / M55 Thumb-2 ET_DYN ELF (`vela_cli.py build`)
 *   2. Native Windows Win32 LVGL 9.2 Simulator (`vela_cli.py sim`)
 */

#include <vela/vela_sdk.h>

#define APP_TAG      "com.vela.sdk.hello"
#define APP_TITLE    "Vela Hello"
#define HELLO_APP_ID (VELA_USER_APP_ID_BASE + 0x01u)

static int32_t g_tap_count = 0;
static lv_obj_t *g_count_label = NULL;
#ifdef VELA_HAS_LV_TIMER
static void *g_boot_timer = NULL;
#endif

static miwear_app_t g_app;
static miwear_page_t g_page;

static char *hello_get_name(void)
{
    return APP_TITLE;
}

#ifdef VELA_HAS_LVGL_UI
static void on_btn_clicked(lv_event_t *e)
{
    (void)e;
    g_tap_count++;

    if (g_count_label) {
        char buf[48];
#  ifdef VELA_HAS_SNPRINTF
        snprintf(buf, sizeof(buf), "Native Taps: %ld", (long)g_tap_count);
#  else
        vela_strncpy(buf, "Taps: ", sizeof(buf));
        vela_i32_to_str(g_tap_count, buf + 6, sizeof(buf) - 6);
#  endif
        lv_label_set_text(g_count_label, buf);
    }

#  ifdef VELA_HAS_SYSLOG
    syslog(LOG_WARN, "[%s] button clicked -> %ld\n", APP_TAG, (long)g_tap_count);
#  endif
}
#endif

static int hello_on_create(void *page, lv_obj_t *root, void *data)
{
    (void)page; (void)data;
    g_tap_count = 0;
    g_count_label = NULL;

#ifdef VELA_HAS_SYSLOG
    syslog(LOG_WARN, "[%s] page on_create (%dx%d)\n", APP_TAG, VELA_SCREEN_W, VELA_SCREEN_H);
#endif

#ifdef VELA_HAS_LVGL_UI
    lv_obj_t *bg = lv_obj_create(root, NULL);
    lv_obj_set_size(bg, VELA_SCREEN_W, VELA_SCREEN_H);
#  ifdef VELA_HAS_LV_STYLE
    lv_obj_set_style_bg_color(bg, lv_color_hex(0x0D1117), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(bg, LV_OPA_COVER, LV_PART_MAIN);
#  endif

    lv_obj_t *title = lv_label_create(bg);
    lv_label_set_text(title, "Vela Native SDK");
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 56);

    g_count_label = lv_label_create(bg);
    lv_label_set_text(g_count_label, "Native Taps: 0");
    lv_obj_align(g_count_label, LV_ALIGN_CENTER, 0, -24);

#  ifdef VELA_HAS_LV_BTN
    lv_obj_t *btn = lv_btn_create(bg);
    lv_obj_set_size(btn, 180, 64);
    lv_obj_align(btn, LV_ALIGN_CENTER, 0, 64);
#    ifdef VELA_HAS_LV_STYLE
    lv_obj_set_style_bg_color(btn, lv_color_hex(0xFF6900), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, LV_PART_MAIN);
#    endif
#    ifdef VELA_HAS_LV_EVENTS
    lv_obj_add_event_cb(btn, on_btn_clicked, LV_EVENT_CLICKED, NULL);
#    endif
    lv_obj_t *btn_lbl = lv_label_create(btn);
    lv_label_set_text(btn_lbl, "TAP ME");
    lv_obj_align(btn_lbl, LV_ALIGN_CENTER, 0, 0);
#  endif
#else
    (void)root;
#endif

    return 0;
}

static int hello_on_signal(void *page, lv_obj_t *root, void *data)
{
    (void)page; (void)root; (void)data;
    return 0;
}

static int hello_on_destroy(void *page, lv_obj_t *root, void *data)
{
    (void)page; (void)root; (void)data;
    g_count_label = NULL;
#ifdef VELA_HAS_SYSLOG
    syslog(LOG_WARN, "[%s] page on_destroy\n", APP_TAG);
#endif
    return 0;
}

static void register_app_ui_thread(lv_timer_t *timer)
{
    (void)timer;
#ifdef VELA_HAS_LV_TIMER
    if (g_boot_timer) {
        lv_timer_delete(g_boot_timer);
        g_boot_timer = NULL;
    }
#endif

#ifdef app_lookup
    if (app_lookup(HELLO_APP_ID) != 0) {
#  ifdef VELA_HAS_SYSLOG
        syslog(LOG_WARN, "[%s] app_id 0x%X already registered\n", APP_TAG, HELLO_APP_ID);
#  endif
        return;
    }
#endif

    vela_memset(&g_app, 0, sizeof(g_app));
    g_app.name   = APP_TAG;
    g_app.icon   = "/data/vela_app_icon.png";
    g_app.app_id = HELLO_APP_ID;
#if defined(VELA_APP_ABI_VERSION) && (VELA_APP_ABI_VERSION == 1)
    g_app.get_app_name = hello_get_name;
#else
    g_app.app_get_name = hello_get_name;
#endif

    vela_memset(&g_page, 0, sizeof(g_page));
    g_page.page_name  = "main";
    g_page.page_id    = 0;
    g_page.app_id     = HELLO_APP_ID;
    g_page.layer      = 1;
    g_page.on_signal  = hello_on_signal;
    g_page.on_create  = hello_on_create;
    g_page.on_destroy = hello_on_destroy;

#if defined(vela_pm_install) && defined(app_launcher_add)
    miwear_page_t *pages[] = { &g_page };
    int rc = vela_pm_install(&g_app, pages, 1);
    if (rc == 0) {
        int lrc = app_launcher_add(HELLO_APP_ID);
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

static int hello_module_init(void)
{
#ifdef VELA_HAS_SYSLOG
    syslog(LOG_WARN, "[%s] module loaded on %s fw_%s (%s)\n",
           APP_TAG, VELA_TARGET_NAME_STR, VELA_TARGET_FW_STR, VELA_TARGET_CHIP_STR);
#endif

#ifdef VELA_HAS_LV_TIMER
    g_boot_timer = lv_timer_create(register_app_ui_thread, 200, NULL);
#else
    register_app_ui_thread(NULL);
#endif
    return 0;
}

static void hello_module_exit(void)
{
#ifdef VELA_HAS_LV_TIMER
    if (g_boot_timer) {
        lv_timer_delete(g_boot_timer);
        g_boot_timer = NULL;
    }
#endif
#ifdef VELA_HAS_SYSLOG
    syslog(LOG_WARN, "[%s] module unloaded\n", APP_TAG);
#endif
}

VELA_DEFINE_MODULE(hello_module_init, hello_module_exit)
