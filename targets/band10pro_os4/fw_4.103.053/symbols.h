#ifndef VELA_SYMBOLS_BAND10PRO_OS4_4103053_H
#define VELA_SYMBOLS_BAND10PRO_OS4_4103053_H

/* Capstone disassembly-verified (hardware_status: not_probed_on_device) symbols for
 * Xiaomi Smart Band 10 Pro OS4 (miwear.watch.p67cn) fw_4.103.053
 * (vela_ap.bin sha256=808c3c53...8ca13b1).
 * Chip: BES2700iMP (cortex-m33 / fpv5-sp-d16)
 * Loader: insmod (ET_REL) in NSH; Lua watchface os.execute is stripped on OS4.
 * ABI: Vela 4.103+ (app_abi_version = 5: miwear_app_v5_t 0x54B, miwear_page_v5_t 0xA8B,
 *      vela_notification_msg_t 0x70B).
 * Hot LVGL 9 setters & malloc/free are bound via verified Flash veneers (0x0C59xxxx).
 */

#include <stdint.h>

#define VELA_TARGET_NAME_STR       "Xiaomi Smart Band 10 Pro (OS4)"
#define VELA_TARGET_FW_STR         "4.103.053"
#define VELA_TARGET_CHIP_STR       "BES2700iMP"
#define VELA_TARGET_HAS_INSMOD     1
#define VELA_TARGET_HAS_DLOPEN     0

/* ---- Code symbol addresses (I-Bus 0x0Cxxxxxx; Thumb bit | 1 applied by SDK wrappers) ---- */
#define VELA_ADDR_APP_LOOKUP                             ((uintptr_t)0x0C8A3610u)
#define VELA_ADDR_FREE                                   ((uintptr_t)0x0C596B38u)
#define VELA_ADDR_LAUNCHER_DB_ADD_APP                    ((uintptr_t)0x0C6C6CFCu)
#define VELA_ADDR_LAUNCHER_GET_DB                        ((uintptr_t)0x0C6C6158u)
#define VELA_ADDR_LV_ARC_CREATE                          ((uintptr_t)0x0C17DE58u)
#define VELA_ADDR_LV_BAR_CREATE                          ((uintptr_t)0x0C1807D8u)
#define VELA_ADDR_LV_BTN_CREATE                          ((uintptr_t)0x0C180AD4u)
#define VELA_ADDR_LV_DISPLAY_GET_LAYER_TOP               ((uintptr_t)0x0C14498Cu)
#define VELA_ADDR_LV_IMAGE_CREATE                        ((uintptr_t)0x0C187664u)
#define VELA_ADDR_LV_LABEL_CREATE                        ((uintptr_t)0x0C188AC4u)
#define VELA_ADDR_LV_LABEL_SET_LONG_MODE                 ((uintptr_t)0x0C596CA0u)
#define VELA_ADDR_LV_LABEL_SET_TEXT                      ((uintptr_t)0x0C595C20u)
#define VELA_ADDR_LV_OBJ_ADD_EVENT_CB                    ((uintptr_t)0x0C595E50u)
#define VELA_ADDR_LV_OBJ_ADD_FLAG                        ((uintptr_t)0x0C596CF0u)
#define VELA_ADDR_LV_OBJ_ALIGN                           ((uintptr_t)0x0C597290u)
#define VELA_ADDR_LV_OBJ_ALIGN_TO                        ((uintptr_t)0x0C596AC8u)
#define VELA_ADDR_LV_OBJ_CLASS_CREATE_OBJ                ((uintptr_t)0x0C13D930u)
#define VELA_ADDR_LV_OBJ_CLASS_INIT_OBJ                  ((uintptr_t)0x0C13DA24u)
#define VELA_ADDR_LV_OBJ_CLEAR_FLAG                      ((uintptr_t)0x0C5964B8u)
#define VELA_ADDR_LV_OBJ_CREATE                          ((uintptr_t)0x0C13D528u)
#define VELA_ADDR_LV_OBJ_SET_HEIGHT                      ((uintptr_t)0x0C596670u)
#define VELA_ADDR_LV_OBJ_SET_LOCAL_STYLE_PROP            ((uintptr_t)0x0C596EE0u)
#define VELA_ADDR_LV_OBJ_SET_SIZE                        ((uintptr_t)0x0C596248u)
#define VELA_ADDR_LV_OBJ_SET_WIDTH                       ((uintptr_t)0x0C5964C0u)
#define VELA_ADDR_LV_SWITCH_CREATE                       ((uintptr_t)0x0C190E54u)
#define VELA_ADDR_LV_TIMER_CREATE                        ((uintptr_t)0x0C1791ECu)
#define VELA_ADDR_LV_TIMER_DELETE                        ((uintptr_t)0x0C179260u)
#define VELA_ADDR_LVX_NOTIFICATION_INSERT_MESSAGE        ((uintptr_t)0x0C8A2768u)
#define VELA_ADDR_MALLOC                                 ((uintptr_t)0x0C596660u)
#define VELA_ADDR_NSH_CMD_EXEC                           ((uintptr_t)0x0C20586Cu)
#define VELA_ADDR_NSH_CMD_INSMOD                         ((uintptr_t)0x0C208D7Cu)
#define VELA_ADDR_NSH_CMD_LSMOD                          ((uintptr_t)0x0C208E14u)
#define VELA_ADDR_NSH_CMD_RMMOD                          ((uintptr_t)0x0C208DBCu)
#define VELA_ADDR_PM_APP_INSTALL                         ((uintptr_t)0x0C8A4AD8u)
#define VELA_ADDR_PM_APP_IS_HIDDEN                       ((uintptr_t)0x0C8A426Cu)
#define VELA_ADDR_PM_APP_RECOVER                         ((uintptr_t)0x0C8A4CA4u)
#define VELA_ADDR_PM_APP_SET_HIDDEN                      ((uintptr_t)0x0C8A3604u)
#define VELA_ADDR_PM_APP_UNINSTALL                       ((uintptr_t)0x0C8A4DDCu)
#define VELA_ADDR_PM_APP_UNREGISTER                      ((uintptr_t)0x0C8A42B4u)
#define VELA_ADDR_PM_APP_UPDATE_NOTIFY                   ((uintptr_t)0x0C8A4224u)
#define VELA_ADDR_PM_WIDGETS_ADD                         ((uintptr_t)0x0C8A4438u)
#define VELA_ADDR_PM_WIDGETS_REMOVE                      ((uintptr_t)0x0C8A44FCu)
#define VELA_ADDR_SCREEN_SESSION_RESTORE_DEFAULT         ((uintptr_t)0x0C8D9F2Cu)
#define VELA_ADDR_SCREEN_SESSION_SET_BRIGHTNESS_VALUE    ((uintptr_t)0x0C8D9E74u)
#define VELA_ADDR_SCREEN_SESSION_SET_KEEPON              ((uintptr_t)0x0C8D9DB4u)
#define VELA_ADDR_SCREEN_SESSION_START                   ((uintptr_t)0x0C8D9B98u)
#define VELA_ADDR_SCREEN_SESSION_STOP                    ((uintptr_t)0x0C8D9C34u)
#define VELA_ADDR_SCREEN_SET_KEEPON                      ((uintptr_t)0x0C8DA378u)
#define VELA_ADDR_SCREEN_TURN_ON                         ((uintptr_t)0x0C8DA466u)
#define VELA_ADDR_SNPRINTF                               ((uintptr_t)0x0CA46938u)
#define VELA_ADDR_SYSLOG                                 ((uintptr_t)0x0CA4EF40u)
#define VELA_ADDR_WATCHFACE_DESTROY                      ((uintptr_t)0x0C8D2914u)
#define VELA_ADDR_WATCHFACE_RESET_WATCHFACE              ((uintptr_t)0x0C82C1BCu)

/* ---- Firmware D-Bus data symbol addresses ---- */
#define VELA_ADDR_G_PACKAGEMANAGER_API                   ((uintptr_t)0x200EB224u)
#define VELA_ADDR_ORB_META_SENSOR_ACCEL                  ((uintptr_t)0x2CD93E0Cu)

#endif /* VELA_SYMBOLS_BAND10PRO_OS4_4103053_H */
