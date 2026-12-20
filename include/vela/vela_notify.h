#ifndef VELA_NOTIFY_H
#define VELA_NOTIFY_H

#include "vela_types.h"
#include "vela_platform.h"

#if defined(VELA_APP_ABI_VERSION) && (VELA_APP_ABI_VERSION == 5)
typedef struct vela_notification_msg_s {
    uint64_t message_id;        /* +0x00 */
    uint32_t repeat_count;      /* +0x08 */
    char    *title;             /* +0x0C */
    char    *source;            /* +0x10 */
    char    *body;              /* +0x14 */
    char    *auxiliary_text;    /* +0x18 */
    char    *field_1c;          /* +0x1C */
    char    *large_icon_path;   /* +0x20 */
    char    *small_icon_path;   /* +0x24 */
    char    *extension_text_40; /* +0x28 */
    uint32_t field_2c;          /* +0x2C */
    uint64_t timestamp;         /* +0x30 (64-bit in Vela 4.103+) */
    uint32_t field_38;          /* +0x38 */
    uint8_t  color_rgb[4];      /* +0x3C */
    void    *action_callback;   /* +0x40 */
    uint32_t field_44;          /* +0x44 */
    uint32_t field_48;          /* +0x48 */
    uint32_t field_4c;          /* +0x4C */
    void    *open_callback;     /* +0x50 */
    void    *destroy_callback;  /* +0x54 */
    uint32_t field_58;          /* +0x58 */
    uint32_t field_5c;          /* +0x5C */
    uint32_t field_60;          /* +0x60 */
    uint8_t  field_64;          /* +0x64 */
    uint8_t  start_reminder;    /* +0x65 */
    uint8_t  field_66;          /* +0x66 */
    uint8_t  flags_67;          /* +0x67 */
    void    *callback_data;     /* +0x68 */
    uint32_t field_6c;          /* +0x6C */
} vela_notification_msg_t;

#if !defined(VELA_SIMULATOR)
_Static_assert(sizeof(vela_notification_msg_t) == 0x70, "vela_notification_msg_t must be 0x70 bytes in ABI v5");
#endif
#else
typedef struct vela_notification_msg_s {
    uint64_t message_id;        /* +0x00 */
    uint32_t repeat_count;      /* +0x08 */
    char    *title;             /* +0x0C */
    char    *source;            /* +0x10 */
    char    *body;              /* +0x14 */
    char    *auxiliary_text;    /* +0x18 */
    char    *small_icon_path;   /* +0x1C */
    char    *large_icon_path;   /* +0x20 */
    char    *extension_text_36; /* +0x24 */
    char    *extension_text_40; /* +0x28 */
#if defined(VELA_APP_ABI_VERSION) && (VELA_APP_ABI_VERSION == 3)
    uint32_t _pad_2c;           /* +0x2C */
    uint64_t timestamp;         /* +0x30 (64-bit in Vela 4) */
    uint8_t  _pad_38[8];        /* +0x38 */
    void    *action_callback;   /* +0x40 */
    uint32_t action_context;    /* +0x44 */
    uint32_t extension_64;      /* +0x48 */
    uint32_t extension_68;      /* +0x4C */
    void    *open_callback;     /* +0x50 */
    void    *destroy_callback;  /* +0x54 */
    uint8_t  start_reminder;    /* +0x58 */
    uint8_t  flags_81;          /* +0x59 */
    uint8_t  flags_82;          /* +0x5A */
    uint8_t  _pad_5b[1];        /* +0x5B */
    void    *callback_data;     /* +0x5C */
} vela_notification_msg_t;

#if !defined(VELA_SIMULATOR)
_Static_assert(sizeof(vela_notification_msg_t) == 0x60, "vela_notification_msg_t must be 0x60 bytes in ABI v3");
#endif
#else
    uint32_t timestamp;         /* +0x2C */
    uint8_t  _pad_30[8];        /* +0x30 */
    void    *action_callback;   /* +0x38 */
    uint32_t action_context;    /* +0x3C */
    uint32_t extension_64;      /* +0x40 */
    uint32_t extension_68;      /* +0x44 */
    void    *open_callback;     /* +0x48 */
    void    *destroy_callback;  /* +0x4C */
    uint8_t  start_reminder;    /* +0x50 */
    uint8_t  flags_81;          /* +0x51 */
    uint8_t  flags_82;          /* +0x52 */
    uint8_t  _pad_53[1];        /* +0x53 */
    void    *callback_data;     /* +0x54 */
} vela_notification_msg_t;

#if !defined(VELA_SIMULATOR)
_Static_assert(sizeof(vela_notification_msg_t) == 0x58, "vela_notification_msg_t must be 0x58 bytes");
#endif
#endif
#endif

typedef int (*vela_notification_insert_t)(const vela_notification_msg_t *msg);

#if defined(VELA_SIMULATOR)
#  define lvx_notification_insert_message(msg) vela_sim_notification_insert((msg))
#elif defined(VELA_ADDR_LVX_NOTIFICATION_INSERT_MESSAGE)
#  define lvx_notification_insert_message VELA_THUMB_FN(vela_notification_insert_t, VELA_ADDR_LVX_NOTIFICATION_INSERT_MESSAGE)
#endif

#endif /* VELA_NOTIFY_H */
