#ifndef VELA_SYMBOLS_BAND9PRO_3175_31175_H
#define VELA_SYMBOLS_BAND9PRO_3175_31175_H

/* Auto-generated firmware symbol bindings for Xiaomi Smart Band 9 Pro (miwear.watch.n67cn) fw_3.1.175
 * Chip: BES2700iMP (cortex-m33 / fpv5-sp-d16)
 * Loader: vnap (ET_REL)
 * Symbol tier: disasm_verified_core
 */

#include <stdint.h>

#define VELA_TARGET_NAME_STR       "Xiaomi Smart Band 9 Pro"
#define VELA_TARGET_FW_STR         "3.1.175"
#define VELA_TARGET_CHIP_STR       "BES2700iMP"
#define VELA_TARGET_HAS_INSMOD     0
#define VELA_TARGET_HAS_DLOPEN     0

/* ---- Code symbol addresses (Thumb bit | 1 applied by SDK wrappers) ---- */
#define VELA_ADDR_APP_LAUNCHER_ADD                       ((uintptr_t)0x0C2A7CB8u)
#define VELA_ADDR_APP_LOOKUP                             ((uintptr_t)0x0C449334u)
#define VELA_ADDR_CLOSE                                  ((uintptr_t)0x0C37EFF8u)
#define VELA_ADDR_FREE                                   ((uintptr_t)0x0C0F1B00u)
#define VELA_ADDR_LSEEK                                  ((uintptr_t)0x0C37F648u)
#define VELA_ADDR_LV_ARC_CREATE                          ((uintptr_t)0x0C25BB1Cu)
#define VELA_ADDR_LV_BTN_CREATE                          ((uintptr_t)0x0C25BBA8u)
#define VELA_ADDR_LV_IMAGE_CREATE                        ((uintptr_t)0x0C261644u)
#define VELA_ADDR_LV_IMAGE_SET_SRC                       ((uintptr_t)0x0C2645F8u)
#define VELA_ADDR_LV_LABEL_CREATE                        ((uintptr_t)0x0C261660u)
#define VELA_ADDR_LV_LABEL_SET_TEXT                      ((uintptr_t)0x0C266C28u)
#define VELA_ADDR_LV_OBJ_ADD_EVENT_CB                    ((uintptr_t)0x0C244F3Cu)
#define VELA_ADDR_LV_OBJ_ALIGN                           ((uintptr_t)0x0C23DE6Au)
#define VELA_ADDR_LV_OBJ_CREATE                          ((uintptr_t)0x0C241E3Cu)
#define VELA_ADDR_LV_OBJ_INVALIDATE                      ((uintptr_t)0x0C23E23Eu)
#define VELA_ADDR_LV_OBJ_SET_HEIGHT                      ((uintptr_t)0x0C23BF98u)
#define VELA_ADDR_LV_OBJ_SET_LOCAL_STYLE_PROP            ((uintptr_t)0x0C245CAEu)
#define VELA_ADDR_LV_OBJ_SET_SIZE                        ((uintptr_t)0x0C23DDE0u)
#define VELA_ADDR_LV_OBJ_SET_STYLE_BG_COLOR              ((uintptr_t)0x0C245D5Eu)
#define VELA_ADDR_LV_OBJ_SET_STYLE_BG_OPA                ((uintptr_t)0x0C245D6Eu)
#define VELA_ADDR_LV_OBJ_SET_WIDTH                       ((uintptr_t)0x0C23BF66u)
#define VELA_ADDR_LV_TIMER_CREATE                        ((uintptr_t)0x0C25CB8Cu)
#define VELA_ADDR_LV_TIMER_DELETE                        ((uintptr_t)0x0C25B4B8u)
#define VELA_ADDR_LVX_NOTIFICATION_INSERT_MESSAGE        ((uintptr_t)0x0C4F1C44u)
#define VELA_ADDR_MALLOC                                 ((uintptr_t)0x0C0F24E0u)
#define VELA_ADDR_NSH_CMD_EXEC                           ((uintptr_t)0x0C0FE4FCu)
#define VELA_ADDR_OPEN                                   ((uintptr_t)0x0C37F760u)
#define VELA_ADDR_PM_APP_INSTALL                         ((uintptr_t)0x0C44B5D0u)
#define VELA_ADDR_PM_APP_IS_HIDDEN                       ((uintptr_t)0x0C449130u)
#define VELA_ADDR_PM_APP_RECOVER                         ((uintptr_t)0x0C449C24u)
#define VELA_ADDR_PM_APP_SET_HIDDEN                      ((uintptr_t)0x0C449B6Cu)
#define VELA_ADDR_PM_APP_UNINSTALL                       ((uintptr_t)0x0C4490E4u)
#define VELA_ADDR_PM_APP_UNREGISTER                      ((uintptr_t)0x0C44B790u)
#define VELA_ADDR_PM_APP_UPDATE_NOTIFY                   ((uintptr_t)0x0C449B40u)
#define VELA_ADDR_PM_WIDGETS_ADD                         ((uintptr_t)0x0C449CE0u)
#define VELA_ADDR_PM_WIDGETS_REMOVE                      ((uintptr_t)0x0C449104u)
#define VELA_ADDR_READ                                   ((uintptr_t)0x0C37F9EAu)
#define VELA_ADDR_SCREEN_SESSION_RESTORE_DEFAULT         ((uintptr_t)0x0C44EA14u)
#define VELA_ADDR_SCREEN_SESSION_SET_AUTO_BRIGHTNESS     ((uintptr_t)0x0C44EB0Cu)
#define VELA_ADDR_SCREEN_SESSION_SET_BRIGHTNESS_VALUE    ((uintptr_t)0x0C44EB9Cu)
#define VELA_ADDR_SCREEN_SESSION_SET_FULL_POWER          ((uintptr_t)0x0C44EC1Cu)
#define VELA_ADDR_SCREEN_SESSION_SET_KEEPON              ((uintptr_t)0x0C44E608u)
#define VELA_ADDR_SCREEN_SESSION_SET_TOUCH_PALM          ((uintptr_t)0x0C44DB18u)
#define VELA_ADDR_SCREEN_SESSION_SET_WRIST_DROP          ((uintptr_t)0x0C44DACCu)
#define VELA_ADDR_SCREEN_SESSION_START                   ((uintptr_t)0x0C44E804u)
#define VELA_ADDR_SCREEN_SESSION_STOP                    ((uintptr_t)0x0C44E890u)
#define VELA_ADDR_SCREEN_SET_KEEPON                      ((uintptr_t)0x0C44E748u)
#define VELA_ADDR_SCREEN_TURN_OFF                        ((uintptr_t)0x0C44E798u)
#define VELA_ADDR_SCREEN_TURN_ON                         ((uintptr_t)0x0C450978u)
#define VELA_ADDR_SNPRINTF                               ((uintptr_t)0x0C0E8DD8u)
#define VELA_ADDR_SYSLOG                                 ((uintptr_t)0x0C0EBB70u)

/* ---- Firmware SRAM/data symbol addresses ---- */
#define VELA_ADDR_G_PACKAGEMANAGER_API                   ((uintptr_t)0x200A28D0u)

#endif /* VELA_SYMBOLS_BAND9PRO_3175_31175_H */
