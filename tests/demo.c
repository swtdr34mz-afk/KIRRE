/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (KIRRE) */
/* The engine's tests: every factory patch played (a line, then a chord held), checked for silence, clipping, NaN and
 * the CPU it takes; every wave, filter, routing and effect; the matrix; the voice modes; MPE; the arpeggiator. Demo sounds as WAVs in out/.
 *   (cc -O2 -o demo demo.c ../dsp/[a-z]*.c -lm) && ./demo          ./demo --levels: the loudness of each (calibrate.sh) */
#include "../dsp/kr.h"
#include "../dsp/presets.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#if defined(__SSE__) || defined(__x86_64__)
#include <xmmintrin.h>
#endif

#define SR 48000
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { printf("FAIL: "); printf(__VA_ARGS__); printf("\n"); fails++; } } while (0)

static void wav(const char *path, const float *l, const float *r, int n)
{
    FILE *f = fopen(path, "wb");
    if (!f) return;
    int bytes = n * 4;
    int32_t hdr[11] = { 0x46464952, 36 + bytes, 0x45564157, 0x20746d66, 16, 0x00020001, SR, SR * 4, 0x00100004, 0x61746164, bytes };
    fwrite(hdr, 4, 11, f);
    for (int i = 0; i < n; i++) {
        int16_t s[2] = { (int16_t)lrintf(fmaxf(-1, fminf(1, l[i])) * 32767), (int16_t)lrintf(fmaxf(-1, fminf(1, r[i])) * 32767) };
        fwrite(s, 2, 2, f);
    }
    fclose(f);
}

static void load(kr_t *u, int preset)
{
    float v[KR_NPARAM];
    kr_legacy_values(preset, v);
    for (int i = 0; i < KR_NPARAM; i++) kr_param(u, i, v[i]);
}

typedef struct { float peak, rms; int nan; } stats_t;
static stats_t stats(const float *l, const float *r, int n)
{
    stats_t s = { 0, 0, 0 };
    double acc = 0;
    for (int i = 0; i < n; i++) {
        if (!isfinite(l[i]) || !isfinite(r[i])) { s.nan = 1; continue; }
        float a = fabsf(l[i]) > fabsf(r[i]) ? fabsf(l[i]) : fabsf(r[i]);
        if (a > s.peak) s.peak = a;
        acc += l[i] * l[i] + r[i] * r[i];
    }
    s.rms = (float)sqrt(acc / (2.0 * n));
    return s;
}
/* the loudness as heard: the loudest 0.4 s */
static float loud(const float *l, const float *r, int n)
{
    int w = SR * 2 / 5;
    double best = 0;
    for (int a = 0; a + w <= n; a += w / 4) {
        double acc = 0;
        for (int i = a; i < a + w; i++) acc += l[i] * l[i] + r[i] * r[i];
        if (acc > best) best = acc;
    }
    return (float)sqrt(best / (2.0 * w));
}

/* a line of eight notes, then a chord held (the wheel coming up), then the tails */
static int play(kr_t *u, float *l, float *r, int total)
{
    static const int line[] = { 45, 52, 57, 59, 60, 59, 57, 52 };
    int pos = 0, blk = 128;
    kr_transport(u, 128.0, 0.0, 0);
    while (pos < total) {
        float sec = (float)pos / SR;
        int idx = (int)(sec / 0.4f);
        float tb = (float)blk / SR;
        if (sec < 3.2f) {
            float in = fmodf(sec, 0.4f);
            if (in < tb) { if (idx > 0) kr_note_off(u, line[idx - 1]); kr_note_on(u, line[idx], 0.75f); }
        } else if (sec < 3.2f + tb) {
            kr_note_off(u, line[7]);
            kr_note_on(u, 57, 0.8f); kr_note_on(u, 60, 0.75f); kr_note_on(u, 64, 0.7f); kr_note_on(u, 69, 0.8f);
        } else if (sec < 6.5f) kr_modwheel(u, fminf(0.6f, (sec - 3.2f) / 4.0f));
        else if (sec < 6.5f + tb) { kr_note_off(u, 57); kr_note_off(u, 60); kr_note_off(u, 64); kr_note_off(u, 69); kr_modwheel(u, 0); }
        int m = total - pos < blk ? total - pos : blk;
        kr_render(u, l + pos, r + pos, m);
        pos += m;
    }
    return pos;
}

int main(int argc, char **argv)
{
    CHECK(KR_NPRESETS == 4, "factory: INIT + 3 SIGNATURE");
    int levels = argc > 1 && !strcmp(argv[1], "--levels");
#if defined(__SSE__) || defined(__x86_64__)
    _mm_setcsr(_mm_getcsr() | 0x8040);          /* (denormals flushed, as in the plugin) */
#endif
    const int N = SR * 9;
    float *l = malloc(sizeof(float) * N), *r = malloc(sizeof(float) * N);
    char path[256];
    double cpu_total = 0;
    printf("%-18s %-6s %8s %8s\n", "patch", "cat", "peak", "loud dB");
    for (int p = 0; p < KR_NLEGACY; p++) {
        kr_t *u = kr_new(SR);
        load(u, p);
        clock_t c0 = clock();
        play(u, l, r, N);
        double cpu = (double)(clock() - c0) / CLOCKS_PER_SEC;
        cpu_total += cpu;
        stats_t s = stats(l, r, N);
        if (levels) {
            /* (at AMP LEVEL 100: its correction is what this is for) */
            kr_t *w = kr_new(SR); load(w, p); kr_param(w, P_LEVEL, 100.0f / 127.0f);
            play(w, l, r, N);
            stats_t z = stats(l, r, N);
            printf("LEVEL \t%s\t%.2f\t%.4f\n", KR_LEGACY[p].name, 20 * log10f(loud(l, r, N) + 1e-9f), z.peak);
            kr_free(w);
        }
        printf("%-18s %-6s %8.3f %8.1f   (%.0f%% of real time)\n", KR_LEGACY[p].name, KR_LEGACY[p].category, s.peak,
               20 * log10f(loud(l, r, N) + 1e-9f), cpu / 9.0 * 100);
        CHECK(!s.nan, "%s: NaN", KR_LEGACY[p].name);
        CHECK(s.peak > 0.02f, "%s: (almost) silent: %.4f", KR_LEGACY[p].name, s.peak);
        CHECK(s.peak < 0.999f, "%s: at full scale: %.3f", KR_LEGACY[p].name, s.peak);
        snprintf(path, sizeof path, "out/%02d-%s.wav", p, KR_LEGACY[p].name);
        for (char *c = path + 4; *c; c++) if (*c == ' ' || *c == '/' || *c == '&') *c = '_';
        if (!levels) wav(path, l, r, N);
        kr_free(u);
    }
    printf("CPU: %.1f%% of one core (on average, at %d Hz)\n", cpu_total / (9.0 * KR_NLEGACY) * 100, SR);
    if (levels) { free(l); free(r); return 0; }

    /* every wave (both oscillators), every filter type in every routing, every distortion, chorus mode and the
       other effects at full: sound, no NaN, no blow-up */
    for (int w = 0; w < KR_NWAVE + NFT * 4 + NDT + NCM + 4; w++) {
        kr_t *u = kr_new(SR);
        load(u, 0);
        int k = w;
        if (k < KR_NWAVE) {
            kr_param(u, P_O1_SAW, 0); kr_param(u, P_O1_WLVL, 1.0f); kr_param(u, P_O1_WAVE, (float)k);
            kr_param(u, P_O2_WLVL, 0.8f); kr_param(u, P_O2_WAVE, (float)(KR_NWAVE - 1 - k)); kr_param(u, P_FM, 0.5f);
        } else if ((k -= KR_NWAVE) < NFT * 4) {
            kr_param(u, P_F1_TYPE, (float)(k % NFT)); kr_param(u, P_F2_TYPE, (float)((k + 2) % NFT));
            kr_param(u, P_F_ROUTE, (float)(k / NFT)); kr_param(u, P_F1_RES, 1.0f); kr_param(u, P_F2_RES, 1.0f);
            kr_param(u, P_F1_CUT, 0.5f); kr_param(u, P_F2_CUT, 0.6f); kr_param(u, P_DRIVE, 1.0f);
        } else if ((k -= NFT * 4) < NDT) {
            kr_param(u, P_DST_TYPE, (float)k); kr_param(u, P_DST_MIX, 1.0f); kr_param(u, P_DST_DRIVE, 1.0f); kr_param(u, P_DST_LEVEL, 1.0f);
        } else if ((k -= NDT) < NCM) {
            kr_param(u, P_CH_MODE, (float)k); kr_param(u, P_CH_MIX, 1.0f); kr_param(u, P_CH_FB, 1.0f); kr_param(u, P_CH_DEPTH, 1.0f);
        } else {
            k -= NCM;
            if (k == 0) { kr_param(u, P_DL_MIX, 1.0f); kr_param(u, P_DL_FB, 1.0f); kr_param(u, P_DL_SYNC, 0); kr_param(u, P_DL_TIME, 0.1f); }
            if (k == 1) { kr_param(u, P_RV_MIX, 1.0f); kr_param(u, P_RV_SIZE, 1.0f); kr_param(u, P_RV_DAMP, 0); kr_param(u, P_RV_DARK, 0); }
            if (k == 2) { kr_param(u, P_PH_MIX, 1.0f); kr_param(u, P_PH_FB, 1.0f); kr_param(u, P_FMT_GAIN, 1.0f); kr_param(u, P_FMT_DEPTH, 1.0f); }
            if (k == 3) { kr_param(u, P_MODE, MODE_HYPERSAW); kr_param(u, P_HS_SUB, 1); kr_param(u, P_DUAL, 1); kr_param(u, P_SYNC, 1);
                          kr_param(u, P_O2_PULSE, 1.0f); kr_param(u, P_S1_LEVEL, 1.0f); kr_param(u, P_S2_LEVEL, 1.0f); kr_param(u, P_AUX_LEVEL, 1.0f);
                          kr_param(u, P_EQ_LOW, 1.0f); kr_param(u, P_EQ_MID, 1.0f); kr_param(u, P_EQ_HIGH, 1.0f); kr_param(u, P_EQ_MID2, 0.0f); kr_param(u, P_EQ_MID2Q, 1.0f); kr_param(u, P_EQ_MIDQ, 0.0f); kr_param(u, P_EQ_LOWF, 1.0f); kr_param(u, P_EQ_HIGHF, 0.0f); }
        }
        kr_note_on(u, 36, 0.9f); kr_note_on(u, 60, 0.9f); kr_note_on(u, 67, 0.9f); kr_note_on(u, 96, 0.9f);
        kr_render(u, l, r, SR);
        kr_all_off(u);
        stats_t s = stats(l, r, SR);
        CHECK(!s.nan && s.peak > 0.02f && s.peak <= 1.0f, "wave/filter/fx %d: peak %.3f%s", w, s.peak, s.nan ? " NaN" : "");
        kr_free(u);
    }
    /* every modulation destination from every source, at full both ways */
    for (int d = 1; d < NMD; d++) {
        kr_t *u = kr_new(SR);
        load(u, 1);
        for (int k = 0; k < 6; k++) {
            kr_param(u, P_M1_SRC + 3 * k, (float)(1 + (d + k * 2) % (NMS - 1)));
            kr_param(u, P_M1_DST + 3 * k, (float)d);
            kr_param(u, P_M1_AMT + 3 * k, k & 1 ? 0.0f : 1.0f);
        }
        kr_modwheel(u, 1.0f); kr_pressure(u, 1.0f);
        kr_note_on(u, 48, 1.0f); kr_note_on(u, 72, 0.3f);
        kr_render(u, l, r, SR / 2);
        stats_t s = stats(l, r, SR / 2);
        CHECK(!s.nan && s.peak <= 1.0f, "mod destination %d: peak %.3f%s", d, s.peak, s.nan ? " NaN" : "");
        kr_free(u);
    }
    /* poly (32 voices), dual (16 keys), mono: chords of twelve; the voices let go */
    for (int mode = 0; mode < 3; mode++) {
        kr_t *u = kr_new(SR);
        load(u, 0);
        if (mode == 1) kr_param(u, P_DUAL, 1);
        if (mode == 2) kr_param(u, P_MONO, 1);
        for (int k = 0; k < 40; k++) kr_note_on(u, 36 + k * 2, 0.8f);
        kr_render(u, l, r, SR / 2);
        stats_t s = stats(l, r, SR / 2);
        CHECK(!s.nan && s.peak > 0.01f && s.peak <= 1.0f, "mode %d: peak %.3f", mode, s.peak);
        CHECK(kr_active(u) <= 32, "mode %d: %d voices (32 allowed)", mode, kr_active(u));
        if (mode == 2) CHECK(kr_active(u) == 1, "mono: %d voices", kr_active(u));
        if (mode == 1) CHECK(kr_active(u) == 32, "dual: %d voices (32: sixteen keys, two each)", kr_active(u));
        for (int k = 0; k < 40; k++) kr_note_off(u, 36 + k * 2);
        kr_render(u, l, r, SR * 3);
        CHECK(kr_active(u) == 0, "mode %d: still %d voices after the release", mode, kr_active(u));
        kr_free(u);
    }
    /* 32 voices, dual stereo filters, the hypersaw, all the effects: the CPU at its worst */
    {
        kr_t *u = kr_new(SR);
        load(u, 1);
        kr_param(u, P_F_ROUTE, FR_DUAL); kr_param(u, P_DUAL, 1);
        for (int k = 0; k < 16; k++) kr_note_on(u, 40 + k * 3, 0.8f);
        clock_t c0 = clock();
        kr_render(u, l, r, SR * 2);
        double cpu = (double)(clock() - c0) / CLOCKS_PER_SEC / 2.0 * 100.0;
        printf("32 voices (hypersaw, dual, dual stereo filters, effects): %.0f%% of one core\n", cpu);
        kr_free(u);
    }
    /* MPE: a note's own bend moves only it */
    {
        kr_t *u = kr_new(SR);
        load(u, 0);
        kr_param(u, P_MPE, 1);
        kr_note_on_ch(u, 2, 60, 0.8f); kr_note_on_ch(u, 3, 64, 0.8f);
        kr_ch_bend(u, 2, 12.0f); kr_ch_slide(u, 3, 1.0f); kr_ch_pressure(u, 3, 1.0f);
        kr_render(u, l, r, SR / 4);
        stats_t s = stats(l, r, SR / 4);
        CHECK(!s.nan && s.peak > 0.01f, "MPE: peak %.3f", s.peak);
        kr_note_off_ch(u, 2, 60); kr_note_off_ch(u, 3, 64);
        kr_render(u, l, r, SR * 2);
        CHECK(kr_active(u) == 0, "MPE: %d voices left", kr_active(u));
        kr_free(u);
    }
    /* the arpeggiator: steps at its rate, on its own (120 BPM) and with the host running */
    for (int run = 0; run < 2; run++) {
        kr_t *u = kr_new(SR);
        load(u, 0);
        kr_param(u, P_ARP_ON, 1); kr_param(u, P_ARP_DIV, AD_16);
        kr_param(u, P_ARP_SYNC, 0);
        kr_param(u, P_ARP_TEMPO, (120.0f - 58.0f) / 127.0f);
        if (run) kr_param(u, P_ARP_SYNC, 1);
        kr_note_on(u, 60, 0.8f); kr_note_on(u, 64, 0.8f); kr_note_on(u, 67, 0.8f);
        int steps = 0, last = -1, sounding = 0;
        for (int k = 0; k < SR / 64; k++) {
            kr_transport(u, run ? 120.0 : 0.0, run ? (double)k * 64 / SR * 2.0 : 0.0, run);
            kr_render(u, l, r, 64);
            int st = kr_arp_step(u); if (st != last) { steps++; last = st; }
            if (kr_active(u) > 0) sounding = 1;
        }
        CHECK(steps >= 7 && steps <= 9, "arp (%s): %d steps in a second at 120 BPM sixteenths (8)", run ? "host" : "own", steps);
        CHECK(sounding, "arp (%s): no sound", run ? "host" : "own");
        kr_free(u);
    }
    /* HOLD: the arpeggio runs on after the keys are up; HOLD off again - it stops */
    {
        kr_t *u = kr_new(SR);
        load(u, 0);
        kr_param(u, P_ARP_ON, 1); kr_param(u, P_ARP_HOLD, 1);
        kr_note_on(u, 60, 0.8f); kr_note_on(u, 64, 0.8f);
        kr_render(u, l, r, SR / 4);
        kr_note_off(u, 60); kr_note_off(u, 64);
        kr_render(u, l, r, SR / 2);
        int held = kr_active(u) > 0;
        kr_param(u, P_ARP_HOLD, 0);
        kr_render(u, l, r, SR * 3);
        int after = 0;
        for (int k = 0; k < 8; k++) { kr_render(u, l, r, SR / 8); if (kr_arp_step(u) >= 0 && kr_active(u) > 0) after = 1; }
        CHECK(held, "arp hold: nothing runs on after the keys are up");
        CHECK(!after, "arp hold off: the arpeggio still plays");
        kr_free(u);
    }
    /* HOLD on and off many times in a row - also HOLD pressed while the keys are still down: off always stops it */
    {
        kr_t *u = kr_new(SR);
        load(u, 0);
        kr_param(u, P_ARP_ON, 1);
        for (int c = 0; c < 6; c++) {
            int late = c & 1;                                   /* (odd rounds: HOLD pressed with the keys down) */
            if (!late) kr_param(u, P_ARP_HOLD, 1);
            kr_note_on(u, 60 + c, 0.8f); kr_note_on(u, 64 + c, 0.8f);
            kr_render(u, l, r, SR / 4);
            if (late) { kr_param(u, P_ARP_HOLD, 1); kr_render(u, l, r, SR / 8); }
            kr_note_off(u, 60 + c); kr_note_off(u, 64 + c);
            kr_render(u, l, r, SR / 2);
            int held = kr_active(u) > 0;
            kr_param(u, P_ARP_HOLD, 0);
            kr_render(u, l, r, SR * 3);
            int after = 0;
            for (int k = 0; k < 8; k++) { kr_render(u, l, r, SR / 8); if (kr_arp_step(u) >= 0 && kr_active(u) > 0) after = 1; }
            CHECK(held, "arp hold round %d: nothing runs on after the keys are up", c);
            CHECK(!after, "arp hold round %d (%s): HOLD off, the arpeggio still plays", c, late ? "HOLD after the keys" : "HOLD first");
        }
        kr_free(u);
    }
    /* CC 74: the cutoff moves around the knob, the knob stays */
    {
        kr_t *u = kr_new(SR);
        load(u, 0);
        kr_param(u, P_F1_CUT, 0.4f);
        kr_brightness(u, 1.0f);
        CHECK(fabsf(kr_get(u, P_F1_CUT) - 0.4f) < 1e-6f, "CC 74 moved the knob");
        kr_free(u);
    }
    free(l); free(r);
    /* the amp envelope's RELEASE all the way up: the note still sounds a second after the key (a release cut short
       was a bug in SUPER GEMEIN - this keeps it from coming back) */
    {
        kr_t *w = kr_new(SR); load(w, 0);
        kr_param(w, P_E1_S, 1.0f); kr_param(w, P_E1_R, 1.0f);
        static float l[SR], r[SR];
        kr_render(w, l, r, SR / 10);
        kr_note_on(w, 60, 0.8f);
        kr_render(w, l, r, SR / 2);
        kr_note_off(w, 60);
        kr_render(w, l, r, SR);                          /* one second after the key */
        kr_render(w, l, r, SR / 10);
        double s2 = 0; for (int k = 0; k < SR / 10; k++) s2 += l[k] * l[k] + r[k] * r[k];
        double rms = sqrt(s2 / (SR / 5));
        printf("release max: %.4f rms a second after the key\n", rms);
        CHECK(rms > 0.001, "EG 1 RELEASE at max: silent a second after the key (%.5f)", rms);
        kr_free(w);
    }
    /* a patch change while keys are held: letting go ends every note (a bug SCH1T had - Phillix, Discord). Compared
       with the same keys on the new patch alone, so a patch that rings on by design does not count */
    {
        static float hl[1024], hr[1024], hv[KR_NPARAM];
        for (int k = 0; k < KR_NLEGACY; k++) {
            int k2 = (k + 1) % KR_NLEGACY;
            double res[2];
            for (int pass = 0; pass < 2; pass++) {
                kr_t *w = kr_new(SR);
                kr_legacy_values(pass ? k2 : k, hv);
                for (int i = 0; i < KR_NPARAM; i++) kr_param(w, i, hv[i]);
                double s2 = 0;
                int total = SR / 10 + (pass ? 0 : SR / 10) + SR / 20 + SR * 12 + SR / 10;
                for (int t = 0, step = 0; t < total; step++) {
                    if (step == 0) { int M = SR / 10; while (M > 0) { int m = M > 1024 ? 1024 : M; kr_render(w, hl, hr, m); M -= m; t += m; } continue; }
                    if (step == 1) { kr_note_on(w, 60, 0.8f); kr_note_on(w, 64, 0.8f); int M = SR / 10; while (M > 0) { int m = M > 1024 ? 1024 : M; kr_render(w, hl, hr, m); M -= m; t += m; } continue; }
                    if (step == 2) {
                        if (!pass) { kr_legacy_values(k2, hv); for (int i = 0; i < KR_NPARAM; i++) kr_param(w, i, hv[i]); }
                        int M = SR / 20; while (M > 0) { int m = M > 1024 ? 1024 : M; kr_render(w, hl, hr, m); M -= m; t += m; }
                        kr_note_off(w, 60); kr_note_off(w, 64);
                        continue;
                    }
                    int m = total - t > 1024 ? 1024 : total - t;
                    kr_render(w, hl, hr, m);
                    t += m;
                    if (t > total - SR / 10)
                        for (int i = 0; i < m; i++) s2 += (double)hl[i] * hl[i] + (double)hr[i] * hr[i];
                }
                res[pass] = sqrt(s2 / (SR / 5));
                kr_free(w);
            }
            double a = res[0], b = res[1];
            char what[160];
            snprintf(what, sizeof what, "patch %d -> %d while keys are held: %.5f rms 12 s after the keys (%.5f without the change)", k, k2, a, b);
            if (a > b * 2.0 + 1e-4) printf("FAIL held %s\n", what);
            CHECK(a <= b * 2.0 + 1e-4, "%s", what);
        }
    }
    printf(fails ? "%d FAILED\n" : "all good\n", fails);
    #define NOTE(n_) kr_note_on(w, n_, 0.9f)
    /* crackle and NaN check (as pluginval does): every parameter at random, presets and automation; a NaN fails */
    {
        unsigned seed = 0x1234567u;
        #define RNDU() (seed = seed * 1664525u + 1013904223u, (float)(seed >> 8) / 16777216.0f)
        #define RNDV(p_) (kr_param_info(p_)->count > 1 ? (float)(int)(RNDU() * kr_param_info(p_)->count * 0.999f) : RNDU())
        int nanAt = -1;
        static float fl[64], fr[64], pv[KR_NPARAM];
        for (int it = 0; it < 120; it++) {
            kr_t *w = kr_new(48000.0f);
            kr_legacy_values(it % KR_NLEGACY, pv);
            for (int i = 0; i < KR_NPARAM; i++) kr_param(w, i, it >= 30 ? RNDV(i) : pv[i]);
            NOTE(48); NOTE(55); NOTE(60); NOTE(64);
            for (int b = 0; b < 48000 / 64; b++) {
                if (b > 100 && (b % 4) == 0) { int k = (int)(RNDU() * KR_NPARAM) % KR_NPARAM; kr_param(w, k, RNDV(k)); }
                kr_render(w, fl, fr, 64);
                for (int i = 0; i < 64; i++)
                    if ((!isfinite(fl[i]) || !isfinite(fr[i])) && nanAt < 0) nanAt = it;
            }
            kr_free(w);
        }
        if (nanAt >= 0) { printf("FAIL: fuzz: NaN or infinity (run %d)\n", nanAt); fails++; }
        #undef RNDU
        #undef RNDV
    }
    /* clicks: a switch while a chord sounds (a wave, the effects in and out, a cutoff jump). Measured as the hiss of
       the change (the 2nd difference's energy in 1.3 ms windows) in its first 15 ms against the sound's usual (the
       brighter of before and after, or a quarter of its loudest burst before) - a click stands out */
    {
        struct { const char *what; int p; float from, to; } evs[] = {
            {"DRIVE", P_DRIVE, 0.0f, 1.0f}, {"DIST DRIVE", P_DST_DRIVE, 0.0f, 1.0f},
            {"WAVE", P_O1_WAVE, 0.0f, 1.0f},
            {"PH_MIX IN", P_PH_MIX, 0.0f, 0.8f},
            {"PH_MIX OUT", P_PH_MIX, 0.8f, 0.0f},
            {"CH_MIX IN", P_CH_MIX, 0.0f, 0.8f},
            {"CH_MIX OUT", P_CH_MIX, 0.8f, 0.0f},
            {"DL_MIX IN", P_DL_MIX, 0.0f, 0.8f},
            {"DL_MIX OUT", P_DL_MIX, 0.8f, 0.0f},
            {"RV_MIX IN", P_RV_MIX, 0.0f, 0.8f},
            {"RV_MIX OUT", P_RV_MIX, 0.8f, 0.0f},
            {"CUTOFF jump", P_F1_CUT, 1.0f, 0.5f}
        };
        static float cl[48000], cr[48000], pv[KR_NPARAM];
        float worst = 0.0f;
        const char *worstWhat = "";
        for (unsigned e = 0; e < sizeof evs / sizeof evs[0]; e++) {
            kr_t *w = kr_new(48000.0f);
            kr_legacy_values(0, pv);
            pv[evs[e].p] = evs[e].from;
            for (int i = 0; i < KR_NPARAM; i++) kr_param(w, i, pv[i]);
            NOTE(48); NOTE(55); NOTE(60);
            const int W = 64;
            #define HF(w_) ({ double s_ = 0; for (int i_ = (w_) * W + 2; i_ < ((w_) + 1) * W; i_++) { float a_ = cl[i_] - 2 * cl[i_ - 1] + cl[i_ - 2], b_ = cr[i_] - 2 * cr[i_ - 1] + cr[i_ - 2]; s_ += a_ * a_ + b_ * b_; } s_; })
            for (int k = 0; k < 24000; k += 1000) kr_render(w, cl, cr, 1000);
            kr_render(w, cl, cr, 1777);
            double bef[64]; int nb = 0;
            for (int q = 0; q < 1777 / W; q++) bef[nb++] = HF(q);
            kr_param(w, evs[e].p, evs[e].to);
            kr_render(w, cl, cr, 4800);
            double burst = 0, aft[64]; int na = 0;
            for (int q = 0; q < 720 / W + 1; q++) if (HF(q) > burst) burst = HF(q);
            for (int q = 1440 / W; q < 3840 / W; q++) aft[na++] = HF(q);
            #undef HF
            /* the medians */
            for (int i = 0; i < nb; i++) for (int j = i + 1; j < nb; j++) if (bef[j] < bef[i]) { double t = bef[i]; bef[i] = bef[j]; bef[j] = t; }
            for (int i = 0; i < na; i++) for (int j = i + 1; j < na; j++) if (aft[j] < aft[i]) { double t = aft[i]; aft[i] = aft[j]; aft[j] = t; }
            double usual = (bef[nb / 2] > aft[na / 2] ? bef[nb / 2] : aft[na / 2]) + 1e-9;
            if (bef[nb - 1] / 4 > usual) usual = bef[nb - 1] / 4;
            if (aft[na - 1] / 4 > usual) usual = aft[na - 1] / 4;   /* (a driven wave's own edges, after) */   /* (a sharp low wave has a burst every period: a click must stand out of those) */
            float ratio = (float)(burst / usual);
            printf("  click %-16s %.1f x\n", evs[e].what, ratio);
            if (ratio > worst) { worst = ratio; worstWhat = evs[e].what; }
            kr_free(w);
        }
        printf("  clicks: worst %s %.1f x the sound's usual hiss\n", worstWhat, worst);
        if (worst >= 20.0f) { printf("FAIL: a click: %s, %.1f x the sound's usual hiss\n", worstWhat, worst); fails++; }
    }
    #undef NOTE

    /* VCM: off, the sound is exactly as before; on, the voices differ (and stay the same each time) */
    {
        const int n_ = 24000;
        float *a = malloc(sizeof(float) * n_), *b = malloc(sizeof(float) * n_), *c = malloc(sizeof(float) * n_), *rr = malloc(sizeof(float) * n_);
        for (int k = 0; k < 3; k++) {
            kr_t *w = kr_new(SR);
            
            if (k) kr_vcm(w, 1.0f);
            kr_note_on(w, 60, 0.8f);
            kr_note_on(w, 64, 0.8f);
            kr_note_on(w, 67, 0.8f);
            float *o = k == 0 ? a : k == 1 ? b : c;
            for (int i = 0; i < n_; i += 256) kr_render(w, o + i, rr + i, n_ - i < 256 ? n_ - i : 256);
            kr_free(w);
        }
        double d_on = 0, d_again = 0;
        for (int i = 0; i < n_; i++) { d_on += fabs((double)a[i] - b[i]); d_again += fabs((double)b[i] - c[i]); }
        printf("  VCM: off vs on %.3f, on vs on again %.6f\n", d_on, d_again);
        if (!(d_on > 0.5)) { printf("FAIL: VCM: turning it on changed nothing\n"); fails++; }
        if (!(d_again < 1e-6)) { printf("FAIL: VCM: the same voice sounded different the second time\n"); fails++; }
        free(a); free(b); free(c); free(rr);
    }
    /* a note-off on another channel than the note-on, a note begun on two channels: no note rings on; with MPE the same
     * key on two channels stays two notes */
    {
        static float cl[256], cr[256];
        for (int t = 0; t < 4; t++) {
            kr_t *w = kr_new(SR); load(w, 0);
            kr_note_on_ch(w, t == 0 ? 5 : t == 3 ? 2 : 1, 60, 0.8f);
            if (t == 1 || t == 3) kr_note_on_ch(w, t == 3 ? 3 : 2, 60, 0.8f);
            for (int i = 0; i < 100; i++) kr_render(w, cl, cr, 256);
            kr_note_off_any(w, t == 3 ? 3 : t == 2 ? 7 : 1, 60, t >= 2);
            for (int i = 0; i < 4000; i++) kr_render(w, cl, cr, 256);
            const int left = kr_active(w), okc = t == 3 ? left > 0 : left == 0;
            char what[120];
            snprintf(what, sizeof what, "note-off on another channel, case %d: %d voices left", t, left);
            printf("  %s\n", what);
            if (!okc) { printf("FAIL: %s\n", what); fails++; }
            kr_free(w);
        }
    }
    return fails ? 1 : 0;
}
