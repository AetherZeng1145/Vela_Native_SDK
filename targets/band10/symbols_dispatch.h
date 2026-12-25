#ifndef VELA_DISPATCH_BAND10_H
#define VELA_DISPATCH_BAND10_H
#if defined(VELA_FW_VERSION) && (VELA_FW_VERSION == 3116 || VELA_FW_VERSION == 30116)
#  include "fw_3.1.16/symbols.h"
#elif defined(VELA_FW_VERSION) && (VELA_FW_VERSION == 3123 || VELA_FW_VERSION == 30123)
#  include "fw_3.1.23/symbols.h"
#elif defined(VELA_FW_VERSION) && (VELA_FW_VERSION == 3126 || VELA_FW_VERSION == 30126)
#  include "fw_3.1.26/symbols.h"
#elif defined(VELA_FW_VERSION) && (VELA_FW_VERSION == 3128 || VELA_FW_VERSION == 30128)
#  include "fw_3.1.28/symbols.h"
#else
#  include "fw_3.1.33/symbols.h"
#endif
#endif /* VELA_DISPATCH_BAND10_H */
