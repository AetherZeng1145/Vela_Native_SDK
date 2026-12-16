#ifndef VELA_TYPES_H
#define VELA_TYPES_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

/* Thumb-2 indirect function call helper: forces bit 0 (Thumb state) for BLX. */
#define VELA_THUMB_FN(fn_type, addr)   ((fn_type)((uintptr_t)(addr) | (uintptr_t)1u))
#define VELA_DATA_PTR(ptr_type, addr)  ((ptr_type)(uintptr_t)(addr))

/* NuttX module lifecycle attributes */
#if defined(VELA_SIMULATOR)
#  define VELA_MODULE_INIT
#  define VELA_MODULE_EXIT
#  define VELA_USED
#else
#  define VELA_MODULE_INIT  __attribute__((used, visibility("default")))
#  define VELA_MODULE_EXIT  __attribute__((used))
#  define VELA_USED         __attribute__((used))
#endif

#ifndef VELA_SCREEN_W
#  define VELA_SCREEN_W 336
#endif

#ifndef VELA_SCREEN_H
#  define VELA_SCREEN_H 480
#endif

/* NuttX mod_info_s (32-bit ARM ABI, passed to e_entry by insmod/modlib_insert) */
typedef int (*vela_mod_uninit_t)(void *arg);

typedef struct vela_mod_info_s {
    vela_mod_uninit_t uninitializer;
    void             *arg;
    const void       *exports;
    int               nexports;
} vela_mod_info_t;

#if !defined(VELA_SIMULATOR)
_Static_assert(sizeof(vela_mod_info_t) == 16, "vela_mod_info_t must be 16 bytes");
#endif

/* ============================================================================
 * VELA_DEFINE_MODULE(init_fn, exit_fn)
 *
 * Clean, idempotent module lifecycle macro for BOTH ARM NuttX `insmod` and
 * Windows PC Simulator:
 *   - Avoids `.init_array` + `e_entry` double-invocation on NuttX
 *   - Registers `uninitializer` directly into `modinfo` for clean `rmmod`
 *   - Keeps `.rel.dyn` relocation count at ZERO on self-contained PIC modules
 *
 * Signature expected for user callbacks:
 *   static int  my_init(void);
 *   static void my_exit(void);
 * ============================================================================ */
#if defined(VELA_SIMULATOR)
#  define VELA_DEFINE_MODULE(init_fn, exit_fn)          \
    int module_initialize(void)                         \
    {                                                   \
        return (init_fn)();                             \
    }                                                   \
    void module_uninitialize(void)                      \
    {                                                   \
        (exit_fn)();                                    \
    }
#else
/* NuttX `modlib_insert` executes `.init_array` constructors on `insmod` and
 * `.fini_array` destructors on `rmmod` for ET_REL / ET_DYN modules. */
#  define VELA_DEFINE_MODULE(init_fn, exit_fn)          \
    static bool _vela_mod_initialized = false;          \
    __attribute__((constructor, used))                  \
    int module_initialize(void)                         \
    {                                                   \
        if (_vela_mod_initialized) {                    \
            return 0;                                   \
        }                                               \
        _vela_mod_initialized = true;                   \
        return (init_fn)();                             \
    }                                                   \
    __attribute__((destructor, used))                   \
    static void _vela_mod_uninitialize(void)            \
    {                                                   \
        if (_vela_mod_initialized) {                    \
            _vela_mod_initialized = false;              \
            (exit_fn)();                                \
        }                                               \
    }
#endif

#endif /* VELA_TYPES_H */
