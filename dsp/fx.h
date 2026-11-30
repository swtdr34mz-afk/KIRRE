/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (KIRRE) */
/* The effects, in a fixed order as on the Kyra: EQ (low shelf, a sweepable mid, high shelf) -> FORMANT -> DISTORTION
 * (soft / hard rectifier, bit crusher I / II, gnasher; its rolloff, mix, level) -> PHASER (six stages) -> CHORUS /
 * FLANGER / DOUBLER / SLAPBACK -> DELAY (stereo or ping-pong) -> REVERB -> a limiter. Each reads its parameters straight
 * from the patch's; one whose mix is at zero costs nothing. */
#pragma once

typedef struct { float b0, b1, b2, a1, a2, z1, z2; } kr_bq_t;

#define KR_RV_LINES 8
typedef struct {
    float sr;
    /* EQ */
    kr_bq_t eq[3][2]; float eq_last[4];
    /* formant */
    float fs[2][2][2], fph;
    /* distortion */
    float dlp[2], dhold[2], dcnt, ddc_x[2], ddc_y[2], xmix_s;
    /* phaser */
    float pap[2][6], pfb[2], pph, pmix_s;
    /* chorus */
    float *cb[2]; int cbn, cbw; float cph, cfb[2], cmix_s;
    /* delay */
    float *db[2]; int dbn, dbw; float dtime, dlpf[2], dmix_s;
    /* reverb */
    float *pre; int pren, prew;
    float *ap[4]; int apn[4], apw[4];
    float *ln[KR_RV_LINES]; int lnn[KR_RV_LINES], lnw[KR_RV_LINES]; float lnl[KR_RV_LINES];
    float rlp[2], rph, rmix_s;
    /* the limiter */
    float lim;
} kr_fx_t;

int kr_fx_init(kr_fx_t *f, float sr);              /* 0: no memory */
void kr_fx_free(kr_fx_t *f);
void kr_fx_clear(kr_fx_t *f);
/* pv: the patch's parameters; bpm the tempo (synced delay); l, r in place */
void kr_fx_run(kr_fx_t *f, const float *pv, float bpm, float *l, float *r, int n);
