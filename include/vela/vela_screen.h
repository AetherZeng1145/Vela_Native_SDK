#ifndef VELA_SCREEN_H
#define VELA_SCREEN_H

#include "vela_types.h"
#include "vela_platform.h"

typedef struct screen_session screen_session_t;

typedef int         (*vela_screen_turn_on_t)(const char *tag, int param);
typedef const char *(*vela_screen_turn_off_t)(const char *tag);
typedef const char *(*vela_screen_set_keepon_t)(const char *tag, int enable);
typedef int         (*vela_screen_toggle_keepon_duration_t)(const char *tag, int duration);

typedef int (*vela_screen_session_start_t)(screen_session_t *session, int auto_stop);
typedef int (*vela_screen_session_stop_t)(screen_session_t *session);
typedef int (*vela_screen_session_set_int_t)(screen_session_t *session, int val);

#if defined(VELA_SIMULATOR)
#  define screen_turn_on                      vela_sim_screen_turn_on
#  define screen_turn_off                     vela_sim_screen_turn_off
#  define screen_set_keepon                   vela_sim_screen_set_keepon
#else
#  ifdef VELA_ADDR_SCREEN_TURN_ON
#    define screen_turn_on                      VELA_THUMB_FN(vela_screen_turn_on_t, VELA_ADDR_SCREEN_TURN_ON)
#  endif
#  ifdef VELA_ADDR_SCREEN_TURN_OFF
#    define screen_turn_off                     VELA_THUMB_FN(vela_screen_turn_off_t, VELA_ADDR_SCREEN_TURN_OFF)
#  endif
#  ifdef VELA_ADDR_SCREEN_SET_KEEPON
#    define screen_set_keepon                   VELA_THUMB_FN(vela_screen_set_keepon_t, VELA_ADDR_SCREEN_SET_KEEPON)
#  endif
#  ifdef VELA_ADDR_SCREEN_TOGGLE_KEEPON_DURATION
#    define screen_toggle_keepon_duration       VELA_THUMB_FN(vela_screen_toggle_keepon_duration_t, VELA_ADDR_SCREEN_TOGGLE_KEEPON_DURATION)
#  endif
#  ifdef VELA_ADDR_SCREEN_SESSION_START
#    define screen_session_start                VELA_THUMB_FN(vela_screen_session_start_t, VELA_ADDR_SCREEN_SESSION_START)
#  endif
#  ifdef VELA_ADDR_SCREEN_SESSION_STOP
#    define screen_session_stop                 VELA_THUMB_FN(vela_screen_session_stop_t, VELA_ADDR_SCREEN_SESSION_STOP)
#  endif
#  ifdef VELA_ADDR_SCREEN_SESSION_RESTORE_DEFAULT
#    define screen_session_restore_default      VELA_THUMB_FN(vela_screen_session_stop_t, VELA_ADDR_SCREEN_SESSION_RESTORE_DEFAULT)
#  endif
#  ifdef VELA_ADDR_SCREEN_SESSION_SET_BRIGHTNESS_VALUE
#    define screen_session_set_brightness_value VELA_THUMB_FN(vela_screen_session_set_int_t, VELA_ADDR_SCREEN_SESSION_SET_BRIGHTNESS_VALUE)
#  endif
#  ifdef VELA_ADDR_SCREEN_SESSION_SET_KEEPON
#    define screen_session_set_keepon           VELA_THUMB_FN(vela_screen_session_set_int_t, VELA_ADDR_SCREEN_SESSION_SET_KEEPON)
#  endif
#endif

#endif /* VELA_SCREEN_H */
