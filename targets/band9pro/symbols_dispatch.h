#ifndef VELA_DISPATCH_BAND9PRO_H
#define VELA_DISPATCH_BAND9PRO_H
#if defined(VELA_FW_VERSION) && (VELA_FW_VERSION == 31171 || VELA_FW_VERSION == 301171)
#  include "fw_3.1.171/symbols.h"
#elif defined(VELA_FW_VERSION) && (VELA_FW_VERSION == 31175 || VELA_FW_VERSION == 301175)
#  include "../band9pro_3175/fw_3.1.175/symbols.h"
#elif defined(VELA_FW_VERSION) && (VELA_FW_VERSION == 31187 || VELA_FW_VERSION == 301187)
#  include "fw_3.1.187/symbols.h"
#else
#  include "fw_3.1.190/symbols.h"
#endif
#endif /* VELA_DISPATCH_BAND9PRO_H */
