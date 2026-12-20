#ifndef VELA_SDK_H
#define VELA_SDK_H

/* Master single-header include for Xiaomi Vela Native APP SDK */

#include "vela_types.h"
#include "vela_platform.h"
#include "vela_sys.h"
#include "vela_lvgl.h"
#include "vela_app.h"
#include "vela_screen.h"
#include "vela_notify.h"
#include "vela_sensor.h"

/* Unified feature-availability macros (valid on BOTH ARM firmware & PC Simulator) */
#if defined(VELA_SIMULATOR) || defined(VELA_ADDR_SYSLOG)
#  define VELA_HAS_SYSLOG 1
#endif
#if defined(VELA_SIMULATOR) || defined(VELA_ADDR_SNPRINTF)
#  define VELA_HAS_SNPRINTF 1
#endif
#if defined(VELA_SIMULATOR) || (defined(VELA_ADDR_LV_TIMER_CREATE) && defined(VELA_ADDR_LV_TIMER_DELETE))
#  define VELA_HAS_LV_TIMER 1
#endif
#if defined(VELA_SIMULATOR) || (defined(VELA_ADDR_LV_OBJ_CREATE) && defined(VELA_ADDR_LV_LABEL_CREATE))
#  define VELA_HAS_LVGL_UI 1
#endif
#if defined(VELA_SIMULATOR) || defined(VELA_ADDR_LV_BTN_CREATE)
#  define VELA_HAS_LV_BTN 1
#endif
#if defined(VELA_SIMULATOR) || defined(VELA_ADDR_LV_OBJ_SET_STYLE_BG_COLOR) || defined(VELA_ADDR_LV_OBJ_SET_LOCAL_STYLE_PROP)
#  define VELA_HAS_LV_STYLE 1
#endif
#if defined(VELA_SIMULATOR) || defined(VELA_ADDR_LV_OBJ_ADD_EVENT_CB)
#  define VELA_HAS_LV_EVENTS 1
#endif
#if defined(VELA_SIMULATOR) || defined(VELA_ADDR_LVX_NOTIFICATION_INSERT_MESSAGE)
#  define VELA_HAS_NOTIFY 1
#endif

#endif /* VELA_SDK_H */
