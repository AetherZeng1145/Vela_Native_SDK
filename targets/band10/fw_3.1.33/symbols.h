#ifndef VELA_SYMBOLS_BAND10_3133_H
#define VELA_SYMBOLS_BAND10_3133_H

/* Verified firmware symbol bindings for Xiaomi Smart Band 10 (miwear.watch.o66cn) fw_3.1.33
 * Chip: BES2700iMP (cortex-m33 / fpv5-sp-d16)
 * Loader: vnap (NSH mw+exec self-relocating flat binary) / ET_REL
 */

#include <stdint.h>

#define VELA_TARGET_NAME_STR       "Xiaomi Smart Band 10"
#define VELA_TARGET_FW_STR         "3.1.33"
#define VELA_TARGET_CHIP_STR       "BES2700iMP"
#define VELA_TARGET_HAS_INSMOD     0
#define VELA_TARGET_HAS_DLOPEN     0

/* ---- Code symbol addresses (I-Bus XIP 0x0Cxxxxxx; Thumb bit | 1 applied by SDK wrappers) ---- */
#define VELA_ADDR_APP_LAUNCHER_ADD                       ((uintptr_t)0x0C2EBB9Cu)
#define VELA_ADDR_APP_LOOKUP                             ((uintptr_t)0x0C4716ACu)
#define VELA_ADDR_CLOSE                                  ((uintptr_t)0x0C394D10u)
#define VELA_ADDR_FREE                                   ((uintptr_t)0x0C11EEE8u)
#define VELA_ADDR_LV_ARC_CREATE                          ((uintptr_t)0x0C303170u)
#define VELA_ADDR_LV_BAR_CREATE                          ((uintptr_t)0x0C3031ACu)
#define VELA_ADDR_LV_BTN_CREATE                          ((uintptr_t)0x0C303384u)
#define VELA_ADDR_LV_IMAGE_CREATE                        ((uintptr_t)0x0C309DE8u)
#define VELA_ADDR_LV_LABEL_CREATE                        ((uintptr_t)0x0C30901Cu)
#define VELA_ADDR_LV_LABEL_SET_TEXT                      ((uintptr_t)0x0C30C730u)
#define VELA_ADDR_LV_OBJ_ADD_EVENT_CB                    ((uintptr_t)0x0C2A9E5Eu)
#define VELA_ADDR_LV_OBJ_ALIGN                           ((uintptr_t)0x0C26CBC0u)
#define VELA_ADDR_LV_OBJ_CLASS_CREATE_OBJ                ((uintptr_t)0x0C26A360u)
#define VELA_ADDR_LV_OBJ_CLASS_INIT_OBJ                  ((uintptr_t)0x0C26C614u)
#define VELA_ADDR_LV_OBJ_CREATE                          ((uintptr_t)0x0C260EDCu)
#define VELA_ADDR_LV_OBJ_SET_LOCAL_STYLE_PROP            ((uintptr_t)0x0C26C9D8u)
#define VELA_ADDR_LV_OBJ_SET_SIZE                        ((uintptr_t)0x0C26CC76u)
#define VELA_ADDR_LV_OBJ_SET_STYLE_BG_COLOR              ((uintptr_t)0x0C26CD10u)
#define VELA_ADDR_LV_OBJ_SET_STYLE_BG_OPA                ((uintptr_t)0x0C26CD30u)
#define VELA_ADDR_LV_OBJ_SET_WIDTH                       ((uintptr_t)0x0C26CBFCu)
#define VELA_ADDR_LV_SLIDER_CREATE                       ((uintptr_t)0x0C46A3F8u)
#define VELA_ADDR_LV_TIMER_CREATE                        ((uintptr_t)0x0C2DA1E0u)
#define VELA_ADDR_LV_TIMER_DELETE                        ((uintptr_t)0x0C2D9DF0u)
#define VELA_ADDR_LVX_NOTIFICATION_INSERT_MESSAGE        ((uintptr_t)0x0C52F1B8u)
#define VELA_ADDR_MALLOC                                 ((uintptr_t)0x0C121DC8u)
#define VELA_ADDR_NSH_CMD_EXEC                           ((uintptr_t)0x0C184140u)
#define VELA_ADDR_OPEN                                   ((uintptr_t)0x0C39547Cu)
#define VELA_ADDR_PM_APP_INSTALL                         ((uintptr_t)0x0C47A508u)
#define VELA_ADDR_PM_APP_IS_HIDDEN                       ((uintptr_t)0x0C4714A8u)
#define VELA_ADDR_PM_APP_RECOVER                         ((uintptr_t)0x0C471D40u)
#define VELA_ADDR_PM_APP_SET_HIDDEN                      ((uintptr_t)0x0C471C88u)
#define VELA_ADDR_PM_APP_UNINSTALL                       ((uintptr_t)0x0C471DFCu)
#define VELA_ADDR_PM_APP_UNREGISTER                      ((uintptr_t)0x0C4740E0u)
#define VELA_ADDR_PM_APP_UPDATE_NOTIFY                   ((uintptr_t)0x0C471C5Cu)
#define VELA_ADDR_PM_WIDGETS_ADD                         ((uintptr_t)0x0C471E2Cu)
#define VELA_ADDR_PM_WIDGETS_REMOVE                      ((uintptr_t)0x0C47147Cu)
#define VELA_ADDR_READ                                   ((uintptr_t)0x0C3955DCu)
#define VELA_ADDR_SCREEN_SESSION_RESTORE_DEFAULT         ((uintptr_t)0x0C476978u)
#define VELA_ADDR_SCREEN_SESSION_SET_AUTO_BRIGHTNESS     ((uintptr_t)0x0C47675Cu)
#define VELA_ADDR_SCREEN_SESSION_SET_BRIGHTNESS_VALUE    ((uintptr_t)0x0C4767ECu)
#define VELA_ADDR_SCREEN_SESSION_SET_FULL_POWER          ((uintptr_t)0x0C47686Cu)
#define VELA_ADDR_SCREEN_SESSION_SET_KEEPON              ((uintptr_t)0x0C4766C8u)
#define VELA_ADDR_SCREEN_SESSION_SET_TOUCH_PALM          ((uintptr_t)0x0C4762C0u)
#define VELA_ADDR_SCREEN_SESSION_SET_WRIST_DROP          ((uintptr_t)0x0C476274u)
#define VELA_ADDR_SCREEN_SESSION_START                   ((uintptr_t)0x0C476098u)
#define VELA_ADDR_SCREEN_SESSION_STOP                    ((uintptr_t)0x0C476124u)
#define VELA_ADDR_SCREEN_SET_KEEPON                      ((uintptr_t)0x0C35DA38u)
#define VELA_ADDR_SCREEN_TURN_OFF                        ((uintptr_t)0x0C476B0Cu)
#define VELA_ADDR_SCREEN_TURN_ON                         ((uintptr_t)0x0C478E68u)
#define VELA_ADDR_SNPRINTF                               ((uintptr_t)0x0C18AC8Cu)
#define VELA_ADDR_SYSLOG                                 ((uintptr_t)0x0C119BA0u)

/* ---- Firmware SRAM/data symbol addresses ---- */
#define VELA_ADDR_G_PACKAGEMANAGER_API                   ((uintptr_t)0x20081758u)

#endif /* VELA_SYMBOLS_BAND10_3133_H */
