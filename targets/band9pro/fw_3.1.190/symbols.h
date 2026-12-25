#ifndef VELA_SYMBOLS_BAND9PRO_31190_H
#define VELA_SYMBOLS_BAND9PRO_31190_H

/* Disassembly-verified firmware symbol bindings for Xiaomi Smart Band 9 Pro (miwear.watch.n67cn) fw_3.1.190
 * Chip: BES2700iMP (cortex-m33 / fpv5-sp-d16)
 * Loader: vnap (NSH mw+exec self-relocating flat binary) / ET_REL
 * ABI: app_abi_version = 4 (miwear_app_v2_t 0x3C/0x40B + miwear_page_v1_t 0x70B, LVGL 8 ARGB8888)
 */

#include <stdint.h>

#define VELA_TARGET_NAME_STR       "Xiaomi Smart Band 9 Pro"
#define VELA_TARGET_FW_STR         "3.1.190"
#define VELA_TARGET_CHIP_STR       "BES2700iMP"
#define VELA_TARGET_HAS_INSMOD     0
#define VELA_TARGET_HAS_DLOPEN     0

/* ---- Code symbol addresses (I-Bus XIP 0x0Cxxxxxx; Thumb bit | 1 applied by SDK wrappers) ---- */
#define VELA_ADDR_APP_LAUNCHER_ADD                       ((uintptr_t)0x0C2A47A0u)
#define VELA_ADDR_APP_LOOKUP                             ((uintptr_t)0x0C4467B4u)
#define VELA_ADDR_CLOSE                                  ((uintptr_t)0x0C37DBA4u)
#define VELA_ADDR_FREE                                   ((uintptr_t)0x0C0F0790u)
#define VELA_ADDR_LV_ARC_CREATE                          ((uintptr_t)0x0C258CFCu)
#define VELA_ADDR_LV_BTN_CREATE                          ((uintptr_t)0x0C258E0Cu)
#define VELA_ADDR_LV_IMAGE_CREATE                        ((uintptr_t)0x0C25EBA0u)
#define VELA_ADDR_LV_LABEL_CREATE                        ((uintptr_t)0x0C25EBBCu)
#define VELA_ADDR_LV_LABEL_SET_TEXT                      ((uintptr_t)0x0C263E08u)
#define VELA_ADDR_LV_OBJ_ADD_EVENT_CB                    ((uintptr_t)0x0C241158u)
#define VELA_ADDR_LV_OBJ_ALIGN                           ((uintptr_t)0x0C23AFE2u)
#define VELA_ADDR_LV_OBJ_CREATE                          ((uintptr_t)0x0C23F09Cu)
#define VELA_ADDR_LV_OBJ_SET_HEIGHT                      ((uintptr_t)0x0C23916Cu)
#define VELA_ADDR_LV_OBJ_SET_LOCAL_STYLE_PROP            ((uintptr_t)0x0C242E8Au)
#define VELA_ADDR_LV_OBJ_SET_SIZE                        ((uintptr_t)0x0C23AF58u)
#define VELA_ADDR_LV_OBJ_SET_STYLE_BG_COLOR              ((uintptr_t)0x0C242F3Au)
#define VELA_ADDR_LV_OBJ_SET_STYLE_BG_OPA                ((uintptr_t)0x0C242F4Au)
#define VELA_ADDR_LV_OBJ_SET_WIDTH                       ((uintptr_t)0x0C23913Au)
#define VELA_ADDR_LV_TIMER_CREATE                        ((uintptr_t)0x0C25A288u)
#define VELA_ADDR_LV_TIMER_DELETE                        ((uintptr_t)0x0C258698u)
#define VELA_ADDR_LVX_NOTIFICATION_INSERT_MESSAGE        ((uintptr_t)0x0C4F1F28u)
#define VELA_ADDR_MALLOC                                 ((uintptr_t)0x0C0F1170u)
#define VELA_ADDR_NSH_CMD_EXEC                           ((uintptr_t)0x0C1001BCu)
#define VELA_ADDR_OPEN                                   ((uintptr_t)0x0C37E30Cu)
#define VELA_ADDR_LSEEK                                  ((uintptr_t)0x0C37E1F4u)
#define VELA_ADDR_PM_APP_INSTALL                         ((uintptr_t)0x0C4497CCu)
#define VELA_ADDR_PM_APP_IS_HIDDEN                       ((uintptr_t)0x0C4465B0u)
#define VELA_ADDR_PM_APP_RECOVER                         ((uintptr_t)0x0C447514u)
#define VELA_ADDR_PM_APP_SET_HIDDEN                      ((uintptr_t)0x0C44745Cu)
#define VELA_ADDR_PM_APP_UNINSTALL                       ((uintptr_t)0x0C446564u)
#define VELA_ADDR_PM_APP_UNREGISTER                      ((uintptr_t)0x0C44998Cu)
#define VELA_ADDR_PM_APP_UPDATE_NOTIFY                   ((uintptr_t)0x0C447430u)
#define VELA_ADDR_PM_WIDGETS_ADD                         ((uintptr_t)0x0C4475D0u)
#define VELA_ADDR_PM_WIDGETS_REMOVE                      ((uintptr_t)0x0C446584u)
#define VELA_ADDR_READ                                   ((uintptr_t)0x0C37F458u)
#define VELA_ADDR_SCREEN_SESSION_RESTORE_DEFAULT         ((uintptr_t)0x0C44CC0Cu)
#define VELA_ADDR_SCREEN_SESSION_SET_AUTO_BRIGHTNESS     ((uintptr_t)0x0C44CD04u)
#define VELA_ADDR_SCREEN_SESSION_SET_BRIGHTNESS_VALUE    ((uintptr_t)0x0C44CD94u)
#define VELA_ADDR_SCREEN_SESSION_SET_FULL_POWER          ((uintptr_t)0x0C44CE14u)
#define VELA_ADDR_SCREEN_SESSION_SET_KEEPON              ((uintptr_t)0x0C44C800u)
#define VELA_ADDR_SCREEN_SESSION_SET_TOUCH_PALM          ((uintptr_t)0x0C44BD10u)
#define VELA_ADDR_SCREEN_SESSION_SET_WRIST_DROP          ((uintptr_t)0x0C44BCC4u)
#define VELA_ADDR_SCREEN_SESSION_START                   ((uintptr_t)0x0C44C9FCu)
#define VELA_ADDR_SCREEN_SESSION_STOP                    ((uintptr_t)0x0C44CA88u)
#define VELA_ADDR_SCREEN_SET_KEEPON                      ((uintptr_t)0x0C44C940u)
#define VELA_ADDR_SCREEN_TURN_OFF                        ((uintptr_t)0x0C44C990u)
#define VELA_ADDR_SCREEN_TURN_ON                         ((uintptr_t)0x0C44E76Cu)
#define VELA_ADDR_SNPRINTF                               ((uintptr_t)0x0C0E8350u)
#define VELA_ADDR_SYSLOG                                 ((uintptr_t)0x0C0EB0E8u)

/* ---- Firmware SRAM/data symbol addresses ---- */
#define VELA_ADDR_G_PACKAGEMANAGER_API                   ((uintptr_t)0x200A1DF0u)

#endif /* VELA_SYMBOLS_BAND9PRO_31190_H */
