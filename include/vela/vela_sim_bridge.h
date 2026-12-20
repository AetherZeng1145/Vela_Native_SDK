#ifndef VELA_SIM_BRIDGE_H
#define VELA_SIM_BRIDGE_H

/* Host PC Simulator bridge for Xiaomi Vela Native APP SDK.
 *
 * Activated automatically when compiling with `-DVELA_SIMULATOR=1`.
 * Lets the exact same Native App C source code compile & run natively on
 * Windows with real LVGL 9.2 rendering, touch input, and MiWear lifecycle hooks.
 */

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdarg.h>
#include <lvgl.h>

#ifndef VELA_TARGET_NAME_STR
#  define VELA_TARGET_NAME_STR "Vela Simulator"
#endif
#ifndef VELA_TARGET_FW_STR
#  define VELA_TARGET_FW_STR   "sim-lvgl9"
#endif
#ifndef VELA_TARGET_CHIP_STR
#  define VELA_TARGET_CHIP_STR "Host-x64"
#endif
#ifndef VELA_TARGET_HAS_INSMOD
#  define VELA_TARGET_HAS_INSMOD 1
#endif
#ifndef VELA_TARGET_HAS_DLOPEN
#  define VELA_TARGET_HAS_DLOPEN 1
#endif

/* Tell SDK headers that all core LVGL & MiWear APIs are available in Simulator */
#define VELA_ADDR_SYSLOG                          1u
#define VELA_ADDR_SNPRINTF                        1u
#define VELA_ADDR_LV_TIMER_CREATE                 1u
#define VELA_ADDR_LV_TIMER_DELETE                 1u
#define VELA_ADDR_LV_OBJ_CREATE                   1u
#define VELA_ADDR_LV_IMAGE_CREATE                 1u
#define VELA_ADDR_LV_LABEL_CREATE                 1u
#define VELA_ADDR_LV_BTN_CREATE                   1u
#define VELA_ADDR_LVX_BTN_CREATE                  1u
#define VELA_ADDR_LV_SLIDER_CREATE                1u
#define VELA_ADDR_LV_OBJ_SET_SIZE                 1u
#define VELA_ADDR_LV_OBJ_SET_WIDTH                1u
#define VELA_ADDR_LV_OBJ_ALIGN                    1u
#define VELA_ADDR_LV_OBJ_ALIGN_TO                 1u
#define VELA_ADDR_LV_OBJ_ADD_FLAG                 1u
#define VELA_ADDR_LV_OBJ_CLEAR_FLAG               1u
#define VELA_ADDR_LV_OBJ_ADD_EVENT_CB             1u
#define VELA_ADDR_LV_IMAGE_SET_SRC                1u
#define VELA_ADDR_LV_LABEL_SET_TEXT               1u
#define VELA_ADDR_LV_LABEL_SET_LONG_MODE          1u
#define VELA_ADDR_LVX_BTN_SET_TEXT_FMT            1u
#define VELA_ADDR_LVX_BTN_SET_STYLE_BG_COLOR      1u
#define VELA_ADDR_LV_OBJ_SET_STYLE_TEXT_ALIGN     1u
#define VELA_ADDR_LV_OBJ_SET_STYLE_BG_COLOR       1u
#define VELA_ADDR_LV_OBJ_SET_STYLE_BG_OPA         1u
#define VELA_ADDR_LV_OBJ_SET_STYLE_PAD_LEFT       1u
#define VELA_ADDR_LV_OBJ_SET_STYLE_PAD_RIGHT      1u
#define VELA_ADDR_LV_OBJ_SET_STYLE_PAD_TOP        1u
#define VELA_ADDR_LV_OBJ_SET_STYLE_PAD_BOTTOM     1u
#define VELA_ADDR_LV_OBJ_SET_STYLE_PAD_COLUMN     1u
#define VELA_ADDR_LVX_OBJ_SET_STYLE_TEXT          1u
#define VELA_ADDR_LV_EVENT_GET_USER_DATA          1u
#define VELA_ADDR_LV_EVENT_GET_PARAM              1u
#define VELA_ADDR_LV_OBJ_GET_EVENT_CODE           1u
#define VELA_ADDR_LV_OBJ_GET_TARGET               1u
#define VELA_ADDR_LVX_NOTIFICATION_INSERT_MESSAGE 1u
#define VELA_ADDR_APP_LAUNCHER_ADD                1u
#define VELA_ADDR_APP_LOOKUP                      1u
#define VELA_ADDR_PM_APP_INSTALL                  1u
#define VELA_ADDR_PM_APP_UNINSTALL                1u
#define VELA_ADDR_SCREEN_TURN_ON                  1u
#define VELA_ADDR_SCREEN_TURN_OFF                 1u
#define VELA_ADDR_SCREEN_SET_KEEPON               1u

/* Host simulator runtime functions (implemented in simulator/vela_sim_main.c) */
int vela_sim_syslog(int priority, const char *fmt, ...);
int vela_sim_pm_install(void *app, void *pages_arr, int count);
int vela_sim_pm_uninstall(void *app);
int vela_sim_app_launcher_add(uint16_t app_id);
int vela_sim_app_lookup(uint16_t app_id);
int vela_sim_notification_insert(const void *msg);
int vela_sim_screen_turn_on(const char *tag, int param);
const char *vela_sim_screen_turn_off(const char *tag);
const char *vela_sim_screen_set_keepon(const char *tag, int enable);
int vela_sim_poll_pinch(float *out_scale, float *out_drot, float *out_dtilt, int32_t *out_cx, int32_t *out_cy);
int vela_sim_poll_key(char *out_ch);

/* MiWear 2-argument compatibility shims over real LVGL 9 */
static inline lv_obj_t *vela_sim_obj_create(lv_obj_t *parent, void *data)
{
    (void)data;
    lv_obj_t *o = lv_obj_create(parent);
    lv_obj_set_style_border_width(o, 0, LV_PART_MAIN);
    lv_obj_set_style_radius(o, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(o, 0, LV_PART_MAIN);
    return o;
}

static inline lv_obj_t *vela_sim_image_create(lv_obj_t *parent, void *data)
{
    (void)data;
    return lv_image_create(parent);
}

static inline lv_obj_t *vela_sim_lvx_btn_create(lv_obj_t *parent)
{
    lv_obj_t *b = lv_button_create(parent);
    lv_obj_set_style_radius(b, LV_RADIUS_CIRCLE, LV_PART_MAIN);
    return b;
}

static inline void vela_sim_lvx_btn_set_style_bg_color(lv_obj_t *obj, lv_color_t c)
{
    lv_obj_set_style_bg_color(obj, c, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, LV_PART_MAIN);
}

static inline void vela_sim_lvx_btn_set_text_fmt(lv_obj_t *btn, const char *fmt, ...)
{
    char buf[128];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    lv_obj_t *lbl = lv_obj_get_child(btn, 0);
    if (!lbl) {
        lbl = lv_label_create(btn);
        lv_obj_center(lbl);
    }
    lv_label_set_text(lbl, buf);
}

static inline int vela_sim_lvx_obj_set_style_text(lv_obj_t *obj, lv_style_t *style, lv_opa_t opa, lv_style_selector_t sel)
{
    if (style) {
        lv_obj_add_style(obj, style, sel);
    }
    lv_obj_set_style_text_opa(obj, opa, sel);
    return 0;
}

lv_style_t *vela_sim_text_style(int level);

#define VELA_TEXT_STYLE_SMALL   vela_sim_text_style(1)
#define VELA_TEXT_STYLE_MEDIUM  vela_sim_text_style(2)
#define VELA_TEXT_STYLE_LARGE   vela_sim_text_style(3)

#endif /* VELA_SIM_BRIDGE_H */
