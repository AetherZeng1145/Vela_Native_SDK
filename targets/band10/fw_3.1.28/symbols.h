#ifndef VELA_SYMBOLS_BAND10_3128_H
#define VELA_SYMBOLS_BAND10_3128_H

/* Disassembly-verified firmware symbol bindings for Xiaomi Smart Band 10 (miwear.watch.o66cn) fw_3.1.28
 * Chip: BES2700iMP (cortex-m33 / fpv5-sp-d16)
 * Loader: vnap (NSH mw+exec self-relocating flat binary) / ET_REL
 * ABI: app_abi_version = 2 (miwear_app_v2_t 0x40B + miwear_page_v2_t 0x74B, LVGL 9)
 */

#include <stdint.h>

#define VELA_TARGET_NAME_STR       "Xiaomi Smart Band 10"
#define VELA_TARGET_FW_STR         "3.1.28"
#define VELA_TARGET_CHIP_STR       "BES2700iMP"
#define VELA_TARGET_HAS_INSMOD     0
#define VELA_TARGET_HAS_DLOPEN     0

/* ---- Code symbol addresses (I-Bus XIP 0x0Cxxxxxx; Thumb bit | 1 applied by SDK wrappers) ---- */
#define VELA_ADDR_APP_LOOKUP                             ((uintptr_t)0x0C4713DCu)
#define VELA_ADDR_CLOSE                                  ((uintptr_t)0x0C38DE04u)
#define VELA_ADDR_EVENT_BROADCAST                        ((uintptr_t)0x0C4585A4u)
#define VELA_ADDR_FREE                                   ((uintptr_t)0x0C11EEE8u)
#define VELA_ADDR_LAUNCHER_CREATE_ITEM                   ((uintptr_t)0x0C29A1F8u)
#define VELA_ADDR_LAUNCHER_INSERT_ITEM                   ((uintptr_t)0x0C29B21Cu)
#define VELA_ADDR_LAUNCHER_UPDATE                        ((uintptr_t)0x0C4FC508u)
#define VELA_ADDR_LV_ARC_CREATE                          ((uintptr_t)0x0C341048u)
#define VELA_ADDR_LV_BAR_CREATE                          ((uintptr_t)0x0C341D04u)
#define VELA_ADDR_LV_BTN_CREATE                          ((uintptr_t)0x0C264630u)
#define VELA_ADDR_LV_IMAGE_CREATE                        ((uintptr_t)0x0C349B1Cu)
#define VELA_ADDR_LV_LABEL_CREATE                        ((uintptr_t)0x0C347B8Cu)
#define VELA_ADDR_LV_LABEL_SET_TEXT                      ((uintptr_t)0x0C34DB6Cu)
#define VELA_ADDR_LV_OBJ_ADD_EVENT_CB                    ((uintptr_t)0x0C2B7C40u)
#define VELA_ADDR_LV_OBJ_ALIGN                           ((uintptr_t)0x0C2BCB6Cu)
#define VELA_ADDR_LV_OBJ_CLASS_CREATE_OBJ                ((uintptr_t)0x0C2B9734u)
#define VELA_ADDR_LV_OBJ_CREATE                          ((uintptr_t)0x0C2BC5B8u)
#define VELA_ADDR_LV_OBJ_SET_HEIGHT                      ((uintptr_t)0x0C2BCBDAu)
#define VELA_ADDR_LV_OBJ_SET_LOCAL_STYLE_PROP            ((uintptr_t)0x0C2BC984u)
#define VELA_ADDR_LV_OBJ_SET_SIZE                        ((uintptr_t)0x0C2BCC22u)
#define VELA_ADDR_LV_OBJ_SET_STYLE_BG_COLOR              ((uintptr_t)0x0C2BCCBCu)
#define VELA_ADDR_LV_OBJ_SET_STYLE_BG_OPA                ((uintptr_t)0x0C2BCCDCu)
#define VELA_ADDR_LV_OBJ_SET_WIDTH                       ((uintptr_t)0x0C2BCB92u)
#define VELA_ADDR_LV_TIMER_CREATE                        ((uintptr_t)0x0C327D6Cu)
#define VELA_ADDR_LV_TIMER_DELETE                        ((uintptr_t)0x0C327ECCu)
#define VELA_ADDR_LVX_NOTIFICATION_INSERT_MESSAGE        ((uintptr_t)0x0C52DAD0u)
#define VELA_ADDR_MALLOC                                 ((uintptr_t)0x0C121DC8u)
#define VELA_ADDR_NSH_CMD_EXEC                           ((uintptr_t)0x0C183E0Cu)
#define VELA_ADDR_OPEN                                   ((uintptr_t)0x0C390E1Cu)
#define VELA_ADDR_PM_APP_INSTALL                         ((uintptr_t)0x0C4737E8u)
#define VELA_ADDR_PM_APP_IS_HIDDEN                       ((uintptr_t)0x0C4711D8u)
#define VELA_ADDR_PM_APP_RECOVER                         ((uintptr_t)0x0C4719C8u)
#define VELA_ADDR_PM_APP_SET_HIDDEN                      ((uintptr_t)0x0C471898u)
#define VELA_ADDR_PM_APP_UNINSTALL                       ((uintptr_t)0x0C471A84u)
#define VELA_ADDR_PM_APP_UNREGISTER                      ((uintptr_t)0x0C4739A4u)
#define VELA_ADDR_PM_APP_UPDATE_NOTIFY                   ((uintptr_t)0x0C47186Cu)
#define VELA_ADDR_PM_WIDGETS_ADD                         ((uintptr_t)0x0C471AB4u)
#define VELA_ADDR_PM_WIDGETS_REMOVE                      ((uintptr_t)0x0C4711ACu)
#define VELA_ADDR_READ                                   ((uintptr_t)0x0C38F8D0u)
#define VELA_ADDR_SCREEN_SESSION_RESTORE_DEFAULT         ((uintptr_t)0x0C47623Cu)
#define VELA_ADDR_SCREEN_SESSION_SET_BRIGHTNESS_VALUE    ((uintptr_t)0x0C4760B0u)
#define VELA_ADDR_SCREEN_SESSION_SET_KEEPON              ((uintptr_t)0x0C475F8Cu)
#define VELA_ADDR_SCREEN_SESSION_START                   ((uintptr_t)0x0C47595Cu)
#define VELA_ADDR_SCREEN_SESSION_STOP                    ((uintptr_t)0x0C4759E8u)
#define VELA_ADDR_SCREEN_SET_KEEPON                      ((uintptr_t)0x0C35BB14u)
#define VELA_ADDR_SNPRINTF                               ((uintptr_t)0x0C116CF8u)
#define VELA_ADDR_SYSLOG                                 ((uintptr_t)0x0C119BA0u)

#endif /* VELA_SYMBOLS_BAND10_3128_H */
