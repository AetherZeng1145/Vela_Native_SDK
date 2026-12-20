#ifndef VELA_LVGL_H
#define VELA_LVGL_H

#include "vela_types.h"
#include "vela_platform.h"

#if defined(VELA_SIMULATOR)

/* In PC simulator mode, real LVGL 9.2 headers are already included via vela_sim_bridge.h.
 * Only remap Xiaomi MiWear 2-argument constructors & lvx_* helpers. */
#  define lv_obj_create(parent, data)   vela_sim_obj_create((parent), (data))
#  define lv_image_create(parent, data) vela_sim_image_create((parent), (data))
#  ifndef lv_btn_create
#    define lv_btn_create(parent)       lv_button_create((parent))
#  endif
#  define lvx_btn_create(parent)        vela_sim_lvx_btn_create((parent))
#  define lvx_btn_set_text_fmt          vela_sim_lvx_btn_set_text_fmt
#  define lvx_btn_set_style_bg_color    vela_sim_lvx_btn_set_style_bg_color
#  define lvx_obj_set_style_text        vela_sim_lvx_obj_set_style_text
#  ifndef lv_obj_clear_flag
#    define lv_obj_clear_flag           lv_obj_remove_flag
#  endif

#else /* ARM Vela Firmware Bindings */

/* ============================================================================
 * LVGL 9.x Core Types & Enums (ABI-verified against Xiaomi Vela firmwares)
 * ============================================================================ */

typedef struct lv_obj       lv_obj_t;
typedef struct lv_event     lv_event_t;
typedef struct lv_event_dsc lv_event_dsc_t;
typedef struct lv_style     lv_style_t;
typedef struct _lv_timer_t  lv_timer_t;
typedef struct _lv_indev_t  lv_indev_t;

typedef int32_t  lv_coord_t;
typedef struct {
    int32_t x;
    int32_t y;
} lv_point_t;
typedef uint8_t  lv_opa_t;
typedef uint32_t lv_color_t;
typedef uint32_t lv_style_selector_t;
typedef uint8_t  lv_event_code_t;

typedef void (*lv_event_cb_t)(lv_event_t *e);
typedef void (*lv_timer_cb_t)(lv_timer_t *timer);

/* Color helpers (LVGL 9 packed 32-bit RGB / ARGB8888) */
static inline lv_color_t lv_color_hex(uint32_t c)
{
    return (lv_color_t)(0xFF000000u | (c & 0x00FFFFFFu));
}

static inline lv_color_t lv_color_make(uint8_t r, uint8_t g, uint8_t b)
{
    return (lv_color_t)(0xFF000000u | ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b);
}

/* Opacity constants */
enum {
    LV_OPA_TRANSP = 0,
    LV_OPA_10     = 25,
    LV_OPA_20     = 51,
    LV_OPA_30     = 76,
    LV_OPA_40     = 102,
    LV_OPA_50     = 127,
    LV_OPA_60     = 153,
    LV_OPA_70     = 178,
    LV_OPA_80     = 204,
    LV_OPA_90     = 229,
    LV_OPA_COVER  = 255,
};

/* Style parts & states */
enum {
    LV_PART_MAIN      = 0x000000u,
    LV_PART_SCROLLBAR = 0x010000u,
    LV_PART_INDICATOR = 0x020000u,
    LV_PART_KNOB      = 0x030000u,
    LV_PART_SELECTED  = 0x040000u,
    LV_PART_ITEMS     = 0x050000u,
};

enum {
    LV_STATE_DEFAULT  = 0x0000u,
    LV_STATE_CHECKED  = 0x0001u,
    LV_STATE_FOCUSED  = 0x0002u,
    LV_STATE_PRESSED  = 0x0020u,
    LV_STATE_DISABLED = 0x0080u,
};

/* Alignment enum (LVGL 9.x) */
typedef enum {
    LV_ALIGN_DEFAULT          = 0,
    LV_ALIGN_TOP_LEFT         = 1,
    LV_ALIGN_TOP_MID          = 2,
    LV_ALIGN_TOP_RIGHT        = 3,
    LV_ALIGN_BOTTOM_LEFT      = 4,
    LV_ALIGN_BOTTOM_MID       = 5,
    LV_ALIGN_BOTTOM_RIGHT     = 6,
    LV_ALIGN_LEFT_MID         = 7,
    LV_ALIGN_RIGHT_MID        = 8,
    LV_ALIGN_CENTER           = 9,
    LV_ALIGN_OUT_TOP_LEFT     = 16,
    LV_ALIGN_OUT_TOP_MID      = 17,
    LV_ALIGN_OUT_TOP_RIGHT    = 18,
    LV_ALIGN_OUT_BOTTOM_LEFT  = 19,
    LV_ALIGN_OUT_BOTTOM_MID   = 20,
    LV_ALIGN_OUT_BOTTOM_RIGHT = 21,
    LV_ALIGN_OUT_LEFT_TOP     = 22,
    LV_ALIGN_OUT_LEFT_MID     = 23,
    LV_ALIGN_OUT_LEFT_BOTTOM  = 24,
    LV_ALIGN_OUT_RIGHT_TOP    = 25,
    LV_ALIGN_OUT_RIGHT_MID    = 26,
    LV_ALIGN_OUT_RIGHT_BOTTOM = 27,
} lv_align_t;

/* Common LVGL 9 event codes */
enum {
    LV_EVENT_ALL              = 0,
    LV_EVENT_PRESSED          = 1,
    LV_EVENT_PRESSING         = 2,
    LV_EVENT_PRESS_LOST       = 3,
    LV_EVENT_SHORT_CLICKED    = 4,
    LV_EVENT_LONG_PRESSED     = 5,
    LV_EVENT_CLICKED          = 7,
    LV_EVENT_RELEASED         = 8,
    LV_EVENT_SCROLL_BEGIN     = 9,
    LV_EVENT_SCROLL_END       = 11,
    LV_EVENT_SCROLL           = 12,
    LV_EVENT_GESTURE          = 13,
    LV_EVENT_KEY              = 14,
    LV_EVENT_VALUE_CHANGED    = 28,
    LV_EVENT_DELETE           = 38,
};

/* Text alignment */
enum {
    LV_TEXT_ALIGN_AUTO   = 0,
    LV_TEXT_ALIGN_LEFT   = 1,
    LV_TEXT_ALIGN_CENTER = 2,
    LV_TEXT_ALIGN_RIGHT  = 3,
};

/* Label long modes */
enum {
    LV_LABEL_LONG_WRAP            = 0,
    LV_LABEL_LONG_DOT             = 1,
    LV_LABEL_LONG_SCROLL          = 2,
    LV_LABEL_LONG_SCROLL_CIRCULAR = 3,
    LV_LABEL_LONG_CLIP            = 4,
};

/* Object flags */
enum {
    LV_OBJ_FLAG_HIDDEN     = (1u << 0),
    LV_OBJ_FLAG_CLICKABLE  = (1u << 1),
    LV_OBJ_FLAG_CHECKABLE  = (1u << 3),
    LV_OBJ_FLAG_SCROLLABLE = (1u << 4),
};

/* LVGL 9 Image Descriptor (ABI-identical to simulator/lvgl lv_image_dsc_t) */
#define LV_IMAGE_HEADER_MAGIC   0x19u
#define LV_COLOR_FORMAT_RGB565  0x12u
#define LV_COLOR_FORMAT_ARGB8888 0x10u

typedef struct {
    uint32_t magic      : 8;
    uint32_t cf         : 8;
    uint32_t flags      : 16;
    uint32_t w          : 16;
    uint32_t h          : 16;
    uint32_t stride     : 16;
    uint32_t reserved_2 : 16;
} lv_image_header_t;

typedef struct {
    lv_image_header_t header;
    uint32_t          data_size;
    const uint8_t    *data;
    const void       *reserved;
} lv_image_dsc_t;

/* ============================================================================
 * Function Pointer Typedefs
 * ============================================================================ */

typedef lv_obj_t *(*lv_class_create_t)(lv_obj_t *parent);
typedef lv_obj_t *(*lv_obj_create_t)(lv_obj_t *parent, void *data);
typedef void     *(*lv_timer_create_t)(lv_timer_cb_t cb, uint32_t period_ms, void *user_data);
typedef void      (*lv_timer_delete_t)(void *timer);

typedef void (*lv_obj_set_size_t)(lv_obj_t *obj, lv_coord_t w, lv_coord_t h);
typedef void (*lv_obj_set_width_t)(lv_obj_t *obj, lv_coord_t w);
typedef void (*lv_obj_set_height_t)(lv_obj_t *obj, lv_coord_t h);
typedef void (*lv_obj_align_t)(lv_obj_t *obj, lv_align_t align, int32_t x_ofs, int32_t y_ofs);
typedef void (*lv_obj_align_to_t)(lv_obj_t *obj, const lv_obj_t *target, lv_align_t align, int32_t x_ofs, int32_t y_ofs);
typedef void (*lv_obj_add_flag_t)(lv_obj_t *obj, uint32_t flag);
typedef void (*lv_obj_clear_flag_t)(lv_obj_t *obj, uint32_t flag);
typedef void (*lv_obj_add_event_cb_t)(lv_obj_t *obj, lv_event_cb_t cb, lv_event_code_t filter, void *user_data);

typedef void (*lv_image_set_src_t)(lv_obj_t *obj, const void *src);
typedef void (*lv_label_set_text_t)(lv_obj_t *obj, const char *text);
typedef void (*lv_label_set_long_mode_t)(lv_obj_t *obj, uint8_t long_mode);
typedef void (*lvx_btn_set_text_fmt_t)(lv_obj_t *btn, const char *fmt, ...);
typedef void (*lvx_btn_set_style_bg_color_t)(lv_obj_t *obj, lv_color_t color);

typedef void (*lv_obj_set_local_style_prop_t)(lv_obj_t *obj, uint8_t prop, uint32_t value, lv_style_selector_t selector);
typedef void (*lv_obj_set_style_text_align_t)(lv_obj_t *obj, uint8_t value, uint32_t selector);
typedef void (*lv_obj_set_style_bg_color_t)(lv_obj_t *obj, lv_color_t color, lv_style_selector_t selector);
typedef void (*lv_obj_set_style_bg_opa_t)(lv_obj_t *obj, lv_opa_t opa, lv_style_selector_t selector);
typedef void (*lv_obj_set_style_text_color_t)(lv_obj_t *obj, lv_color_t color, lv_style_selector_t selector);
typedef void (*lv_obj_set_style_radius_t)(lv_obj_t *obj, lv_coord_t value, lv_style_selector_t selector);
typedef void (*lv_obj_set_style_pad_t)(lv_obj_t *obj, lv_coord_t value, lv_style_selector_t selector);
typedef int  (*lvx_obj_set_style_text_t)(lv_obj_t *obj, lv_style_t *style, lv_opa_t opa, lv_style_selector_t selector);

typedef void    *(*lv_event_get_user_data_t)(lv_event_t *e);
typedef void    *(*lv_event_get_param_t)(lv_event_t *e);
typedef uint8_t  (*lv_obj_get_event_code_t)(lv_event_t *e);
typedef lv_obj_t *(*lv_obj_get_target_t)(lv_event_t *e);
typedef void      (*lv_obj_invalidate_t)(const lv_obj_t *obj);
typedef lv_indev_t *(*lv_indev_active_t)(void);
typedef void      (*lv_indev_get_point_t)(const lv_indev_t *indev, lv_point_t *point);

/* ============================================================================
 * Active Target Firmware Bindings
 * ============================================================================ */

#ifdef VELA_ADDR_LV_TIMER_CREATE
#  define lv_timer_create               VELA_THUMB_FN(lv_timer_create_t, VELA_ADDR_LV_TIMER_CREATE)
#endif
#ifdef VELA_ADDR_LV_TIMER_DELETE
#  define lv_timer_delete               VELA_THUMB_FN(lv_timer_delete_t, VELA_ADDR_LV_TIMER_DELETE)
#endif
#ifdef VELA_ADDR_LV_OBJ_CREATE
#  define lv_obj_create                 VELA_THUMB_FN(lv_obj_create_t, VELA_ADDR_LV_OBJ_CREATE)
#endif
#ifdef VELA_ADDR_LV_IMAGE_CREATE
#  define lv_image_create               VELA_THUMB_FN(lv_obj_create_t, VELA_ADDR_LV_IMAGE_CREATE)
#endif
#ifdef VELA_ADDR_LV_LABEL_CREATE
#  define lv_label_create               VELA_THUMB_FN(lv_class_create_t, VELA_ADDR_LV_LABEL_CREATE)
#endif
#ifdef VELA_ADDR_LV_BTN_CREATE
#  define lv_btn_create                 VELA_THUMB_FN(lv_class_create_t, VELA_ADDR_LV_BTN_CREATE)
#endif
#ifdef VELA_ADDR_LVX_BTN_CREATE
#  define lvx_btn_create                VELA_THUMB_FN(lv_class_create_t, VELA_ADDR_LVX_BTN_CREATE)
#endif
#ifdef VELA_ADDR_LV_SLIDER_CREATE
#  define lv_slider_create              VELA_THUMB_FN(lv_class_create_t, VELA_ADDR_LV_SLIDER_CREATE)
#endif
#ifdef VELA_ADDR_LV_ARC_CREATE
#  define lv_arc_create                 VELA_THUMB_FN(lv_class_create_t, VELA_ADDR_LV_ARC_CREATE)
#endif
#ifdef VELA_ADDR_LV_BAR_CREATE
#  define lv_bar_create                 VELA_THUMB_FN(lv_class_create_t, VELA_ADDR_LV_BAR_CREATE)
#endif
#ifdef VELA_ADDR_LV_SWITCH_CREATE
#  define lv_switch_create              VELA_THUMB_FN(lv_class_create_t, VELA_ADDR_LV_SWITCH_CREATE)
#endif
#ifdef VELA_ADDR_LV_XCHART_CREATE
#  define lv_xchart_create              VELA_THUMB_FN(lv_class_create_t, VELA_ADDR_LV_XCHART_CREATE)
#endif
#ifdef VELA_ADDR_LV_OBJ_SET_LOCAL_STYLE_PROP
#  define lv_obj_set_local_style_prop   VELA_THUMB_FN(lv_obj_set_local_style_prop_t, VELA_ADDR_LV_OBJ_SET_LOCAL_STYLE_PROP)
#endif
#ifdef VELA_ADDR_LV_OBJ_SET_WIDTH
#  define lv_obj_set_width              VELA_THUMB_FN(lv_obj_set_width_t, VELA_ADDR_LV_OBJ_SET_WIDTH)
#endif
#ifdef VELA_ADDR_LV_OBJ_SET_HEIGHT
#  define lv_obj_set_height             VELA_THUMB_FN(lv_obj_set_height_t, VELA_ADDR_LV_OBJ_SET_HEIGHT)
#endif
#ifdef VELA_ADDR_LV_OBJ_SET_SIZE
#  define lv_obj_set_size               VELA_THUMB_FN(lv_obj_set_size_t, VELA_ADDR_LV_OBJ_SET_SIZE)
#elif defined(VELA_ADDR_LV_OBJ_SET_WIDTH) && defined(VELA_ADDR_LV_OBJ_SET_HEIGHT)
static inline void lv_obj_set_size(lv_obj_t *obj, lv_coord_t w, lv_coord_t h)
{
    lv_obj_set_width(obj, w);
    lv_obj_set_height(obj, h);
}
#endif
#ifdef VELA_ADDR_LV_OBJ_ALIGN
#  define lv_obj_align                  VELA_THUMB_FN(lv_obj_align_t, VELA_ADDR_LV_OBJ_ALIGN)
#elif defined(VELA_ADDR_LV_OBJ_SET_LOCAL_STYLE_PROP)
static inline void lv_obj_align(lv_obj_t *obj, lv_align_t align, int32_t x_ofs, int32_t y_ofs)
{
    /* LVGL 8/9 local style prop fallback: ALIGN=12/10, X=8/9, Y=9/10 */
    lv_obj_set_local_style_prop(obj, 12u, (uint32_t)align, 0u);
    lv_obj_set_local_style_prop(obj, 9u,  (uint32_t)x_ofs, 0u);
    lv_obj_set_local_style_prop(obj, 10u, (uint32_t)y_ofs, 0u);
}
#endif
#ifdef VELA_ADDR_LV_OBJ_ALIGN_TO
#  define lv_obj_align_to               VELA_THUMB_FN(lv_obj_align_to_t, VELA_ADDR_LV_OBJ_ALIGN_TO)
#endif
#ifdef VELA_ADDR_LV_OBJ_ADD_FLAG
#  define lv_obj_add_flag               VELA_THUMB_FN(lv_obj_add_flag_t, VELA_ADDR_LV_OBJ_ADD_FLAG)
#endif
#ifdef VELA_ADDR_LV_OBJ_CLEAR_FLAG
#  define lv_obj_clear_flag             VELA_THUMB_FN(lv_obj_clear_flag_t, VELA_ADDR_LV_OBJ_CLEAR_FLAG)
#endif
#ifdef VELA_ADDR_LV_OBJ_ADD_EVENT_CB
#  define lv_obj_add_event_cb           VELA_THUMB_FN(lv_obj_add_event_cb_t, VELA_ADDR_LV_OBJ_ADD_EVENT_CB)
#endif
#ifdef VELA_ADDR_LV_IMAGE_SET_SRC
#  define lv_image_set_src              VELA_THUMB_FN(lv_image_set_src_t, VELA_ADDR_LV_IMAGE_SET_SRC)
#endif
#ifdef VELA_ADDR_LV_LABEL_SET_TEXT
#  define lv_label_set_text             VELA_THUMB_FN(lv_label_set_text_t, VELA_ADDR_LV_LABEL_SET_TEXT)
#endif
#ifdef VELA_ADDR_LV_LABEL_SET_LONG_MODE
#  define lv_label_set_long_mode        VELA_THUMB_FN(lv_label_set_long_mode_t, VELA_ADDR_LV_LABEL_SET_LONG_MODE)
#endif
#ifdef VELA_ADDR_LVX_BTN_SET_TEXT_FMT
#  define lvx_btn_set_text_fmt          VELA_THUMB_FN(lvx_btn_set_text_fmt_t, VELA_ADDR_LVX_BTN_SET_TEXT_FMT)
#endif
#ifdef VELA_ADDR_LVX_BTN_SET_STYLE_BG_COLOR
#  define lvx_btn_set_style_bg_color    VELA_THUMB_FN(lvx_btn_set_style_bg_color_t, VELA_ADDR_LVX_BTN_SET_STYLE_BG_COLOR)
#endif
#ifdef VELA_ADDR_LV_OBJ_SET_STYLE_TEXT_ALIGN
#  define lv_obj_set_style_text_align   VELA_THUMB_FN(lv_obj_set_style_text_align_t, VELA_ADDR_LV_OBJ_SET_STYLE_TEXT_ALIGN)
#elif defined(VELA_ADDR_LV_OBJ_SET_LOCAL_STYLE_PROP)
static inline void lv_obj_set_style_text_align(lv_obj_t *obj, uint8_t value, uint32_t selector)
{
    lv_obj_set_local_style_prop(obj, 0x5Eu, (uint32_t)value, selector);
}
#endif
#ifdef VELA_ADDR_LV_OBJ_SET_STYLE_BG_COLOR
#  define lv_obj_set_style_bg_color     VELA_THUMB_FN(lv_obj_set_style_bg_color_t, VELA_ADDR_LV_OBJ_SET_STYLE_BG_COLOR)
#elif defined(VELA_ADDR_LV_OBJ_SET_LOCAL_STYLE_PROP)
static inline void lv_obj_set_style_bg_color(lv_obj_t *obj, lv_color_t color, lv_style_selector_t selector)
{
    lv_obj_set_local_style_prop(obj, 0x1Cu, (uint32_t)(color & 0x00FFFFFFu), selector);
}
#endif
#ifdef VELA_ADDR_LV_OBJ_SET_STYLE_BG_OPA
#  define lv_obj_set_style_bg_opa       VELA_THUMB_FN(lv_obj_set_style_bg_opa_t, VELA_ADDR_LV_OBJ_SET_STYLE_BG_OPA)
#elif defined(VELA_ADDR_LV_OBJ_SET_LOCAL_STYLE_PROP)
static inline void lv_obj_set_style_bg_opa(lv_obj_t *obj, lv_opa_t opa, lv_style_selector_t selector)
{
    lv_obj_set_local_style_prop(obj, 0x1Du, (uint32_t)opa, selector);
}
#endif
#ifdef VELA_ADDR_LV_OBJ_SET_STYLE_TEXT_COLOR
#  define lv_obj_set_style_text_color   VELA_THUMB_FN(lv_obj_set_style_text_color_t, VELA_ADDR_LV_OBJ_SET_STYLE_TEXT_COLOR)
#elif defined(VELA_ADDR_LV_OBJ_SET_LOCAL_STYLE_PROP)
static inline void lv_obj_set_style_text_color(lv_obj_t *obj, lv_color_t color, lv_style_selector_t selector)
{
    lv_obj_set_local_style_prop(obj, 0x58u, (uint32_t)(color & 0x00FFFFFFu), selector);
}
#endif
#ifdef VELA_ADDR_LV_OBJ_SET_STYLE_RADIUS
#  define lv_obj_set_style_radius       VELA_THUMB_FN(lv_obj_set_style_radius_t, VELA_ADDR_LV_OBJ_SET_STYLE_RADIUS)
#elif defined(VELA_ADDR_LV_OBJ_SET_LOCAL_STYLE_PROP)
static inline void lv_obj_set_style_radius(lv_obj_t *obj, lv_coord_t value, lv_style_selector_t selector)
{
    lv_obj_set_local_style_prop(obj, 0x0Cu, (uint32_t)value, selector);
}
#endif
#ifdef VELA_ADDR_LV_OBJ_SET_STYLE_PAD_LEFT
#  define lv_obj_set_style_pad_left     VELA_THUMB_FN(lv_obj_set_style_pad_t, VELA_ADDR_LV_OBJ_SET_STYLE_PAD_LEFT)
#endif
#ifdef VELA_ADDR_LV_OBJ_SET_STYLE_PAD_RIGHT
#  define lv_obj_set_style_pad_right    VELA_THUMB_FN(lv_obj_set_style_pad_t, VELA_ADDR_LV_OBJ_SET_STYLE_PAD_RIGHT)
#endif
#ifdef VELA_ADDR_LV_OBJ_SET_STYLE_PAD_TOP
#  define lv_obj_set_style_pad_top      VELA_THUMB_FN(lv_obj_set_style_pad_t, VELA_ADDR_LV_OBJ_SET_STYLE_PAD_TOP)
#endif
#ifdef VELA_ADDR_LV_OBJ_SET_STYLE_PAD_BOTTOM
#  define lv_obj_set_style_pad_bottom   VELA_THUMB_FN(lv_obj_set_style_pad_t, VELA_ADDR_LV_OBJ_SET_STYLE_PAD_BOTTOM)
#endif
#ifdef VELA_ADDR_LV_OBJ_SET_STYLE_PAD_COLUMN
#  define lv_obj_set_style_pad_column   VELA_THUMB_FN(lv_obj_set_style_pad_t, VELA_ADDR_LV_OBJ_SET_STYLE_PAD_COLUMN)
#endif
#ifdef VELA_ADDR_LVX_OBJ_SET_STYLE_TEXT
#  define lvx_obj_set_style_text        VELA_THUMB_FN(lvx_obj_set_style_text_t, VELA_ADDR_LVX_OBJ_SET_STYLE_TEXT)
#endif
#ifdef VELA_ADDR_LV_EVENT_GET_USER_DATA
#  define lv_event_get_user_data        VELA_THUMB_FN(lv_event_get_user_data_t, VELA_ADDR_LV_EVENT_GET_USER_DATA)
#endif
#ifdef VELA_ADDR_LV_EVENT_GET_PARAM
#  define lv_event_get_param            VELA_THUMB_FN(lv_event_get_param_t, VELA_ADDR_LV_EVENT_GET_PARAM)
#endif
#ifdef VELA_ADDR_LV_OBJ_GET_EVENT_CODE
#  define lv_event_get_code             VELA_THUMB_FN(lv_obj_get_event_code_t, VELA_ADDR_LV_OBJ_GET_EVENT_CODE)
#endif
#ifdef VELA_ADDR_LV_OBJ_GET_TARGET
#  define lv_event_get_target           VELA_THUMB_FN(lv_obj_get_target_t, VELA_ADDR_LV_OBJ_GET_TARGET)
#endif
#ifdef VELA_ADDR_LV_OBJ_INVALIDATE
#  define lv_obj_invalidate             VELA_THUMB_FN(lv_obj_invalidate_t, VELA_ADDR_LV_OBJ_INVALIDATE)
#endif
#ifdef VELA_ADDR_LV_INDEV_ACTIVE
#  define lv_indev_active               VELA_THUMB_FN(lv_indev_active_t, VELA_ADDR_LV_INDEV_ACTIVE)
#endif
#ifdef VELA_ADDR_LV_INDEV_GET_POINT
#  define lv_indev_get_point            VELA_THUMB_FN(lv_indev_get_point_t, VELA_ADDR_LV_INDEV_GET_POINT)
#endif

/* Built-in firmware font styles (available on targets that bind them) */
#ifdef VELA_ADDR_LB_TEXT_STYLE_1
#  define VELA_TEXT_STYLE_SMALL         VELA_DATA_PTR(lv_style_t *, VELA_ADDR_LB_TEXT_STYLE_1)
#endif
#ifdef VELA_ADDR_LB_TEXT_STYLE_2
#  define VELA_TEXT_STYLE_MEDIUM        VELA_DATA_PTR(lv_style_t *, VELA_ADDR_LB_TEXT_STYLE_2)
#endif
#ifdef VELA_ADDR_LB_TEXT_STYLE_3
#  define VELA_TEXT_STYLE_LARGE         VELA_DATA_PTR(lv_style_t *, VELA_ADDR_LB_TEXT_STYLE_3)
#endif

#endif /* !VELA_SIMULATOR */

#endif /* VELA_LVGL_H */
