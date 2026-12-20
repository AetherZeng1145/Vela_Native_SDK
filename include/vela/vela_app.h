#ifndef VELA_APP_H
#define VELA_APP_H

#include "vela_types.h"
#include "vela_platform.h"
#include "vela_lvgl.h"

/* ============================================================================
 * MiWear Native Application & Page ABI
 *   v1: 0x2C / 0x70 (Vela 2 / early Vela 3)
 *   v2: 0x40 / 0x74 (Vela 3: Band 10 Pro, REDMI Watch 5/6, Band 9 Pro, Band 10)
 *   v3: 0x50 / 0x78 (Vela 4: Band 11)
 *   v5: 0x54 / 0xA8 (Vela 4.103+: Band 10 Pro OS4)
 * ============================================================================ */

typedef int (*miwear_page_cb_t)(void *page, lv_obj_t *root, void *data);

typedef struct miwear_app_v1_s {
    int       proto_app;
    int       field_4;
    char     *name;
    char     *icon;
    uint16_t  app_id;
    uint16_t  field_12;
    char    *(*get_app_name)(void);
    int      (*is_background_supported)(void);
    int       field_1C;
    int       field_20;
    int      (*on_app_signal)(void);
    int       field_28;
} miwear_app_v1_t;
#if !defined(VELA_SIMULATOR)
_Static_assert(sizeof(miwear_app_v1_t) == 0x2C, "miwear_app_v1_t must be 0x2C bytes");
#endif

typedef struct miwear_page_v1_s {
    void      *parent_descriptor;
    uint8_t    _pad_4[0x0C];
    char      *page_name;
    uint16_t   page_id;
    uint16_t   app_id;
    uint16_t   flags;
    uint8_t    _pad_1a[0x02];
    int32_t    scheduler_deadline;
    int32_t    scheduler_priority;
    uint8_t    lifecycle_state;
    uint8_t    layer;
    uint8_t    page_kind;
    uint8_t    _pad_27[0x01];
    void      *activity_context;
    lv_obj_t  *root_object;
    void      *on_signal;
    void      *runtime_default_56;
    uint8_t    _pad_38[0x04];
    void      *registry_prev;
    void      *registry_next;
    void      *runtime_parent;
    miwear_page_cb_t on_create;
    miwear_page_cb_t on_resume;
    miwear_page_cb_t on_newdata;
    miwear_page_cb_t on_start;
    miwear_page_cb_t on_pause;
    miwear_page_cb_t on_stop;
    miwear_page_cb_t on_destroy;
    void      *on_back;
    void      *on_keyevent;
    void      *get_scroll_obj;
} miwear_page_v1_t;
#if !defined(VELA_SIMULATOR)
_Static_assert(sizeof(miwear_page_v1_t) == 0x70, "miwear_page_v1_t must be 0x70 bytes");
#endif

typedef struct miwear_app_v2_s {
    int       proto_app;
    int       field_4;
    char     *name;
    char     *icon;
    uint16_t  app_id;
    uint16_t  flags;
    int       field_14;
    int       field_18;
    char    *(*app_get_name)(void);
    int      (*on_uninstall)(void);
    int       field_24;
    int       field_28;
    int       field_2C;
    int       field_30;
    int       field_34;
    int      (*on_signal)(void);
    int       field_3C;
} miwear_app_v2_t;
#if !defined(VELA_SIMULATOR)
_Static_assert(sizeof(miwear_app_v2_t) == 0x40, "miwear_app_v2_t must be 0x40 bytes");
#endif

typedef struct miwear_page_v2_s {
    void      *parent_descriptor;
    uint8_t    _pad_4[0x0C];
    char      *page_name;
    uint16_t   page_id;
    uint16_t   app_id;
    uint16_t   flags;
    uint8_t    _pad_1a[0x02];
    int32_t    scheduler_deadline;
    int32_t    scheduler_priority;
    uint32_t   async_destroy_state;
    uint8_t    lifecycle_state;
    uint8_t    layer;
    uint8_t    page_kind;
    uint8_t    _pad_2b[0x01];
    void      *activity_context;
    lv_obj_t  *root_object;
    void      *on_signal;
    void      *runtime_default_56;
    uint8_t    _pad_3c[0x04];
    void      *registry_prev;
    void      *registry_next;
    void      *runtime_parent;
    miwear_page_cb_t on_create;
    miwear_page_cb_t on_resume;
    miwear_page_cb_t on_newdata;
    miwear_page_cb_t on_start;
    miwear_page_cb_t on_pause;
    miwear_page_cb_t on_stop;
    miwear_page_cb_t on_destroy;
    void      *on_back;
    void      *on_keyevent;
    void      *get_scroll_obj;
} miwear_page_v2_t;
#if !defined(VELA_SIMULATOR)
_Static_assert(sizeof(miwear_page_v2_t) == 0x74, "miwear_page_v2_t must be 0x74 bytes");
#endif

typedef struct miwear_app_v3_s {
    void     *list_next;        /* +0x00 */
    void     *list_prev;        /* +0x04 */
    void     *field_8;          /* +0x08 */
    char     *name;             /* +0x0C */
    char     *icon;             /* +0x10 */
    uint16_t  app_id;           /* +0x14 */
    uint8_t   flags;            /* +0x16 */
    uint8_t   field_17;         /* +0x17 */
    uint8_t   field_18;         /* +0x18 */
    uint8_t   _pad_19[3];       /* +0x19 */
    char     *str_1c;           /* +0x1C */
    char     *str_20;           /* +0x20 */
    char    *(*app_get_name)(void); /* +0x24 */
    int      (*on_uninstall)(void); /* +0x28 */
    uint32_t  field_2c;         /* +0x2C */
    uint32_t  field_30;         /* +0x30 */
    uint32_t  field_34;         /* +0x34 */
    void     *pages_array;      /* +0x38 */
    uint32_t  field_3c;         /* +0x3C */
    uint32_t  field_40;         /* +0x40 */
    uint32_t  field_44;         /* +0x44 */
    uint32_t  field_48;         /* +0x48 */
    uint32_t  field_4c;         /* +0x4C */
} miwear_app_v3_t;
#if !defined(VELA_SIMULATOR)
_Static_assert(sizeof(miwear_app_v3_t) == 0x50, "miwear_app_v3_t must be 0x50 bytes");
#endif

typedef struct miwear_page_v3_s {
    void      *parent_descriptor;   /* +0x00 */
    uint8_t    _pad_4[0x0C];        /* +0x04 */
    char      *page_name;           /* +0x10 */
    uint16_t   page_id;             /* +0x14 */
    uint16_t   app_id;              /* +0x16 */
    uint16_t   flags;               /* +0x18 */
    uint8_t    _pad_1a[0x02];       /* +0x1A */
    int32_t    scheduler_deadline;  /* +0x1C */
    int32_t    scheduler_priority;  /* +0x20 */
    uint32_t   async_destroy_state; /* +0x24 */
    uint8_t    lifecycle_state;     /* +0x28 */
    uint8_t    layer;               /* +0x29 */
    uint8_t    page_kind;           /* +0x2A */
    uint8_t    _pad_2b[0x01];       /* +0x2B */
    void      *activity_context;    /* +0x2C */
    lv_obj_t  *root_object;         /* +0x30 */
    void      *on_signal;           /* +0x34 */
    void      *runtime_default_56;  /* +0x38 */
    uint8_t    _pad_3c[0x04];       /* +0x3C */
    void      *registry_prev;       /* +0x40 */
    void      *registry_next;       /* +0x44 */
    void      *runtime_parent;      /* +0x48 */
    miwear_page_cb_t on_create;     /* +0x4C */
    miwear_page_cb_t on_resume;     /* +0x50 */
    miwear_page_cb_t on_newdata;    /* +0x54 */
    miwear_page_cb_t on_start;      /* +0x58 */
    miwear_page_cb_t on_pause;      /* +0x5C */
    miwear_page_cb_t on_stop;       /* +0x60 */
    miwear_page_cb_t on_destroy;    /* +0x64 */
    void      *on_back;             /* +0x68 */
    void      *on_keyevent;         /* +0x6C */
    void      *get_scroll_obj;      /* +0x70 */
    uint32_t   field_74;            /* +0x74 */
} miwear_page_v3_t;
#if !defined(VELA_SIMULATOR)
_Static_assert(sizeof(miwear_page_v3_t) == 0x78, "miwear_page_v3_t must be 0x78 bytes");
#endif

typedef struct miwear_app_v5_s {
    void     *list_next;                /* +0x00 */
    void     *list_prev;                /* +0x04 */
    void     *field_8;                  /* +0x08 */
    char     *name;                     /* +0x0C */
    char     *icon;                     /* +0x10 */
    uint16_t  app_id;                   /* +0x14 */
    uint8_t   flags;                    /* +0x16 */
    uint8_t   field_17;                 /* +0x17 */
    uint8_t   field_18;                 /* +0x18 */
    uint8_t   _pad_19[3];               /* +0x19 */
    char     *str_1c;                   /* +0x1C */
    char     *str_20;                   /* +0x20 */
    char    *(*app_get_name)(void);     /* +0x24 */
    uint32_t  field_28;                 /* +0x28 */
    int      (*on_recover)(const char *);   /* +0x2C */
    int      (*on_uninstall)(const char *); /* +0x30 */
    uint32_t  field_34;                 /* +0x34 */
    uint32_t  field_38;                 /* +0x38 */
    void     *pages_array;              /* +0x3C */
    uint32_t  field_40;                 /* +0x40 */
    uint32_t  field_44;                 /* +0x44 */
    uint32_t  field_48;                 /* +0x48 */
    uint32_t  field_4c;                 /* +0x4C */
    uint32_t  field_50;                 /* +0x50 */
} miwear_app_v5_t;
#if !defined(VELA_SIMULATOR)
_Static_assert(sizeof(miwear_app_v5_t) == 0x54, "miwear_app_v5_t must be 0x54 bytes");
#endif

typedef struct miwear_page_v5_s {
    void      *parent_descriptor;       /* +0x00 */
    uint8_t    _pad_4[0x0C];            /* +0x04 */
    char      *page_name;               /* +0x10 */
    uint16_t   page_id;                 /* +0x14 */
    uint16_t   app_id;                  /* +0x16 */
    uint16_t   flags;                   /* +0x18 */
    uint8_t    _pad_1a[0x12];           /* +0x1A */
    uint8_t    lifecycle_state;         /* +0x2C */
    uint8_t    layer;                   /* +0x2D */
    uint8_t    _pad_2e[6];              /* +0x2E */
    void      *activity_context;        /* +0x34 */
    lv_obj_t  *root_object;             /* +0x38 */
    void      *on_signal;               /* +0x3C */
    uint8_t    _pad_40[0x14];           /* +0x40 */
    miwear_page_cb_t on_create;         /* +0x54 */
    miwear_page_cb_t on_resume;         /* +0x58 */
    miwear_page_cb_t on_newdata;        /* +0x5C */
    miwear_page_cb_t on_start;          /* +0x60 */
    miwear_page_cb_t on_pause;          /* +0x64 */
    miwear_page_cb_t on_stop;           /* +0x68 */
    void      *on_stop_ext;             /* +0x6C */
    miwear_page_cb_t on_destroy;        /* +0x70 */
    uint8_t    _pad_74[0x34];           /* +0x74 */
} miwear_page_v5_t;
#if !defined(VELA_SIMULATOR)
_Static_assert(sizeof(miwear_page_v5_t) == 0xA8, "miwear_page_v5_t must be 0xA8 bytes");
#endif

#if defined(VELA_APP_ABI_VERSION) && (VELA_APP_ABI_VERSION == 1)
typedef miwear_app_v1_t  miwear_app_t;
typedef miwear_page_v1_t miwear_page_t;
#elif defined(VELA_APP_ABI_VERSION) && (VELA_APP_ABI_VERSION == 3)
typedef miwear_app_v3_t  miwear_app_t;
typedef miwear_page_v3_t miwear_page_t;
#elif defined(VELA_APP_ABI_VERSION) && (VELA_APP_ABI_VERSION == 4)
/* Hybrid Vela 3 early ABI (Band 9 Pro): app_v2 (0x3C/0x40B) + page_v1 (0x70B) */
typedef miwear_app_v2_t  miwear_app_t;
typedef miwear_page_v1_t miwear_page_t;
#elif defined(VELA_APP_ABI_VERSION) && (VELA_APP_ABI_VERSION == 5)
/* Vela 4.103+ ABI (Band 10 Pro OS4): app_v5 (0x54B) + page_v5 (0xA8B) */
typedef miwear_app_v5_t  miwear_app_t;
typedef miwear_page_v5_t miwear_page_t;
#else
typedef miwear_app_v2_t  miwear_app_t;
typedef miwear_page_v2_t miwear_page_t;
#endif

typedef struct packagemanager_api_s {
    int   (*install)(miwear_app_t *app, miwear_page_t *pages[], int count);
    int   (*recover)(miwear_app_t *app);
    int   (*uninstall)(miwear_app_t *app);
    int   (*unregister)(miwear_app_t *app);
    int   (*update_notify)(miwear_app_t *app);
    void *(*widgets_add)(miwear_app_t *app, void *widgets, int count);
    void  (*widgets_remove)(miwear_app_t *app);
    int   (*set_hidden)(miwear_app_t *app, int hidden);
    int   (*is_hidden)(miwear_app_t *app);
} packagemanager_api_t;

typedef int (*vela_pm_install_t)(miwear_app_t *app, miwear_page_t *pages[], int count);
typedef int (*vela_pm_uninstall_t)(miwear_app_t *app);
typedef int (*vela_app_launcher_add_t)(uint16_t app_id);
typedef int (*vela_app_lookup_t)(uint16_t app_id);

#if defined(VELA_SIMULATOR)
#  define vela_pm_install(app, pages, cnt)  vela_sim_pm_install((app), (pages), (cnt))
#  define vela_pm_uninstall(app)            vela_sim_pm_uninstall((app))
#  define app_launcher_add(id)              vela_sim_app_launcher_add((id))
#  define app_lookup(id)                    vela_sim_app_lookup((id))
#else
#  ifdef VELA_ADDR_G_PACKAGEMANAGER_API
#    define g_packagemanager_api  VELA_DATA_PTR(packagemanager_api_t *, VELA_ADDR_G_PACKAGEMANAGER_API)
#  endif

#  ifdef VELA_ADDR_PM_APP_INSTALL
#    define vela_pm_install       VELA_THUMB_FN(vela_pm_install_t, VELA_ADDR_PM_APP_INSTALL)
#  elif defined(g_packagemanager_api)
#    define vela_pm_install       (g_packagemanager_api->install)
#  endif

#  ifdef VELA_ADDR_PM_APP_UNINSTALL
#    define vela_pm_uninstall     VELA_THUMB_FN(vela_pm_uninstall_t, VELA_ADDR_PM_APP_UNINSTALL)
#  elif defined(g_packagemanager_api)
#    define vela_pm_uninstall     (g_packagemanager_api->uninstall)
#  endif

#  ifdef VELA_ADDR_APP_LAUNCHER_ADD
#    define app_launcher_add      VELA_THUMB_FN(vela_app_launcher_add_t, VELA_ADDR_APP_LAUNCHER_ADD)
#  elif defined(VELA_ADDR_LAUNCHER_GET_DB) && defined(VELA_ADDR_LAUNCHER_DB_ADD_APP)
typedef void *(*vela_launcher_get_db_t)(void);
typedef int   (*vela_launcher_db_add_app_t)(void *db, uint16_t app_id);
static inline int _vela_inline_os4_app_launcher_add(uint16_t app_id)
{
    void *db = VELA_THUMB_FN(vela_launcher_get_db_t, VELA_ADDR_LAUNCHER_GET_DB)();
    if (!db) return -1;
    int ok = VELA_THUMB_FN(vela_launcher_db_add_app_t, VELA_ADDR_LAUNCHER_DB_ADD_APP)(db, app_id);
    return ok ? 0 : -2;
}
#    define app_launcher_add(id)  _vela_inline_os4_app_launcher_add((id))
#  elif defined(VELA_ADDR_LAUNCHER_CREATE_ITEM) && defined(VELA_ADDR_LAUNCHER_INSERT_ITEM) && defined(VELA_ADDR_APP_LOOKUP)
typedef void *(*vela_launcher_create_item_t)(void *app);
typedef void  (*vela_launcher_insert_item_t)(void *item);
typedef void  (*vela_launcher_update_t)(void);
typedef void  (*vela_event_broadcast_t)(uint32_t evt, void *data, uint32_t sync);
static inline int _vela_inline_app_launcher_add(uint16_t app_id)
{
    void *app = (void *)(uintptr_t)VELA_THUMB_FN(vela_app_lookup_t, VELA_ADDR_APP_LOOKUP)(app_id);
    if (!app) return -1;
    void *item = VELA_THUMB_FN(vela_launcher_create_item_t, VELA_ADDR_LAUNCHER_CREATE_ITEM)(app);
    if (!item) return -2;
    VELA_THUMB_FN(vela_launcher_insert_item_t, VELA_ADDR_LAUNCHER_INSERT_ITEM)(item);
#    ifdef VELA_ADDR_LAUNCHER_UPDATE
    VELA_THUMB_FN(vela_launcher_update_t, VELA_ADDR_LAUNCHER_UPDATE)();
#    endif
#    ifdef VELA_ADDR_EVENT_BROADCAST
    VELA_THUMB_FN(vela_event_broadcast_t, VELA_ADDR_EVENT_BROADCAST)(0x10000u, NULL, 1u);
#    endif
    return 0;
}
#    define app_launcher_add(id)  _vela_inline_app_launcher_add((id))
#  endif

#  ifdef VELA_ADDR_APP_LOOKUP
#    define app_lookup            VELA_THUMB_FN(vela_app_lookup_t, VELA_ADDR_APP_LOOKUP)
#  endif
#endif

/* Safe third-party App ID range (avoids built-in Xiaomi IDs 0x01..0x7F) */
#define VELA_USER_APP_ID_BASE   0xC0u

#endif /* VELA_APP_H */
