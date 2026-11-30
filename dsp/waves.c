/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (KIRRE) */
/* The 128 single-cycle waves of the WAVE oscillators, in eight families of sixteen: BASIC, ANALOG, FM, OVERTONE, VOCAL,
 * DIGITAL, ORGAN, METAL. Each is drawn once (a cycle of 2048 points), taken apart into its harmonics and built again as
 * nine tables of 1024 points, each with fewer harmonics than the last - the oscillator reads the one that has none
 * above the Nyquist frequency at the pitch it plays (no aliasing). All made at the start, about 5 MB. */
#include "kr.h"
#include "waves.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define DEF 2048                             /* a wave as drawn */
#define PI_D 3.14159265358979

float kr_wt[KR_NWAVE][KR_WT_LEVELS][KR_WT_N + 1];
static volatile int ready = 0;

static double sine(double t) { return sin(2.0 * PI_D * t); }
static double frac(double t) { return t - floor(t); }

/* drawn by harmonics: n of them, amp(h) and their phases (0: sine) */
static void additive(double *x, int n, const double *amp, const double *ph)
{
    for (int i = 0; i < DEF; i++) {
        double t = (double)i / DEF, s = 0;
        for (int h = 1; h <= n; h++) if (amp[h] != 0.0) s += amp[h] * sin(2.0 * PI_D * h * t + (ph ? ph[h] : 0.0));
        x[i] = s;
    }
}

static uint32_t rs = 0x5EED1234u;
static double rnd(void) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return (double)(rs >> 8) / 16777216.0; }

/* ------------------------------------------------------------------------------- the waves --- */
static void draw(int w, double *x)
{
    const int fam = w / 16, k = w % 16;
    double amp[257], ph[257];
    memset(amp, 0, sizeof amp); memset(ph, 0, sizeof ph);
    switch (fam) {
    case 0: /* BASIC: the shapes everyone knows */
        for (int i = 0; i < DEF; i++) {
            double t = (double)i / DEF, y = 0;
            switch (k) {
            case 0: y = sine(t); break;
            case 1: y = 1.0 - 4.0 * fabs(frac(t + 0.25) - 0.5); break;
            case 2: y = 1.0 - 2.0 * t; break;
            case 3: y = t < 0.5 ? 1 : -1; break;
            case 4: y = t < 0.33 ? 1 : -1; break;
            case 5: y = t < 0.2 ? 1 : -1; break;
            case 6: y = t < 0.1 ? 1 : -1; break;
            case 7: y = t < 0.5 ? sine(t) : 0; break;
            case 8: y = fabs(sine(t)) * 2.0 - 1.0; break;
            case 9: y = sine(t) + 0.5 * sine(2 * t); break;
            case 10: y = sine(t) + 0.4 * sine(3 * t); break;
            case 11: y = 0.5 * (1.0 - 2.0 * t) + 0.7 * sine(t); break;
            case 12: { double tr = 1.0 - 4.0 * fabs(frac(t + 0.25) - 0.5); y = fmax(-0.6, fmin(0.6, tr * 1.6)); break; }
            case 13: { double u = 2.0 * t - 1.0; y = 1.0 - 2.0 * u * u; break; }
            case 14: { double s = sine(t); y = s * s * s; break; }
            default: y = 1.0 - 2.0 * floor(t * 8.0) / 7.0; break;
            }
            x[i] = y;
        }
        break;
    case 1: /* ANALOG: saws and pulses as circuits make them - synced, rounded, driven */
        for (int i = 0; i < DEF; i++) {
            double t = (double)i / DEF, y = 0;
            if (k < 6) { double r = 1.5 + 0.5 * k; y = (1.0 - 2.0 * frac(t * r)) * (1.0 - 0.3 * t); }
            else if (k < 10) { double g = 1.5 + 1.5 * (k - 6); y = tanh((1.0 - 2.0 * t) * g) / tanh(g); }
            else if (k < 13) { double pw = 0.5 - 0.12 * (k - 10); double s = t < pw ? 1 : -1; y = tanh(3.0 * s * (1.0 - 0.6 * (t < pw ? t / pw : (t - pw) / (1 - pw)))); }
            else { double r = 2.0 + (k - 13); y = 1.0 - 4.0 * fabs(frac(t * r + 0.25) - 0.5); y *= 1.0 - t * 0.5; }
            x[i] = y;
        }
        break;
    case 2: { /* FM: two operators, the ratio and the index stepping */
        double ratio = 1.0 + (double)(k % 4), index = 0.7 + 1.1 * (double)(k / 4);
        if (k >= 12) ratio = (double)(k - 9) * 2.0 - 1.0;          /* (odd ratios: hollow) */
        for (int i = 0; i < DEF; i++) {
            double t = (double)i / DEF;
            x[i] = sin(2.0 * PI_D * t + index * sin(2.0 * PI_D * ratio * t + (k & 1 ? 0.0 : 0.5 * index * sin(2.0 * PI_D * t))));
        }
        break;
    }
    case 3: /* OVERTONE: harmonics on their own and in rows */
        for (int h = 1; h <= 64; h++) {
            double a = 0;
            switch (k) {
            case 0: a = (h & 1) ? 1.0 / h : 0; break;
            case 1: a = 1.0 / sqrt((double)h); break;
            case 2: a = (h & 1) ? 1.0 / (h * h) * 4 : 0; break;
            case 3: a = h <= 8 ? 1.0 : 0; break;
            case 4: a = h <= 16 ? 1.0 / h : 0; break;
            case 5: a = (h == 1) ? 1 : (h == 3 || h == 5) ? 0.6 : 0; break;
            case 6: a = (h == 1) ? 1 : (h == 2) ? 0.7 : (h == 4) ? 0.5 : (h == 8) ? 0.35 : 0; break;
            case 7: a = h == 1 ? 1 : exp(-0.5 * pow((h - 6.0) / 1.5, 2.0)); break;
            case 8: a = h == 1 ? 1 : exp(-0.5 * pow((h - 12.0) / 2.5, 2.0)); break;
            case 9: a = h == 1 ? 0.8 : exp(-0.5 * pow((h - 24.0) / 4.0, 2.0)); break;
            case 10: a = (h % 3 == 0) ? 0 : 1.0 / h; break;
            case 11: a = (h % 4 == 1) ? 1.0 / sqrt((double)h) : 0; break;
            case 12: a = 1.0 / h * (1.0 + 0.8 * sin(h * 0.9)); break;
            case 13: a = h <= 32 ? 1.0 / pow((double)h, 0.3) * ((h & 1) ? 1 : 0.2) : 0; break;
            case 14: a = (h == 1 || h == 2 || h == 3 || h == 5 || h == 7 || h == 11 || h == 13) ? 1.0 / sqrt((double)h) : 0; break;
            default: a = (h & (h - 1)) == 0 ? 1.0 : 0; break;       /* the octaves */
            }
            amp[h] = a;
            ph[h] = (k == 12 || k == 13) ? rnd() * 6.283 : 0.0;
        }
        additive(x, 64, amp, ph);
        break;
    case 4: { /* VOCAL: a voice at 110 Hz through the formants of a vowel (A E I O U, and the ways between them) */
        static const double F[16][3] = {
            { 800, 1150, 2900 }, { 700, 1250, 2650 }, { 400, 1600, 2700 }, { 350, 1700, 2700 }, { 270, 2140, 2950 },
            { 300, 2300, 3000 }, { 450, 800, 2830 }, { 400, 750, 2400 }, { 325, 700, 2530 }, { 300, 600, 2350 },
            { 640, 1190, 2390 }, { 500, 1500, 2500 }, { 600, 1040, 2250 }, { 250, 1750, 2600 }, { 550, 950, 2400 },
            { 360, 1300, 2300 } };
        const double f0 = 110.0;
        for (int h = 1; h <= 128; h++) {
            double f = f0 * h, a = 0;
            for (int q = 0; q < 3; q++) {
                double bw = 60.0 + 40.0 * q;
                a += (q == 0 ? 1.0 : q == 1 ? 0.6 : 0.25) * exp(-0.5 * pow((f - F[k][q]) / bw, 2.0));
            }
            amp[h] = a / sqrt((double)h) + 0.02 / h;
            ph[h] = (h & 1) ? 0.0 : PI_D * 0.5;
        }
        additive(x, 128, amp, ph);
        break;
    }
    case 5: /* DIGITAL: what a few bits and a little arithmetic do to a sine */
        rs = 0xD161u + (uint32_t)k * 977u;
        for (int i = 0; i < DEF; i++) {
            double t = (double)i / DEF, y = 0;
            if (k < 4) { double lv = (double)(2 << k); y = floor(sine(t) * lv + 0.5) / lv; }
            else if (k < 8) { double g = 1.5 + (k - 4) * 1.6; double s = sine(t) * g; y = s - 2.0 * floor((s + 1.0) * 0.5); }
            else if (k < 11) { double r = (double)(k - 6); y = sine(t) * sine(t * r) + 0.3 * sine(t * (r + 1)); }
            else if (k < 13) { int b = (int)floor(t * 16.0); y = ((b * (k == 11 ? 5 : 11)) % 16) / 7.5 - 1.0; }
            else { double g = 2.0 + (k - 13) * 2.5; double s = sine(t) * g; for (int q = 0; q < 6 && (s > 1 || s < -1); q++) s = s > 1 ? 2 - s : -2 - s; y = s; }
            x[i] = y;
        }
        break;
    case 6: { /* ORGAN: drawbars (16' as the fundamental: 8' the 2nd harmonic, 5 1/3' the 3rd ...) */
        static const int H[9] = { 1, 3, 2, 4, 6, 8, 10, 12, 16 };
        static const char *const R[16] = { "888000000", "808000000", "888800000", "868000000", "800008000", "888888888",
                                           "006876000", "880000008", "838000000", "008080800", "860000400", "888600000",
                                           "807000600", "008888000", "400800080", "888000888" };
        for (int d = 0; d < 9; d++) { int lv = R[k][d] - '0'; if (lv) amp[H[d]] += pow(10.0, (lv - 8) * 3.0 / 20.0); }
        additive(x, 16, amp, 0);
        break;
    }
    default: { /* METAL: high ratios, sparse partials - bells and gongs, as near as one cycle gets */
        if (k < 8) {
            double ratio = 3.0 + k, index = 1.2 + 0.35 * k;
            for (int i = 0; i < DEF; i++) { double t = (double)i / DEF; x[i] = sin(2.0 * PI_D * t + index * sin(2.0 * PI_D * ratio * t)); }
        } else {
            static const int P[8][5] = { { 1, 5, 11, 17, 23 }, { 1, 7, 13, 19, 29 }, { 2, 5, 9, 14, 21 }, { 1, 4, 9, 16, 25 },
                                         { 3, 7, 13, 21, 31 }, { 1, 6, 15, 28, 45 }, { 2, 3, 11, 17, 41 }, { 1, 9, 19, 37, 53 } };
            for (int q = 0; q < 5; q++) { amp[P[k - 8][q]] = 1.0 / (1.0 + q * 0.6); ph[P[k - 8][q]] = q * 1.1; }
            additive(x, 64, amp, ph);
        }
        break;
    }
    }
}

/* --------------------------------------------------------------------------------- tables --- */
void kr_tables_init(void)
{
    if (ready) return;
    double *x = (double *)malloc(sizeof(double) * DEF);
    double *ca = (double *)malloc(sizeof(double) * DEF), *sa = (double *)malloc(sizeof(double) * DEF);
    double *tc = (double *)malloc(sizeof(double) * KR_WT_N), *ts = (double *)malloc(sizeof(double) * KR_WT_N);
    double *acc = (double *)malloc(sizeof(double) * KR_WT_N);
    for (int i = 0; i < DEF; i++) { ca[i] = cos(2.0 * PI_D * i / DEF); sa[i] = sin(2.0 * PI_D * i / DEF); }
    for (int i = 0; i < KR_WT_N; i++) { tc[i] = cos(2.0 * PI_D * i / KR_WT_N); ts[i] = sin(2.0 * PI_D * i / KR_WT_N); }
    static double a[KR_WT_H + 1], b[KR_WT_H + 1];
    for (int w = 0; w < KR_NWAVE; w++) {
        draw(w, x);
        /* its harmonics */
        for (int h = 1; h <= KR_WT_H; h++) {
            double re = 0, im = 0;
            for (int i = 0, j = 0; i < DEF; i++, j = (j + h) & (DEF - 1)) { re += x[i] * ca[j]; im += x[i] * sa[j]; }
            a[h] = re * 2.0 / DEF; b[h] = im * 2.0 / DEF;
        }
        /* the levels: all of them, then half, a quarter ... (each one the last with the upper half taken away) */
        double peak = 0;
        for (int L = 0; L < KR_WT_LEVELS; L++) {
            int top = KR_WT_H >> L;
            for (int i = 0; i < KR_WT_N; i++) acc[i] = 0;
            for (int h = 1; h <= top; h++) {
                if (a[h] == 0.0 && b[h] == 0.0) continue;
                /* (the upper octave of each level faded out: no edge in the spectrum) */
                double g = h > top / 2 && L < KR_WT_LEVELS - 1 ? 1.0 - (double)(h - top / 2) / (double)(top / 2 + 1) * 0.5 : 1.0;
                for (int i = 0, j = 0; i < KR_WT_N; i++, j = (j + h) & (KR_WT_N - 1)) acc[i] += g * (a[h] * tc[j] + b[h] * ts[j]);
            }
            if (L == 0) for (int i = 0; i < KR_WT_N; i++) if (fabs(acc[i]) > peak) peak = fabs(acc[i]);
            float norm = peak > 1e-9 ? (float)(0.95 / peak) : 0.0f;
            for (int i = 0; i < KR_WT_N; i++) kr_wt[w][L][i] = (float)acc[i] * norm;
            kr_wt[w][L][KR_WT_N] = kr_wt[w][L][0];
        }
    }
    free(x); free(ca); free(sa); free(tc); free(ts); free(acc);
    ready = 1;
}

void kr_wave_shape(int w, float *out, int n)
{
    kr_tables_init();
    if (w < 0) w = 0;
    if (w >= KR_NWAVE) w = KR_NWAVE - 1;
    for (int i = 0; i < n; i++) {
        float p = (float)i / (float)n * KR_WT_N;
        int a = (int)p; float f = p - (float)a;
        const float *t = kr_wt[w][1];
        out[i] = t[a] + (t[a + 1] - t[a]) * f;
    }
}
