/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (KIRRE) */
/* The wave tables (waves.c): kr_wt[wave][level][i], level 0 with 256 harmonics, each next one half as many. */
#pragma once
#include "kr.h"

#define KR_WT_N 1024
#define KR_WT_H 256
#define KR_WT_LEVELS 9
extern float kr_wt[KR_NWAVE][KR_WT_LEVELS][KR_WT_N + 1];

/* the level to read at a phase increment (cycles per sample): the first with no harmonic past ~0.45 */
static inline int kr_wt_level(float inc)
{
    float top = 0.45f / (inc > 1e-6f ? inc : 1e-6f);
    int L = 0, h = KR_WT_H;
    while (L < KR_WT_LEVELS - 1 && (float)h > top) { h >>= 1; L++; }
    return L;
}
static inline float kr_wt_read(const float *t, float ph)
{
    float p = ph * (float)KR_WT_N;
    int a = (int)p;
    if (a >= KR_WT_N) a = KR_WT_N - 1;
    float f = p - (float)a;
    return t[a] + (t[a + 1] - t[a]) * f;
}
