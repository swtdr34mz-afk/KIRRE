/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (KIRRE) */
/* The factory patches (made by tools/make_presets.py). */
#pragma once
#include "kr.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct { const char *name, *category; } kr_preset_t;
extern const kr_preset_t KR_PRESETS[];
extern const int KR_NPRESETS;                 /* INIT PATCH + three SIGNATURE sounds */
extern const kr_preset_t KR_LEGACY[];                /* the old bank (Legacy folder, MPC, tests) */
extern const int KR_NLEGACY;
void kr_legacy_values(int i, float *v);
void kr_preset_values(int i, float *v);   /* all KR_NPARAM values of patch i (INIT's for what it does not set) */

#ifdef __cplusplus
}
#endif
