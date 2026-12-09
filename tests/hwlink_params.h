/* KIRRE's parameters as tests/hwlink_test.cpp asks for them */
#pragma once
#include "../dsp/kr.h"
inline int nparams() { return KR_NPARAM; }
inline bool isChoice(int p) { return kr_param_info(p)->kind == PK_CHOICE; }
inline bool isSwitch(int p) { return kr_param_info(p)->kind == PK_SWITCH; }
inline int choices(int p) { return isSwitch(p) ? 2 : kr_param_info(p)->count; }
