/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (KIRRE) */
/* The effects, in a fixed order as on the Kyra: EQ (low shelf, a sweepable mid, high shelf) -> FORMANT -> DISTORTION
 * (soft / hard rectifier, bit crusher I / II, gnasher; its rolloff, mix, level) -> PHASER (six stages) -> CHORUS /
 * FLANGER / DOUBLER / SLAPBACK -> DELAY (stereo / ping-pong / pong-ping, its own right time, mono) -> REVERB -> a limiter. The EQ: a low shelf, two
 * sweepable bands with their Q, a high shelf, each band's frequency free; the reverb: stereo in, diffused, eight lines
 * that each wander a little and diffuse again inside the loop - dense and soft. Each reads its parameters straight
 * from the patch's; one whose mix is at zero costs nothing. */
#pragma once
#include "swtd_delay.h"

typedef struct { float b0, b1, b2, a1, a2, z1, z2; } kr_bq_t;

#define KR_RV_LINES 8
typedef struct {
    float sr;
    /* EQ */
    kr_bq_t eq[4][2]; float eq_last[10];
    /* formant */
    float fs[2][2][2], fph;
    /* distortion */
    float dlp[2], dhold[2], dcnt, ddc_x[2], ddc_y[2], xmix_s;
    /* phaser */
    float pap[2][6], pfb[2], pph, pmix_s;
    /* chorus */
    float *cb[2]; int cbn, cbw; float cph, cfb[2], cmix_s;
    /* delay */
    swtd_delay_t dl; float dmix_s;   /* the shared delay (swtd-common) */
    /* reverb */
    float *pre[2]; int pren, prew;
    float *ap[8]; int apn[8], apw[8];                     /* the input's diffusers: four each side */
    float *ln[KR_RV_LINES]; int lnn[KR_RV_LINES], lnw[KR_RV_LINES]; float lnl[KR_RV_LINES];
    float *la[KR_RV_LINES]; int lan[KR_RV_LINES], law[KR_RV_LINES];   /* a diffuser inside each line */
    float lph[KR_RV_LINES], lsn[KR_RV_LINES], lcs[KR_RV_LINES];   /* each line's own slow wander (a turning pointer) */
    float rlp[2], rhp[2], rph, rmix_s;
    /* the limiter */
    float lim;
} kr_fx_t;

int kr_fx_init(kr_fx_t *f, float sr);              /* 0: no memory */
void kr_fx_free(kr_fx_t *f);
void kr_fx_clear(kr_fx_t *f);
/* pv: the patch's parameters; bpm the tempo (synced delay); l, r in place */
void kr_fx_run(kr_fx_t *f, const float *pv, float bpm, float *l, float *r, int n);
