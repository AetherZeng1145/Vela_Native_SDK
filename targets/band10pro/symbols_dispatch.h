#ifndef VELA_DISPATCH_BAND10PRO_H
#define VELA_DISPATCH_BAND10PRO_H
#if defined(VELA_FW_VERSION) && (VELA_FW_VERSION == 3101021)
#  include "fw_3.101.021/symbols.h"
#elif defined(VELA_FW_VERSION) && (VELA_FW_VERSION == 3101028)
#  include "fw_3.101.028/symbols.h"
#elif defined(VELA_FW_VERSION) && (VELA_FW_VERSION == 3101036)
#  include "fw_3.101.036/symbols.h"
#else
#  include "fw_3.101.043/symbols.h"
#endif
#endif /* VELA_DISPATCH_BAND10PRO_H */
