#ifndef VELA_PLATFORM_H
#define VELA_PLATFORM_H

/* Top-level target & firmware symbol dispatcher.
 * Select your target via CMake (`-DVELA_TARGET=band10pro`) or compiler flag
 * (`-DVELA_TARGET_BAND10PRO=1`).
 */

#if defined(VELA_SIMULATOR)
#  include "vela_sim_bridge.h"
#elif defined(VELA_TARGET_BAND9PRO_3175)
#  include "band9pro_3175/symbols_dispatch.h"
#elif defined(VELA_TARGET_BAND9PRO)
#  include "band9pro/symbols_dispatch.h"
#elif defined(VELA_TARGET_BAND10)
#  include "band10/symbols_dispatch.h"
#elif defined(VELA_TARGET_BAND10PRO_OS4)
#  include "band10pro_os4/symbols_dispatch.h"
#elif defined(VELA_TARGET_BAND10PRO)
#  include "band10pro/symbols_dispatch.h"
#elif defined(VELA_TARGET_BAND11)
#  include "band11/symbols_dispatch.h"
#elif defined(VELA_TARGET_REDMIWATCH5)
#  include "redmiwatch5/symbols_dispatch.h"
#elif defined(VELA_TARGET_REDMIWATCH6)
#  include "redmiwatch6/symbols_dispatch.h"
#else
#  error "No Vela target defined! Pass -DVELA_TARGET_<DEVICE>=1 (e.g. -DVELA_TARGET_BAND10PRO=1)."
#endif

#endif /* VELA_PLATFORM_H */
