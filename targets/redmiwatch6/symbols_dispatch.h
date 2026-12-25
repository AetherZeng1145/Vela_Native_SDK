#ifndef VELA_DISPATCH_REDMIWATCH6_H
#define VELA_DISPATCH_REDMIWATCH6_H
#if defined(VELA_FW_VERSION) && (VELA_FW_VERSION == 3100023)
#  include "fw_3.100.023/symbols.h"
#elif defined(VELA_FW_VERSION) && (VELA_FW_VERSION == 3100031)
#  include "fw_3.100.031/symbols.h"
#elif defined(VELA_FW_VERSION) && (VELA_FW_VERSION == 3100039)
#  include "fw_3.100.039/symbols.h"
#else
#  include "fw_3.100.043/symbols.h"
#endif
#endif /* VELA_DISPATCH_REDMIWATCH6_H */
