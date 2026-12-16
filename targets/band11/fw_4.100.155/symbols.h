#ifndef VELA_SYMBOLS_BAND11_4100155_H
#define VELA_SYMBOLS_BAND11_4100155_H

/* Disassembly-verified firmware symbol bindings for Xiaomi Smart Band 11 (miwear.watch.q66cn) fw_4.100.155
 * Chip: BES2700iMP (cortex-m33 / fpv5-sp-d16)
 * Loader: vnap (NSH mw+exec self-relocating flat binary) / ET_REL
 * ABI: Vela 4 (app_abi_version = 3: miwear_app_v3_t 0x50B, miwear_page_v3_t 0x78B, notification 0x60B)
 */

#include <stdint.h>

#define VELA_TARGET_NAME_STR       "Xiaomi Smart Band 11"
#define VELA_TARGET_FW_STR         "4.100.155"
#define VELA_TARGET_CHIP_STR       "BES2700iMP"
#define VELA_TARGET_HAS_INSMOD     0
#define VELA_TARGET_HAS_DLOPEN     0

/* ---- Code symbol addresses (I-Bus XIP 0x0Cxxxxxx; Thumb bit | 1 applied by SDK wrappers) ---- */
#define VELA_ADDR_APP_LAUNCHER_ADD                       ((uintptr_t)0x0C547B54u)
#define VELA_ADDR_APP_LOOKUP                             ((uintptr_t)0x0C6AC53Cu)
#define VELA_ADDR_CLOSE                                  ((uintptr_t)0x0C33818Cu)
#define VELA_ADDR_FREE                                   ((uintptr_t)0x0C34CD2Cu)
#define VELA_ADDR_LV_ARC_CREATE                          ((uintptr_t)0x0C3AC684u)
#define VELA_ADDR_LV_BAR_CREATE                          ((uintptr_t)0x0C3AD7F4u)
#define VELA_ADDR_LV_BTN_CREATE                          ((uintptr_t)0x0C3ADBCEu)
#define VELA_ADDR_LV_IMAGE_CREATE                        ((uintptr_t)0x0C3AE1B0u)
#define VELA_ADDR_LV_LABEL_CREATE                        ((uintptr_t)0x0C3AB300u)
#define VELA_ADDR_LV_LABEL_SET_TEXT                      ((uintptr_t)0x0C3B3948u)
#define VELA_ADDR_LV_OBJ_ADD_EVENT_CB                    ((uintptr_t)0x0C37FC1Cu)
#define VELA_ADDR_LV_OBJ_ALIGN                           ((uintptr_t)0x0C387788u)
#define VELA_ADDR_LV_OBJ_CLASS_CREATE_OBJ                ((uintptr_t)0x0C3806D4u)
#define VELA_ADDR_LV_OBJ_CLASS_INIT_OBJ                  ((uintptr_t)0x0C385490u)
#define VELA_ADDR_LV_OBJ_CREATE                          ((uintptr_t)0x0C37905Cu)
#define VELA_ADDR_LV_OBJ_SET_HEIGHT                      ((uintptr_t)0x0C387B76u)
#define VELA_ADDR_LV_OBJ_SET_LOCAL_STYLE_PROP            ((uintptr_t)0x0C3872B4u)
#define VELA_ADDR_LV_OBJ_SET_SIZE                        ((uintptr_t)0x0C387BA8u)
#define VELA_ADDR_LV_OBJ_SET_STYLE_BG_COLOR              ((uintptr_t)0x0C387CC6u)
#define VELA_ADDR_LV_OBJ_SET_STYLE_BG_OPA                ((uintptr_t)0x0C387CE6u)
#define VELA_ADDR_LV_OBJ_SET_WIDTH                       ((uintptr_t)0x0C387B2Eu)
#define VELA_ADDR_LV_SLIDER_CREATE                       ((uintptr_t)0x0C6A459Cu)
#define VELA_ADDR_LV_SWITCH_CREATE                       ((uintptr_t)0x0C572580u)
#define VELA_ADDR_LV_TIMER_CREATE                        ((uintptr_t)0x0C3ABD20u)
#define VELA_ADDR_LV_TIMER_DELETE                        ((uintptr_t)0x0C3ABE70u)
#define VELA_ADDR_LVX_NOTIFICATION_INSERT_MESSAGE        ((uintptr_t)0x0C8F2BA0u)
#define VELA_ADDR_MALLOC                                 ((uintptr_t)0x0C351724u)
#define VELA_ADDR_NSH_CMD_EXEC                           ((uintptr_t)0x0C36C698u)
#define VELA_ADDR_OPEN                                   ((uintptr_t)0x0C342C54u)
#define VELA_ADDR_PM_APP_INSTALL                         ((uintptr_t)0x0C6AB340u)
#define VELA_ADDR_PM_APP_IS_HIDDEN                       ((uintptr_t)0x0C6A1458u)
#define VELA_ADDR_PM_APP_RECOVER                         ((uintptr_t)0x0C6A14DCu)
#define VELA_ADDR_PM_APP_SET_HIDDEN                      ((uintptr_t)0x0C69FFB0u)
#define VELA_ADDR_PM_APP_UNINSTALL                       ((uintptr_t)0x0C6A15B4u)
#define VELA_ADDR_PM_APP_UNREGISTER                      ((uintptr_t)0x0C6A715Cu)
#define VELA_ADDR_PM_APP_UPDATE_NOTIFY                   ((uintptr_t)0x0C6A1418u)
#define VELA_ADDR_PM_WIDGETS_ADD                         ((uintptr_t)0x0C6A7C38u)
#define VELA_ADDR_PM_WIDGETS_REMOVE                      ((uintptr_t)0x0C6A15E4u)
#define VELA_ADDR_READ                                   ((uintptr_t)0x0C33D784u)
#define VELA_ADDR_SCREEN_SESSION_RESTORE_DEFAULT         ((uintptr_t)0x0C6CF3A0u)
#define VELA_ADDR_SCREEN_SESSION_SET_BRIGHTNESS_VALUE    ((uintptr_t)0x0C6CD7E4u)
#define VELA_ADDR_SCREEN_SESSION_SET_KEEPON              ((uintptr_t)0x0C6CDB74u)
#define VELA_ADDR_SCREEN_SESSION_START                   ((uintptr_t)0x0C6CF244u)
#define VELA_ADDR_SCREEN_SESSION_STOP                    ((uintptr_t)0x0C6CF2CCu)
#define VELA_ADDR_SCREEN_SET_KEEPON                      ((uintptr_t)0x0C6CDF7Cu)
#define VELA_ADDR_SCREEN_TURN_ON                         ((uintptr_t)0x0C6D0E68u)
#define VELA_ADDR_SNPRINTF                               ((uintptr_t)0x0C334450u)
#define VELA_ADDR_SYSLOG                                 ((uintptr_t)0x0C350474u)
#define VELA_ADDR_WATCHFACE_DELETE_IMPL                  ((uintptr_t)0x0C8CBC70u)

/* ---- Firmware SRAM/data symbol addresses ---- */
#define VELA_ADDR_G_PACKAGEMANAGER_API                   ((uintptr_t)0x20084ECCu)

#endif /* VELA_SYMBOLS_BAND11_4100155_H */
