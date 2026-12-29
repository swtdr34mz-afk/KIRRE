/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (KIRRE) */
/* The engine: voices (two oscillator groups with their subs, the hypersaw, two ladder filters, three envelopes, three
 * LFOs, the modulation matrix), DUAL mode, MPE, the arpeggiator, the effects. */
#include "swtd_vcm.h"
#include "EnvReach.h"
#include "kr.h"
#include "fx.h"
#include "waves.h"
#include <math.h>
#include "swtd_out.h"
#include <stdlib.h>
#include <string.h>
#ifndef RES_TOP_CUT
#define RES_TOP_CUT 0.4f
#endif

#define TWO_PI 6.28318530718f
#define PI_F 3.14159265359f
#define CHUNK 16                         /* samples between the modulation's updates */

typedef struct { int stage; float lvl; } env_t;      /* 0 idle, 1 attack, 2 decay, 3 sustain, 4 release */
typedef struct { float s[4]; } ladder_t;

typedef struct {
    int on, gate, note, ch, held_by_pedal, side;
    unsigned age;
    float vel, rnd_note, det, pan_off;   /* det: cents (dual), pan_off: -1..1 (dual) */
    float pitch, target;                 /* semitones (glide) */
    float ph1, ph2, phs1, phs2, hs[6], hss[2];
    ladder_t f1, f2r;                    /* f2r: filter 2 (or the right side's) */
    float nhp[2];                        /* the noise's high pass (two poles) */
    env_t e1, e2, e3;
    float lph[3], lsa[3], lsb[3], lval[3];
    float since;                         /* seconds since the key (the LFOs' delay) */
    float mbend, mpress, mslide;         /* MPE: its own */
    float gain;                          /* the amp (smoothed across a chunk) */
    float pl, pr;                        /* its pan's gains (smoothed) */
    uint32_t rnd;
} voice_t;

typedef struct { float gate[16], vel[16]; } pattern_t;

struct kr {
    swtd_vcm_card_t vcm[KR_MAXVOICE];   /* VCM: each voice its own small, fixed character */
    float vcm_amt;
    float sr, v[KR_NPARAM];
    float tg[KR_NPARAM], s1[KR_NPARAM];   /* the knobs' targets and the first of two smoothing stages (v: the second) */
    int sm_live;                         /* (rendering: knobs glide from now on) */
    voice_t vo[KR_MAXVOICE];
    int nvoice;
    unsigned clock;
    /* playing */
    float bend, wheel, press, bright;
    float chbend[17], chpress[17], chslide[17];
    int sustain;
    int stack[128], stack_ch[128], nstack;   /* the keys held (in order) for mono */
    float stack_vel[128];
    float last_pitch;
    /* LFOs (their mono phase) */
    float gph[3], gsa[3], gsb[3], gval[3];
    uint32_t rnd;
    /* tempo */
    double bpm, ppq; int playing;
    /* arpeggiator */
    int arp_notes[128]; float arp_vel[128]; int arp_n;
    int arp_latched, arp_keys_down;
    double arp_t;
    int arp_step, arp_pos, arp_dir, arp_shown;
    int arp_cur[32], arp_ncur;
    double arp_off_at; int arp_sounding;
    double last_ppq; int was_playing;
    /* effects */
    kr_fx_t fx;
    float out_level, overload_t;
    swtd_out_t ostage; float ostage_sr;  /* the output stage (swtd_out.h, as OBERBUERGERMEISTER's) */
    unsigned char kcount[16 * 128];   /* how often a key is down: a DAW may start a note again before ending it */
    unsigned kagain[16 * 128];   /* when it came again (the old note-off follows at once, in a DAW) */
    unsigned keyclock;
};

/* ----------------------------------------------------------------------------------- helpers --- */
static inline float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
static inline float u(const kr_t *s, int p) { return s->v[p]; }
static inline float bp(const kr_t *s, int p) { return kr_bip(s->v[p]); }
static inline int ch(const kr_t *s, int p) { return (int)lrintf(s->v[p]); }
static inline float frand(uint32_t *r) { *r ^= *r << 13; *r ^= *r >> 17; *r ^= *r << 5; return (float)(*r >> 8) / 16777216.0f; }
static inline float sgnsq(float x) { return x * fabsf(x); }
static inline float fast_tanh(float x)
{
    if (x > 3.0f) return 1.0f;
    if (x < -3.0f) return -1.0f;
    float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}
static inline float n2f(float n) { return 440.0f * exp2f((n - 69.0f) / 12.0f); }
static float env_time(float v) { return 0.0005f + 12.0f * v * v * v; }           /* 0.5 ms .. 12 s */
static inline float wrap1(float t) { return t - floorf(t); }

static inline float blep(float t, float dt)
{
    if (t < dt) { float x = t / dt; return x + x - x * x - 1.0f; }
    if (t > 1.0f - dt) { float x = (t - 1.0f) / dt; return x * x + x + x + 1.0f; }
    return 0.0f;
}
static inline float saw_bl(float t, float dt) { return 1.0f - 2.0f * t + blep(t, dt); }
static inline float sqr_bl(float t, float dt, float pw)
{
    float y = t < pw ? 1.0f : -1.0f;
    y += blep(t, dt);
    float t2 = t - pw; if (t2 < 0) t2 += 1.0f;
    y -= blep(t2, dt);
    return y - (2.0f * pw - 1.0f);      /* (no DC: a narrow pulse or a 25 % sub no longer thumps at the note's start) */
}
/* (a triangle with its corners rounded by integrating the square) */
static inline float tri_bl(float t) { return 1.0f - 4.0f * fabsf(t - 0.5f); }

/* ------------------------------------------------------------------------------- the patterns --- */
#define G1 { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 }
static const pattern_t PATTERNS[KR_NPATTERN] = {
    { G1, G1 },
    { G1, { 1, .6f, .6f, .6f, 1, .6f, .6f, .6f, 1, .6f, .6f, .6f, 1, .6f, .6f, .6f } },
    { G1, { 1, .6f, .6f, 1, .6f, .6f, 1, .6f, 1, .6f, .6f, 1, .6f, .6f, 1, .6f } },
    { { 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1 }, G1 },
    { { 1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 0, 1 }, { 1, .6f, 0, .8f, 1, .6f, 0, .8f, 1, .6f, 0, .8f, 1, .6f, 0, .8f } },
    { { 1, 0, 1, 1, 0, 1, 1, 0, 1, 0, 1, 1, 0, 1, 1, 0 }, G1 },
    { { 1, 0, 0, 1, 0, 0, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0 }, G1 },
    { { 1, 0, 0, 1, 0, 0, 1, 0, 0, 0, 1, 0, 1, 0, 0, 0 }, { 1, 0, 0, .8f, 0, 0, 1, 0, 0, 0, .8f, 0, 1, 0, 0, 0 } },
    { { 1, .5f, 1, 0, 1, .5f, 0, 1, 1, .5f, 1, 0, 1, 0, 1, .5f }, G1 },
    { { 1, 1, 1, 1, 0, 0, 1, 0, 1, 1, 0, 1, 0, 1, 1, 0 }, G1 },
    { { 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 1, .6f, .6f, 1, .6f, .6f, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { G1, { 1, .5f, .75f, .5f, 1, .5f, .75f, .5f, 1, .5f, .75f, .5f, 1, .5f, .75f, .5f } },
    { { 1, 0, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1 }, { 1, 0, .6f, .8f, 1, 0, .6f, .8f, 1, 0, .6f, .8f, 1, 0, .6f, .8f } },
    { { 1, 0, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 0, 1, 0 }, G1 },
    { G1, { 1, .45f, .55f, .65f, .75f, .85f, .95f, .5f, 1, .45f, .55f, .65f, .75f, .85f, .95f, .5f } },
    { G1, G1 },                                                     /* (Random Velo: the velocities rolled) */
};
#undef G1
static const float DIV_BEATS[NAD] = { 1.0f, 0.5f, 1.0f / 3.0f, 0.25f, 1.0f / 6.0f, 0.125f };

/* ------------------------------------------------------------------------------------- setup --- */
static const int VOICES[] = { 8, 16, 24, 32 };

kr_t *kr_new(float sr)
{
    kr_tables_init();
    kr_t *s = (kr_t *)calloc(1, sizeof(kr_t));
    if (!s) return 0;
    for (int p = 0; p < KR_NPARAM; p++) s->v[p] = kr_param_info(p)->def;
    for (int i_ = 0; i_ < KR_NPARAM; i_++) s->tg[i_] = s->s1[i_] = s->v[i_];
    s->rnd = 0x9E3779B9u;
    s->bright = 0.5f;
    for (int c = 0; c < 17; c++) s->chslide[c] = 0.5f;
    s->nvoice = 32;
    s->last_pitch = 60;
    for (int i = 0; i < KR_MAXVOICE; i++) s->vo[i].rnd = 0x1234567u * (uint32_t)(i + 1);
    if (!kr_fx_init(&s->fx, sr)) { free(s); return 0; }
    kr_set_rate(s, sr);
    swtd_vcm_make(s->vcm, KR_MAXVOICE, 1, swtd_vcm_seed("kirre"), 0.0f);
    return s;
}

void kr_free(kr_t *s)
{
    if (!s) return;
    kr_fx_free(&s->fx);
    free(s);
}

void kr_set_rate(kr_t *s, float sr)
{
    if (sr < 8000.0f) sr = 44100.0f;
    if (sr != s->sr) { kr_fx_free(&s->fx); kr_fx_init(&s->fx, sr); }
    s->sr = sr;
    for (int i = 0; i < KR_MAXVOICE; i++) { uint32_t r = s->vo[i].rnd; memset(&s->vo[i], 0, sizeof(voice_t)); s->vo[i].rnd = r; }
    s->arp_n = 0; s->arp_sounding = 0; s->nstack = 0;
    kr_fx_clear(&s->fx);
}

static void voice_release(kr_t *s, voice_t *v);

/* knobs glide (two stages of 12 ms): a host's automation in big blocks and a knob's steps make no stairs, no zipper;
   choices and switches jump */
static int sm_ok(int p)
{
    int k = kr_param_info(p)->kind;
    return (k == PK_UNI || k == PK_BI);
}
static void sm_set(kr_t *s, int p, float x)
{
    s->tg[p] = x;
    if (!s->sm_live || !sm_ok(p)) s->v[p] = s->s1[p] = x;
}
static void sm_run(kr_t *s, int m)
{
    s->sm_live = 1;
    const float k = 1.0f - expf(-(float)m / (0.012f * s->sr));
    for (int p = 0; p < KR_NPARAM; p++) {
        float t = s->tg[p];
        if (s->v[p] == t && s->s1[p] == t) continue;
        s->s1[p] += (t - s->s1[p]) * k;
        s->v[p] += (s->s1[p] - s->v[p]) * k;
        if (fabsf(s->v[p] - t) < 1e-6f && fabsf(s->s1[p] - t) < 1e-6f) s->v[p] = s->s1[p] = t;
    }
}

static void arp_note_off(kr_t *s);
void kr_param(kr_t *s, int p, float v)
{
    if (p < 0 || p >= KR_NPARAM) return;
    float m = kr_param_max(p);
    sm_set(s, p, clampf(v, 0.0f, m));
    if (p == P_VOICES) {
        int n = VOICES[ch(s, P_VOICES)];
        for (int i = n; i < KR_MAXVOICE; i++) s->vo[i].on = 0;
        s->nvoice = n;
    }
    if (p == P_ARP_HOLD && s->v[p] >= 0.5f && s->arp_n > 0)
        s->arp_latched = 1;                  /* (HOLD pressed while keys are down: it holds them too) */
    if (p == P_ARP_HOLD && s->v[p] < 0.5f && (s->arp_latched || s->arp_n > 0)) {
        /* (HOLD off: what it held lets go - with no key down the arpeggio stops, as on the hardware) */
        s->arp_latched = 0;
        if (s->arp_keys_down == 0) {
            arp_note_off(s);
            for (int i = 0; i < s->nvoice; i++) if (s->vo[i].gate) voice_release(s, &s->vo[i]);
            s->arp_n = 0;
        }
    }
    if (p == P_ARP_ON && s->v[p] < 0.5f) {
        /* (the arpeggiator off: its notes stop) */
        for (int i = 0; i < s->nvoice; i++) if (s->vo[i].gate) voice_release(s, &s->vo[i]);
        s->arp_sounding = 0; s->arp_latched = 0; s->arp_n = 0; s->arp_ncur = 0;
    }
}
float kr_get(const kr_t *s, int p) { return p >= 0 && p < KR_NPARAM ? s->tg[p] : 0.0f; }

void kr_transport(kr_t *s, double bpm, double ppq, int playing) { s->bpm = bpm; s->ppq = ppq; s->playing = playing; }

float kr_tempo(const kr_t *s)
{
    if (ch(s, P_ARP_SYNC) && s->bpm > 0) return (float)s->bpm;
    if (s->bpm > 0 && !ch(s, P_ARP_ON)) return (float)s->bpm;
    return kr_tempo_of(u(s, P_ARP_TEMPO));
}

/* -------------------------------------------------------------------------------- envelopes --- */
static void env_gate(env_t *e) { e->stage = 1; }
/* slope: the sustain level's own movement while held (level per second, + up / - down) */
static inline float env_tick(env_t *e, float a, float d, float sus, float r, float slope, float dt)
{
    switch (e->stage) {
    case 1:
        e->lvl += dt / a;
        if (e->lvl >= 1.0f) { e->lvl = 1.0f; e->stage = 2; }
        break;
    case 2: {
        float c = expf(-dt * 5.0f / d);
        e->lvl = sus + (e->lvl - sus) * c;
        if (fabsf(e->lvl - sus) < 1e-4f) { e->lvl = sus; e->stage = 3; }
        break;
    }
    case 3: e->lvl = clampf(e->lvl + slope * dt, 0.0f, 1.0f); break;
    case 4: {
        float c = expf(-dt * 5.0f / r);
        e->lvl *= c;
        if (e->lvl < 1e-5f) { e->lvl = 0; e->stage = 0; }
        break;
    }
    default: e->lvl = 0;
    }
    return e->lvl;
}
static float slope_rate(float b)
{
    if (fabsf(b) < 0.01f) return 0.0f;
    float m = 1.0f - fabsf(b);
    return (b > 0 ? 1.0f : -1.0f) / (60.0f * m * m + 0.5f);
}

/* -------------------------------------------------------------------------------------- LFOs --- */
static float lfo_rate(const kr_t *s, int l)
{
    static const int RATE[3] = { P_L1_RATE, P_L2_RATE, P_L3_RATE }, SYNC[3] = { P_L1_SYNC, P_L2_SYNC, P_L3_SYNC };
    int sy = ch(s, SYNC[l]);
    if (sy > 0) return kr_tempo(s) / 60.0f / KR_SYNC_BEATS[sy];
    return kr_lfo_rate_hz(u(s, RATE[l]));
}
static inline float lfo_shape(int shape, float t, float sa, float sb)
{
    switch (shape) {
    case 0: return sinf(TWO_PI * t);
    case 1: return 1.0f - 4.0f * fabsf(wrap1(t + 0.25f) - 0.5f);
    case 2: return 2.0f * t - 1.0f;
    case 3: return 1.0f - 2.0f * t;
    case 4: return t < 0.5f ? 1.0f : -1.0f;
    case 5: return t < 0.25f ? 1.0f : -1.0f;
    case 6: return sa;
    case 7: { float k = 0.5f - 0.5f * cosf(PI_F * t); return sa + (sb - sa) * k; }
    case 8: return 2.0f * (expf(3.0f * t) - 1.0f) / (expf(3.0f) - 1.0f) - 1.0f;
    case 9: return 2.0f * (expf(3.0f * (1.0f - t)) - 1.0f) / (expf(3.0f) - 1.0f) - 1.0f;
    case 10: return floorf(t * 4.0f) / 1.5f - 1.0f;
    case 11: return floorf(t * 8.0f) / 3.5f - 1.0f;
    case 12: return 2.0f * fabsf(sinf(PI_F * t)) - 1.0f;
    case 13: return (sinf(TWO_PI * t) + 0.45f * sinf(3.0f * TWO_PI * t)) * 0.8f;
    case 14: return clampf(3.0f * (1.0f - 4.0f * fabsf(wrap1(t + 0.25f) - 0.5f)), -1.0f, 1.0f);
    default: return sinf(TWO_PI * t) * (0.6f + 0.4f * sinf(TWO_PI * 3.0f * t));
    }
}
float kr_lfo_shape_at(int shape, float t)
{
    static const float R[9] = { 0.6f, -0.4f, 0.9f, -0.8f, 0.2f, -0.1f, 0.7f, -0.6f, 0.6f };
    float k = t * 8.0f; int a = (int)k;
    if (a > 7) a = 7;
    if (shape == 7) return lfo_shape(7, k - (float)a, R[a], R[a + 1]);
    return lfo_shape(shape, wrap1(t), R[a], R[a + 1]);
}
static const int LSHAPE_P[3] = { P_L1_SHAPE, P_L2_SHAPE, P_L3_SHAPE };
static const int LMODE_P[3] = { P_L1_MODE, P_L2_MODE, P_L3_MODE };
static const int LSYNC_P[3] = { P_L1_SYNC, P_L2_SYNC, P_L3_SYNC };

static void lfo_run(kr_t *s, int n)
{
    float dt = (float)n / s->sr;
    for (int l = 0; l < 3; l++) {
        float prev = s->gph[l];
        int sy = ch(s, LSYNC_P[l]);
        if (sy > 0 && s->playing && s->bpm > 0) s->gph[l] = (float)fmod(s->ppq / KR_SYNC_BEATS[sy], 1.0);
        else s->gph[l] = wrap1(s->gph[l] + lfo_rate(s, l) * dt);
        if (s->gph[l] < prev) { s->gsa[l] = s->gsb[l]; s->gsb[l] = frand(&s->rnd) * 2.0f - 1.0f; }
        s->gval[l] = lfo_shape(ch(s, LSHAPE_P[l]), s->gph[l], s->gsa[l], s->gsb[l]);
    }
}

/* ------------------------------------------------------------------------------ the filters --- */
/* a ladder (four one-pole stages, zero-delay feedback), its taps mixed for LP / BP / HP at 2 or 4 poles */
typedef struct { float G, k, comp; float m[5]; } ladder_c;
static void ladder_coef(ladder_c *c, int type, float fc, float res, float sr)
{
    float g = tanf(PI_F * clampf(fc, 10.0f, sr * 0.45f) / sr);
    c->G = g / (1.0f + g);
    c->k = 4.1f * res * res * (type <= FT_LP24 ? 1.0f : 0.9f);
    {   /* the resonance gives out towards the very top, as an analogue filter's does: no piercing whistle with CUTOFF
         * and RESONANCE all the way up (from 10 kHz to 17.5 kHz; below as before) */
        float t = clampf((log2f(clampf(fc, 10.0f, sr * 0.45f)) - 13.29f) * (1.0f / 0.81f), 0.0f, 1.0f);
        c->k *= 1.0f - RES_TOP_CUT * t * (2.0f - t);
    }
    c->comp = 1.0f + 0.6f * c->k * (type <= FT_LP24 ? 1.0f : 0.3f);
    static const float M[NFT][5] = {
        { 0, 0, 1, 0, 0 },          /* LP 12 */
        { 0, 0, 0, 0, 1 },          /* LP 24 */
        { 0, 2, -2, 0, 0 },         /* BP 12 */
        { 0, 0, 4, -8, 4 },         /* BP 24 */
        { 1, -2, 1, 0, 0 },         /* HP 12 */
        { 1, -4, 6, -4, 1 },        /* HP 24 */
    };
    memcpy(c->m, M[type], sizeof c->m);
}
static inline float ladder_run(ladder_t *f, const ladder_c *c, float x)
{
    const float G = c->G;
    /* the feedback solved for this sample, then the stages run */
    float S = G * G * G * f->s[0] + G * G * f->s[1] + G * f->s[2] + f->s[3];
    float G4 = G * G * G * G;
    float ssum = S * (1.0f - G);             /* (the stages' states, as they reach the output) */
    float y4est = (G4 * x + ssum) / (1.0f + c->k * G4);
    float in = fast_tanh((x - c->k * y4est) * 0.8f) * 1.25f;
    float y[5];
    y[0] = in;
    float xx = in;
    for (int i = 0; i < 4; i++) {
        float v = (xx - f->s[i]) * G;
        float o = v + f->s[i];
        f->s[i] = o + v;
        y[i + 1] = o;
        xx = o;
    }
    float out = c->m[0] * y[0] + c->m[1] * y[1] + c->m[2] * y[2] + c->m[3] * y[3] + c->m[4] * y[4];
    return out * c->comp;
}

/* -------------------------------------------------------------------------------- the voice --- */
static float mod_amt(const kr_t *s, int slot) { return sgnsq(bp(s, P_M1_AMT + 3 * slot)); }

static void voice_render(kr_t *s, voice_t *v, float *l, float *r, int n)
{
    const swtd_vcm_card_t *vk = &s->vcm[(int)(v - s->vo)];
    const float sr = s->sr, dt1 = 1.0f / sr, cdt = (float)n / sr;
    float vel = v->vel;
    v->since += cdt;
    /* ------------------------------------------------ glide */
    if (v->pitch != v->target) {
        float gl = u(s, P_GLIDE);
        float tau = 2.5f * gl * gl * 0.5f;
        if (tau <= 0.0005f) v->pitch = v->target;
        else {
            v->pitch = v->target + (v->pitch - v->target) * expf(-cdt / tau);
            if (fabsf(v->pitch - v->target) < 0.002f) v->pitch = v->target;
        }
    }
    /* ------------------------------------------------ the LFOs, as this voice hears them */
    float lfo[3];
    for (int k = 0; k < 3; k++) {
        int mode = ch(s, LMODE_P[k]);
        if (mode == LM_MONO) lfo[k] = s->gval[k];
        else {
            float prev = v->lph[k];
            v->lph[k] = wrap1(v->lph[k] + lfo_rate(s, k) * cdt);
            if (v->lph[k] < prev) { v->lsa[k] = v->lsb[k]; v->lsb[k] = frand(&v->rnd) * 2.0f - 1.0f; }
            lfo[k] = lfo_shape(ch(s, LSHAPE_P[k]), v->lph[k], v->lsa[k], v->lsb[k]);
        }
    }
    {
        float d1 = u(s, P_L1_DELAY), d2 = u(s, P_L2_DELAY);
        if (d1 > 0) lfo[0] *= clampf(v->since / (5.0f * d1 * d1 + 1e-4f), 0.0f, 1.0f);
        if (d2 > 0) lfo[1] *= clampf(v->since / (5.0f * d2 * d2 + 1e-4f), 0.0f, 1.0f);
    }
    for (int k = 0; k < 3; k++) v->lval[k] = lfo[k];
    /* ------------------------------------------------ the envelopes (EG 2, EG 3 by the chunk; EG 1 by the sample) */
    float e2 = env_tick(&v->e2, env_time(u(s, P_E2_A)), env_time(u(s, P_E2_D)), u(s, P_E2_S), env_time(u(s, P_E2_R)), slope_rate(bp(s, P_E2_SLOPE)), cdt / vk->env);
    float e3 = env_tick(&v->e3, env_time(u(s, P_E3_A)), env_time(u(s, P_E3_D)), u(s, P_E3_S), env_time(u(s, P_E3_R)), slope_rate(bp(s, P_E3_SLOPE)), cdt / vk->env);
    /* ------------------------------------------------ the modulation matrix */
    const int mpe = ch(s, P_MPE);
    float press = mpe ? (v->mpress > s->press ? v->mpress : s->press) : s->press;
    float slide = mpe ? v->mslide : s->bright;
    float src[NMS] = { 0, s->wheel, vel, press, slide, ((float)v->note - 60.0f) / 60.0f, lfo[0], lfo[1], lfo[2], e2, e3, v->rnd_note };
    float md[NMD];
    memset(md, 0, sizeof md);
    for (int k = 0; k < KR_NSLOT; k++) {
        int sc = ch(s, P_M1_SRC + 3 * k), ds = ch(s, P_M1_DST + 3 * k);
        if (sc == MS_OFF || ds == MD_OFF) continue;
        md[ds] += src[sc] * mod_amt(s, k);
    }
    /* ------------------------------------------------ pitch */
    float bend = s->bend * (float)ch(s, P_BEND) + (mpe ? v->mbend : 0.0f);
    float base = v->pitch + bend + bp(s, P_TUNE) * 0.5f + v->det * 0.01f + md[MD_PITCH] * 24.0f + swtd_vcm_cents(vk, v->pitch) * 0.01f;   /* (VCM) */
    float p1 = base + (float)(ch(s, P_O1_TUNE) - 24) + sgnsq(bp(s, P_O1_LFO1)) * 12.0f * lfo[0] + md[MD_O1_PITCH] * 24.0f;
    float p2 = base + (float)(ch(s, P_O2_TUNE) - 24) + bp(s, P_O2_DETUNE) * 0.5f + sgnsq(bp(s, P_O2_LFO1)) * 12.0f * lfo[0] + md[MD_O2_PITCH] * 24.0f;
    float f1 = clampf(n2f(p1), 1.0f, sr * 0.45f), f2 = clampf(n2f(p2), 1.0f, sr * 0.45f);
    float inc1 = f1 / sr, inc2 = f2 / sr;
    /* the subs: each at its group's pitch, the octave below or the root, its own detune */
    float incs1 = inc1 * (ch(s, P_S1_OCT) ? 0.5f : 1.0f) * exp2f(bp(s, P_S1_DETUNE) * 0.5f / 12.0f);
    float incs2 = inc2 * (ch(s, P_S2_OCT) ? 0.5f : 1.0f) * exp2f(bp(s, P_S2_DETUNE) * 0.5f / 12.0f);
    /* the levels */
    const float lv_s1 = clampf(u(s, P_O1_SAW) + md[MD_O1_SAW], 0, 1), lv_w1 = clampf(u(s, P_O1_WLVL) + md[MD_O1_WLVL], 0, 1),
                lv_p1 = clampf(u(s, P_O1_PULSE) + md[MD_O1_PULSE], 0, 1), lv_s2 = clampf(u(s, P_O2_SAW) + md[MD_O2_SAW], 0, 1),
                lv_w2 = clampf(u(s, P_O2_WLVL) + md[MD_O2_WLVL], 0, 1), lv_p2 = clampf(u(s, P_O2_PULSE) + md[MD_O2_PULSE], 0, 1),
                lv_sub1 = clampf(u(s, P_S1_LEVEL) + md[MD_SUBS], 0, 1), lv_sub2 = clampf(u(s, P_S2_LEVEL) + md[MD_SUBS], 0, 1),
                lv_aux = clampf(u(s, P_AUX_LEVEL) + md[MD_AUX], 0, 1);
    const float pw1 = clampf(u(s, P_O1_PW) * 0.96f + 0.02f + u(s, P_O1_LFO2) * 0.46f * lfo[1] + md[MD_O1_PW] * 0.5f, 0.02f, 0.98f);
    const float pw2 = clampf(u(s, P_O2_PW) * 0.96f + 0.02f + u(s, P_O2_LFO2) * 0.46f * lfo[1] + md[MD_O2_PW] * 0.5f, 0.02f, 0.98f);
    /* the waves: two neighbours faded between when the matrix moves through them */
    float wp1 = clampf((float)ch(s, P_O1_WAVE) + md[MD_O1_WAVE] * 32.0f, 0.0f, (float)(KR_NWAVE - 1));
    float wp2 = clampf((float)ch(s, P_O2_WAVE) + md[MD_O2_WAVE] * 32.0f, 0.0f, (float)(KR_NWAVE - 1));
    int wa1 = (int)wp1, wa2 = (int)wp2;
    int wb1 = wa1 + 1 < KR_NWAVE ? wa1 + 1 : wa1, wb2 = wa2 + 1 < KR_NWAVE ? wa2 + 1 : wa2;
    float wf1 = wp1 - (float)wa1, wf2 = wp2 - (float)wa2;
    const float fm = clampf(u(s, P_FM) + md[MD_FM], 0.0f, 1.0f);
    const float fm_amt = fm * fm * 3.0f;
    const float *ta1 = kr_wt[wa1][kr_wt_level(inc1 * (1.0f + fm_amt))], *tb1 = kr_wt[wb1][kr_wt_level(inc1 * (1.0f + fm_amt))];
    const float *ta2 = kr_wt[wa2][kr_wt_level(inc2)], *tb2 = kr_wt[wb2][kr_wt_level(inc2)];
    const int need_w2 = lv_w2 > 0.0f || fm > 0.0f;
    const int sync = ch(s, P_SYNC), aux_ring = ch(s, P_AUX_MODE) == AUX_RING;
    const int nhp_on = u(s, P_NOISE_HP) >= 0.004f;
    const float nhp_a = nhp_on ? 1.0f - expf(-TWO_PI * kr_noise_hp_hz(u(s, P_NOISE_HP)) / s->sr) : 0.0f;
    const int sh1 = ch(s, P_S1_SHAPE), sh2 = ch(s, P_S2_SHAPE);
    /* the hypersaw: six saws round OSC 1's pitch */
    const int hyper = ch(s, P_MODE) == MODE_HYPERSAW;
    float hsinc[6], hslv[6];
    if (hyper) {
        static const float OFF[6] = { -1.0f, -0.62f, -0.21f, 0.19f, 0.6f, 1.0f };
        float spread = clampf(u(s, P_HS_SPREAD) + md[MD_HS_SPREAD], 0.0f, 1.0f);
        float inten = clampf(u(s, P_HS_INT) + md[MD_HS_INT], 0.0f, 1.0f);
        float det = spread * spread * 0.9f;                 /* semitones at the outermost */
        int hsub = ch(s, P_HS_SUB);
        float tot = 0;
        for (int j = 0; j < 6; j++) {
            float rank = fabsf(OFF[j]);
            hsinc[j] = inc1 * exp2f(OFF[j] * det / 12.0f) * ((hsub && (j == 0 || j == 5)) ? 0.5f : 1.0f);
            hslv[j] = rank < 0.3f ? 1.0f : powf(inten, rank * 1.6f);
            tot += hslv[j];
        }
        for (int j = 0; j < 6; j++) hslv[j] *= 2.2f / tot;
    }
    /* ------------------------------------------------ the filters */
    const float key = v->pitch - 60.0f;
    float f2vel = 1.0f - u(s, P_F_VEL) + u(s, P_F_VEL) * vel;
    float f2depth = sgnsq(bp(s, P_F1_ENV) * f2vel) * 96.0f + swtd_reach_more(&ENV_REACH, u(s, P_F1_ENV)) * f2vel * f2vel;
    float f2depth2 = sgnsq(bp(s, P_F2_ENV) * f2vel) * 96.0f + swtd_reach_more(&ENV_REACH, u(s, P_F2_ENV)) * f2vel * f2vel;
    float common = u(s, P_F_LFO2) * 48.0f * lfo[1] + sgnsq(bp(s, P_F_LFO3)) * 48.0f * lfo[2] + (s->bright - 0.5f) * 72.0f
                 + (mpe ? (v->mslide - 0.5f) * 72.0f : 0.0f) + md[MD_CUT] * 96.0f;
    float c1 = 14.0f + 121.0f * u(s, P_F1_CUT) + f2depth * e2 + u(s, P_F1_KEY) * key + common + md[MD_F1_CUT] * 96.0f + vk->cutoff * 12.0f;
    float c2 = 14.0f + 121.0f * u(s, P_F2_CUT) + f2depth2 * e2 + u(s, P_F2_KEY) * key + common + md[MD_F2_CUT] * 96.0f + vk->cutoff2 * 12.0f;
    /* (key follow: 127 - an octave up the keys, an octave up the cutoff; 64 half that) */
    ladder_c L1, L2;
    ladder_coef(&L1, ch(s, P_F1_TYPE), n2f(c1), clampf(u(s, P_F1_RES) + md[MD_F1_RES] + vk->reso, 0.0f, 1.0f), sr);
    ladder_coef(&L2, ch(s, P_F2_TYPE), n2f(c2), clampf(u(s, P_F2_RES) + md[MD_F2_RES] + vk->reso, 0.0f, 1.0f), sr);
    const int route = ch(s, P_F_ROUTE);
    float bal = clampf((bp(s, P_F_BAL) + md[MD_F_BAL]) * 0.5f + 0.5f, 0.0f, 1.0f);
    const float bg1 = cosf(bal * PI_F * 0.5f) * 1.41421f, bg2 = sinf(bal * PI_F * 0.5f) * 1.41421f;
    const float drv = clampf(u(s, P_DRIVE) + md[MD_DRIVE], 0.0f, 1.0f);
    const float dgain = 1.0f + drv * drv * 7.0f, dnorm = 1.0f / (0.7f + 0.3f * sqrtf(dgain));
    /* ------------------------------------------------ the amp */
    const float aa = env_time(u(s, P_E1_A)) * vk->env, ad = env_time(u(s, P_E1_D)) * vk->env, as = u(s, P_E1_S), ar = env_time(u(s, P_E1_R)) * vk->env;
    const float aslope = slope_rate(bp(s, P_E1_SLOPE));
    float lev = u(s, P_LEVEL);
    float gain = lev * lev * (1.0f - u(s, P_A_VEL) + u(s, P_A_VEL) * vel);
    gain *= 1.0f - u(s, P_A_LFO1) * 0.5f * (1.0f - lfo[0]);
    gain *= clampf(1.0f + md[MD_AMP], 0.0f, 2.0f);
    gain *= vk->level;   /* (VCM) */
    float pan = clampf(bp(s, P_PAN) + v->pan_off + u(s, P_PAN_LFO2) * lfo[1] + md[MD_PAN], -1.0f, 1.0f);
    float pl1 = cosf((pan + 1.0f) * PI_F * 0.25f), pr1 = sinf((pan + 1.0f) * PI_F * 0.25f);
    float g0 = v->gain, pl0 = v->pl, pr0 = v->pr;
    const float dg = (gain - g0) / (float)n, dpl = (pl1 - pl0) / (float)n, dpr = (pr1 - pr0) / (float)n;

    for (int i = 0; i < n; i++) {
        /* OSC 2 first (OSC 1 hears it: sync, FM) */
        float o2w = 0;
        if (need_w2) o2w = kr_wt_read(ta2, v->ph2) * (1.0f - wf2) + (wf2 > 0 ? kr_wt_read(tb2, v->ph2) * wf2 : 0.0f);
        float o2 = o2w * lv_w2;
        if (lv_s2 > 0) o2 += saw_bl(v->ph2, inc2) * lv_s2;
        if (lv_p2 > 0) o2 += sqr_bl(v->ph2, inc2, pw2) * lv_p2;
        float p2n = v->ph2 + inc2;
        int wrap2 = p2n >= 1.0f;
        v->ph2 = p2n - (float)wrap2;
        /* OSC 1 */
        float i1 = inc1 * (1.0f + fm_amt * o2w);
        if (i1 < 0) i1 = -i1;
        float o1 = 0;
        if (hyper) {
            if (lv_s1 > 0) {
                float acc = 0;
                for (int j = 0; j < 6; j++) {
                    float inc = hsinc[j] * (1.0f + fm_amt * o2w);
                    acc += saw_bl(v->hs[j], fabsf(inc) + 1e-6f) * hslv[j];
                    v->hs[j] = wrap1(v->hs[j] + inc);
                }
                o1 += acc * lv_s1 * 0.75f;
            }
        } else if (lv_s1 > 0) o1 += saw_bl(v->ph1, i1 + 1e-6f) * lv_s1;
        if (lv_w1 > 0) o1 += (kr_wt_read(ta1, v->ph1) * (1.0f - wf1) + (wf1 > 0 ? kr_wt_read(tb1, v->ph1) * wf1 : 0.0f)) * lv_w1;
        if (lv_p1 > 0) o1 += sqr_bl(v->ph1, i1 + 1e-6f, pw1) * lv_p1;
        v->ph1 = wrap1(v->ph1 + i1);
        if (sync && wrap2) v->ph1 = v->ph2 * (inc1 / (inc2 + 1e-9f)) - floorf(v->ph2 * (inc1 / (inc2 + 1e-9f)));
        /* the subs */
        float sub = 0;
        if (lv_sub1 > 0) {
            float t = v->phs1;
            sub += lv_sub1 * (sh1 == SUB_SAW ? saw_bl(t, incs1) : sh1 == SUB_SQUARE ? sqr_bl(t, incs1, 0.5f) : sh1 == SUB_PULSE ? sqr_bl(t, incs1, 0.25f) : tri_bl(t));
        }
        if (lv_sub2 > 0) {
            float t = v->phs2;
            sub += lv_sub2 * (sh2 == SUB_SAW ? saw_bl(t, incs2) : sh2 == SUB_SQUARE ? sqr_bl(t, incs2, 0.5f) : sh2 == SUB_PULSE ? sqr_bl(t, incs2, 0.25f) : tri_bl(t));
        }
        v->phs1 = wrap1(v->phs1 + incs1);
        v->phs2 = wrap1(v->phs2 + incs2);
        /* AUX: noise or the ring */
        float aux = 0;
        if (lv_aux > 0) {
            if (aux_ring) aux = lv_aux * o1 * o2 * 1.2f;
            else {
                float nz = (frand(&v->rnd) * 2.0f - 1.0f) * 0.8f;
                if (nhp_on) {   /* NOISE HIGH PASS: 12 dB, the lows taken out (for stacking noise on a sound) */
                    v->nhp[0] += nhp_a * (nz - v->nhp[0]); nz -= v->nhp[0];
                    v->nhp[1] += nhp_a * (nz - v->nhp[1]); nz -= v->nhp[1];
                }
                aux = lv_aux * nz;
            }
        }
        float x = (o1 + o2 + sub + aux) * 0.42f;
        /* DRIVE into the ladders */
        x = fast_tanh(x * dgain) * dnorm;
        float yl, yr;
        switch (route) {
        case FR_SERIAL: yl = yr = ladder_run(&v->f2r, &L2, ladder_run(&v->f1, &L1, x)); break;
        case FR_PARALLEL: yl = yr = (ladder_run(&v->f1, &L1, x) * bg1 + ladder_run(&v->f2r, &L2, x) * bg2) * 0.7071f; break;
        case FR_DUAL: yl = ladder_run(&v->f1, &L1, x) * bg1; yr = ladder_run(&v->f2r, &L2, x) * bg2; break;
        default: yl = yr = ladder_run(&v->f1, &L1, x); break;
        }
        float ae = env_tick(&v->e1, aa, ad, as, ar, aslope, dt1);
        g0 += dg; pl0 += dpl; pr0 += dpr;
        float a = ae * g0;
        l[i] += yl * a * pl0 * 1.0f;
        r[i] += yr * a * pr0 * 1.0f;
    }
    v->gain = gain; v->pl = pl1; v->pr = pr1;
    if (v->e1.stage == 0) v->on = 0;
}

/* ---------------------------------------------------------------------------------- voices --- */
static int find_voice(kr_t *s, int avoid)
{
    int best = -1; unsigned oldest = 0xffffffffu;
    for (int i = 0; i < s->nvoice; i++) if (!s->vo[i].on && i != avoid) return i;
    /* steal: a released voice first (the quietest), then the oldest */
    float q = 2.0f;
    for (int i = 0; i < s->nvoice; i++)
        if (i != avoid && !s->vo[i].gate && s->vo[i].e1.lvl < q) { q = s->vo[i].e1.lvl; best = i; }
    if (best >= 0) return best;
    for (int i = 0; i < s->nvoice; i++) if (i != avoid && s->vo[i].age < oldest) { oldest = s->vo[i].age; best = i; }
    return best < 0 ? 0 : best;
}

static void voice_start(kr_t *s, voice_t *v, int chn, int note, float vel, int side, float from, int retrig)
{
    int was = v->on;
    int dual = ch(s, P_DUAL);
    v->on = 1; v->gate = 1; v->note = note; v->ch = chn; v->vel = vel; v->held_by_pedal = 0; v->side = side;
    v->age = ++s->clock;
    v->target = (float)note;
    v->pitch = from;
    v->det = dual ? (side ? 0.5f : -0.5f) * bp(s, P_DUAL_DET) * 50.0f : 0.0f;
    v->pan_off = dual ? (side ? 1.0f : -1.0f) * u(s, P_PANORAMA) : 0.0f;
    if (chn >= 1 && chn <= 16) { v->mbend = s->chbend[chn]; v->mpress = s->chpress[chn]; v->mslide = s->chslide[chn]; }
    else { v->mbend = 0; v->mpress = 0; v->mslide = 0.5f; }
    if (retrig || !was) {
        env_gate(&v->e1); env_gate(&v->e2); env_gate(&v->e3);
        v->since = 0;
        v->rnd_note = frand(&v->rnd) * 2.0f - 1.0f;
        for (int k = 0; k < 3; k++) {
            int mode = ch(s, LMODE_P[k]);
            if (mode == LM_POLY) v->lph[k] = 0.0f;
            else if (mode == LM_RANDOM) v->lph[k] = frand(&v->rnd);
            v->lsa[k] = frand(&v->rnd) * 2.0f - 1.0f; v->lsb[k] = frand(&v->rnd) * 2.0f - 1.0f;
        }
        if (!was) {
            v->gain = 0;
            v->pl = v->pr = 0.7071f;
            memset(&v->f1, 0, sizeof v->f1); memset(&v->f2r, 0, sizeof v->f2r);
            v->nhp[0] = v->nhp[1] = 0;
            v->e1.lvl = 0; v->e2.lvl = 0; v->e3.lvl = 0;
            /* (free-running: every voice its own phases) */
            v->ph1 = frand(&v->rnd); v->ph2 = frand(&v->rnd); v->phs1 = frand(&v->rnd); v->phs2 = frand(&v->rnd);
            for (int j = 0; j < 6; j++) v->hs[j] = frand(&v->rnd);
        }
    }
}

static void voice_release(kr_t *s, voice_t *v)
{
    if (s->sustain) { v->held_by_pedal = 1; return; }
    v->gate = 0;
    if (v->e1.stage) v->e1.stage = 4;
    if (v->e2.stage) v->e2.stage = 4;
    if (v->e3.stage) v->e3.stage = 4;
}

static void play_on(kr_t *s, int chn, int note, float vel)
{
    int nd = ch(s, P_DUAL) ? 2 : 1;
    float glide = u(s, P_GLIDE);
    if (ch(s, P_MONO)) {
        /* mono: voices 0 (and 1) play the newest key; held legato: no new envelope, the glide */
        int legato = s->vo[0].on && s->vo[0].gate;
        for (int k = 0; k < nd; k++) {
            voice_t *v = &s->vo[k];
            float from = legato && glide > 0.004f ? v->pitch : (float)note;
            voice_start(s, v, chn, note, vel, k, from, !legato);
        }
        for (int k = nd; k < s->nvoice; k++) if (s->vo[k].on && s->vo[k].gate) voice_release(s, &s->vo[k]);
    } else {
        int first = -1;
        for (int k = 0; k < nd; k++) {
            int idx = find_voice(s, first);
            if (k == 0) first = idx;
            voice_t *v = &s->vo[idx];
            v->on = 0;   /* (a stolen voice starts anew) */
            voice_start(s, v, chn, note, vel, k, glide > 0.004f ? s->last_pitch : (float)note, 1);
        }
    }
    s->last_pitch = (float)note;
}

static void play_off(kr_t *s, int chn, int note)
{
    if (ch(s, P_MONO)) {
        /* back to the key still held last, if one is */
        if (s->nstack > 0) {
            int top = s->stack[s->nstack - 1];
            if (top != note || s->stack_ch[s->nstack - 1] != chn) {
                int nd = ch(s, P_DUAL) ? 2 : 1;
                for (int k = 0; k < nd; k++) {
                    voice_t *v = &s->vo[k];
                    if (v->on && v->gate) { v->target = (float)top; v->note = top; v->ch = s->stack_ch[s->nstack - 1]; if (u(s, P_GLIDE) <= 0.004f) v->pitch = (float)top; }
                    else voice_start(s, v, s->stack_ch[s->nstack - 1], top, s->stack_vel[s->nstack - 1], k, v->pitch, 1);
                }
                s->last_pitch = (float)top;
                return;
            }
        }
        for (int k = 0; k < s->nvoice; k++) if (s->vo[k].on && s->vo[k].gate && s->vo[k].note == note) voice_release(s, &s->vo[k]);
        return;
    }
    for (int i = 0; i < s->nvoice; i++)
        if (s->vo[i].on && s->vo[i].gate && s->vo[i].note == note && (s->vo[i].ch == chn || chn == 0)) voice_release(s, &s->vo[i]);
}

static void stack_remove(kr_t *s, int chn, int note)
{
    for (int i = 0; i < s->nstack; i++)
        if (s->stack[i] == note && s->stack_ch[i] == chn) {
            memmove(&s->stack[i], &s->stack[i + 1], sizeof(int) * (size_t)(s->nstack - i - 1));
            memmove(&s->stack_ch[i], &s->stack_ch[i + 1], sizeof(int) * (size_t)(s->nstack - i - 1));
            memmove(&s->stack_vel[i], &s->stack_vel[i + 1], sizeof(float) * (size_t)(s->nstack - i - 1));
            s->nstack--;
            return;
        }
}
static void stack_add(kr_t *s, int chn, int note, float vel)
{
    stack_remove(s, chn, note);
    if (s->nstack < 128) { s->stack[s->nstack] = note; s->stack_ch[s->nstack] = chn; s->stack_vel[s->nstack] = vel; s->nstack++; }
}

/* -------------------------------------------------------------------------------- arpeggiator --- */
static int arp_sorted(const kr_t *s, int *out)
{
    int n = s->arp_n;
    for (int i = 0; i < n; i++) out[i] = s->arp_notes[i];
    for (int i = 1; i < n; i++) { int x = out[i], j = i - 1; while (j >= 0 && out[j] > x) { out[j + 1] = out[j]; j--; } out[j + 1] = x; }
    return n;
}

static void arp_note_off(kr_t *s)
{
    if (s->arp_sounding) { for (int i = 0; i < s->arp_ncur; i++) play_off(s, 1, s->arp_cur[i]); s->arp_ncur = 0; s->arp_sounding = 0; }
}

static void arp_fire(kr_t *s, double now)
{
    const pattern_t *pt = &PATTERNS[ch(s, P_ARP_PATTERN)];
    int step = s->arp_step & 15;
    s->arp_shown = step;
    arp_note_off(s);
    s->arp_step++;
    if (s->arp_n == 0) return;
    float gate = pt->gate[step];
    int list[128], n = arp_sorted(s, list);
    int oct = ch(s, P_ARP_RANGE) + 1, total = n * oct, mode = ch(s, P_ARP_MODE);
    switch (mode) {
    case AM_DOWN: s->arp_pos = s->arp_pos <= 0 ? total - 1 : s->arp_pos - 1; break;
    case AM_UPDOWN:
        if (total <= 1) s->arp_pos = 0;
        else {
            s->arp_pos += s->arp_dir ? -1 : 1;
            if (s->arp_pos >= total) { s->arp_pos = total - 2; s->arp_dir = 1; }
            if (s->arp_pos < 0) { s->arp_pos = 1; s->arp_dir = 0; }
        }
        break;
    case AM_RANDOM: s->arp_pos = (int)(frand(&s->rnd) * (float)total); break;
    case AM_CHORD: s->arp_pos = 0; break;
    default: s->arp_pos = s->arp_pos + 1 >= total ? 0 : s->arp_pos + 1; break;
    }
    if (s->arp_pos >= total || s->arp_pos < 0) s->arp_pos = 0;
    if (gate <= 0.0f) return;
    float pv = ch(s, P_ARP_PATTERN) == KR_NPATTERN - 1 ? 0.35f + 0.65f * frand(&s->rnd) : pt->vel[step];
    if (pv <= 0.0f) return;
    s->arp_ncur = 0;
    if (mode == AM_CHORD) {
        /* all of them at once, each in an octave of its own (by chance) */
        for (int i = 0; i < n && s->arp_ncur < 32; i++) {
            int note = list[i] + 12 * (int)(frand(&s->rnd) * (float)oct);
            if (note > 127) note = 127;
            s->arp_cur[s->arp_ncur++] = note;
            play_on(s, 1, note, clampf(s->arp_vel[0] * pv, 0.05f, 1.0f));
        }
    } else {
        int note = list[s->arp_pos % n] + 12 * (s->arp_pos / n);
        if (note > 127) note = 127;
        float vel = s->arp_vel[s->arp_pos % n] * pv;
        s->arp_cur[s->arp_ncur++] = note;
        play_on(s, 1, note, clampf(vel, 0.05f, 1.0f));
    }
    s->arp_sounding = 1;
    float g = 0.05f + 0.95f * u(s, P_ARP_GATE);
    s->arp_off_at = now + DIV_BEATS[ch(s, P_ARP_DIV)] * g * (gate < 1.0f ? gate : 1.0f);
}

static void arp_run(kr_t *s, int n)
{
    if (!ch(s, P_ARP_ON)) return;
    double len = DIV_BEATS[ch(s, P_ARP_DIV)];
    double bpm = kr_tempo(s);
    double beats = (double)n / s->sr * bpm / 60.0;
    double t0 = s->arp_t, t1 = t0 + beats;
    if (ch(s, P_ARP_SYNC) && s->playing && s->bpm > 0) {
        /* (the host's place; a jump puts the steps where they belong) */
        if (!s->was_playing || fabs(s->ppq - s->last_ppq) > 0.5) { t0 = s->ppq; s->arp_step = (int)floor(s->ppq / len); }
        else t0 = s->arp_t;
        t1 = t0 + beats;
    }
    s->was_playing = s->playing;
    s->last_ppq = s->ppq;
    if (s->arp_n == 0) { arp_note_off(s); s->arp_t = t1; s->arp_shown = -1; return; }
    if (s->arp_sounding && t1 >= s->arp_off_at) arp_note_off(s);
    long k0 = (long)floor(t0 / len), k1 = (long)floor(t1 / len);
    for (long k = k0; k <= k1; k++) {
        double at = (double)k * len;
        if (at >= t0 && at < t1) arp_fire(s, at);
    }
    if (s->arp_sounding && t1 >= s->arp_off_at) arp_note_off(s);
    s->arp_t = t1;
}

static void arp_key(kr_t *s, int note, float vel, int on)
{
    if (on) {
        if (s->arp_keys_down == 0 && (ch(s, P_ARP_HOLD) || s->arp_latched)) s->arp_n = 0;   /* (hold: a new chord) */
        s->arp_keys_down++;
        for (int i = 0; i < s->arp_n; i++) if (s->arp_notes[i] == note) return;
        if (s->arp_n == 0) {
            s->arp_pos = -1; s->arp_dir = 0;
            if (!(ch(s, P_ARP_SYNC) && s->playing && s->bpm > 0)) { s->arp_step = 0; s->arp_t = -1e-9; }
        }
        if (s->arp_n < 128) { s->arp_notes[s->arp_n] = note; s->arp_vel[s->arp_n] = vel; s->arp_n++; }
        s->arp_latched = ch(s, P_ARP_HOLD);
    } else {
        if (s->arp_keys_down > 0) s->arp_keys_down--;
        if (ch(s, P_ARP_HOLD)) return;
        for (int i = 0; i < s->arp_n; i++)
            if (s->arp_notes[i] == note) {
                memmove(&s->arp_notes[i], &s->arp_notes[i + 1], sizeof(int) * (size_t)(s->arp_n - i - 1));
                memmove(&s->arp_vel[i], &s->arp_vel[i + 1], sizeof(float) * (size_t)(s->arp_n - i - 1));
                s->arp_n--;
                break;
            }
    }
}

/* ------------------------------------------------------------------------------------ input --- */
static void kr_note_off_ch_k(kr_t *s, int chn, int note);
static void kr_note_on_ch_k(kr_t *s, int chn, int note, float vel)
{
    if (vel <= 0.0f) { kr_note_off_ch_k(s, chn, note); return; }
    note &= 127;
    vel = clampf(vel, 0.0f, 1.0f);
    if (ch(s, P_ARP_ON)) { arp_key(s, note, vel, 1); return; }
    stack_add(s, chn, note, vel);
    play_on(s, chn, note, vel);
}
/* the last key up (no pedal, no arp hold): every voice still gated ends - also those a key started under the patch
   before a patch change (poly -> mono or arp), which the new patch's key-up no longer finds */
static void release_strays(kr_t *s)
{
    if (s->sustain || s->nstack > 0 || s->arp_keys_down > 0) return;
    if (ch(s, P_ARP_ON) && (ch(s, P_ARP_HOLD) || s->arp_latched)) return;
    for (int i = 0; i < s->nvoice; i++)
        if (s->vo[i].on && s->vo[i].gate && !s->vo[i].held_by_pedal) voice_release(s, &s->vo[i]);
}
static void kr_note_off_ch_k(kr_t *s, int chn, int note)
{
    note &= 127;
    if (ch(s, P_ARP_ON)) {
        arp_key(s, note, 0, 0);
        stack_remove(s, chn, note);          /* (a key held since before the arp came on) */
        release_strays(s);
        return;
    }
    stack_remove(s, chn, note);
    play_off(s, chn, note);
    release_strays(s);
}
void kr_note_on(kr_t *s, int note, float vel) { kr_note_on_ch(s, 1, note, vel); }
void kr_note_off(kr_t *s, int note) { kr_note_off_ch(s, 1, note); }

void kr_pressure(kr_t *s, float v) { s->press = clampf(v, 0, 1); }
void kr_bend(kr_t *s, float v) { s->bend = clampf(v, -1, 1); }
void kr_modwheel(kr_t *s, float v) { s->wheel = clampf(v, 0, 1); }
void kr_brightness(kr_t *s, float v) { s->bright = clampf(v, 0, 1); }
void kr_ch_bend(kr_t *s, int c, float semis)
{
    if (c < 1 || c > 16) return;
    s->chbend[c] = clampf(semis, -96.0f, 96.0f);
    for (int i = 0; i < s->nvoice; i++) if (s->vo[i].on && s->vo[i].ch == c) s->vo[i].mbend = s->chbend[c];
}
void kr_ch_pressure(kr_t *s, int c, float v)
{
    if (c < 1 || c > 16) return;
    s->chpress[c] = clampf(v, 0, 1);
    for (int i = 0; i < s->nvoice; i++) if (s->vo[i].on && s->vo[i].gate && s->vo[i].ch == c) s->vo[i].mpress = s->chpress[c];
}
void kr_ch_slide(kr_t *s, int c, float v)
{
    if (c < 1 || c > 16) return;
    s->chslide[c] = clampf(v, 0, 1);
    for (int i = 0; i < s->nvoice; i++) if (s->vo[i].on && s->vo[i].gate && s->vo[i].ch == c) s->vo[i].mslide = s->chslide[c];
}
void kr_sustain(kr_t *s, int on)
{
    s->sustain = on;
    if (!on)
        for (int i = 0; i < s->nvoice; i++)
            if (s->vo[i].on && s->vo[i].held_by_pedal) { s->vo[i].held_by_pedal = 0; voice_release(s, &s->vo[i]); }
}
void kr_all_off(kr_t *s)
{
    memset(s->kcount, 0, sizeof s->kcount);
    for (int i = 0; i < KR_MAXVOICE; i++) { s->vo[i].on = 0; s->vo[i].gate = 0; s->vo[i].e1.stage = 0; s->vo[i].e1.lvl = 0; }
    s->nstack = 0; s->arp_n = 0; s->arp_sounding = 0; s->arp_keys_down = 0; s->arp_latched = 0; s->arp_ncur = 0;
    s->sustain = 0;
    for (int c = 0; c < 17; c++) { s->chbend[c] = 0; s->chpress[c] = 0; s->chslide[c] = 0.5f; }
    kr_fx_clear(&s->fx);
}

/* ---------------------------------------------------------------------------------- render --- */
void kr_render(kr_t *s, float *l, float *r, int n)
{
    if (s->ostage_sr != s->sr) { swtd_out_init(&s->ostage, s->sr); s->ostage_sr = s->sr; }
    s->keyclock += (unsigned)n;
    int pos = 0;
    while (pos < n) {
        int m = n - pos < CHUNK ? n - pos : CHUNK;
        sm_run(s, m);
        float *L = l + pos, *R = r + pos;
        for (int i = 0; i < m; i++) L[i] = R[i] = 0.0f;
        arp_run(s, m);
        lfo_run(s, m);
        for (int vi = 0; vi < s->nvoice; vi++) if (s->vo[vi].on) voice_render(s, &s->vo[vi], L, R, m);
        kr_fx_run(&s->fx, s->v, kr_tempo(s), L, R, m);
        float vol = u(s, P_VOLUME);
        vol = vol * vol * 1.6f;
        float pk = 0;
        for (int i = 0; i < m; i++) {
            float a = L[i] * vol, b = R[i] * vol;
            /* the output: soft past 0 dB */
            if (fabsf(a) > 0.95f || fabsf(b) > 0.95f) s->overload_t = 0.6f;
            swtd_out_tick(&s->ostage, &a, &b);  /* (as OBERBUERGERMEISTER: a limiter riding the gain, never distorted, never past -3 dBFS) */
            L[i] = a;
            R[i] = b;
            float q = fabsf(L[i]) > fabsf(R[i]) ? fabsf(L[i]) : fabsf(R[i]);
            if (q > pk) pk = q;
        }
        float dt = (float)m / s->sr;
        s->out_level = pk > s->out_level ? pk : s->out_level * expf(-dt * 3.0f);
        if (s->overload_t > 0) s->overload_t -= dt;
        pos += m;
    }
}

int kr_active(const kr_t *s) { int k = 0; for (int i = 0; i < s->nvoice; i++) k += s->vo[i].on; return k; }
float kr_level(const kr_t *s) { return s->out_level; }
int kr_overload(const kr_t *s) { return s->overload_t > 0.0f; }
int kr_arp_step(const kr_t *s) { return ch(s, P_ARP_ON) && s->arp_n > 0 ? s->arp_shown : -1; }
float kr_lfo_now(const kr_t *s, int l) { return l >= 0 && l < 3 ? s->gval[l] : 0.0f; }

/* the same note again before its end (a DAW's next chord sharing a note, its note-on before the old note-off): the key
   counts twice, and the old note-off does not cut the new note (in the arpeggio or a voice) */
void kr_note_on_ch(kr_t *s, int chn, int note, float vel)
{
    if (vel <= 0.0f) { kr_note_off_ch(s, chn, note); return; }
    int k_ = ((chn) & 15) * 128 + ((note) & 127);
    if (s->kcount[k_] > 0) s->kagain[k_] = s->keyclock;
    if (s->kcount[k_] < 255) s->kcount[k_]++;
    kr_note_on_ch_k(s, chn, note, vel);
}
void kr_note_off_ch(kr_t *s, int chn, int note)
{
    int k_ = ((chn) & 15) * 128 + ((note) & 127);
    if (s->kcount[k_] > 1 && s->keyclock - s->kagain[k_] < 1024u) { s->kcount[k_]--; return; }
    s->kcount[k_] = 0;
    kr_note_off_ch_k(s, chn, note);
}
/* a host may end a note on another channel than it began (or begin it on two): without MPE the key ends wherever it is
   held; with MPE the note-off's own channel comes first, another one only when that channel does not hold the key */
void kr_note_off_any(kr_t *s, int chn, int note, int mpe)
{
    int any = 0;
    if (!mpe || !s->kcount[(chn & 15) * 128 + (note & 127)])
        for (int c = 1; c <= 16 && !(mpe && any); c++)
            if (s->kcount[(c & 15) * 128 + (note & 127)]) { kr_note_off_ch(s, c, note); any = 1; }
    if (!any) kr_note_off_ch(s, chn, note);
}

/* VCM: 0..1 (0: every voice alike, as before) */
void kr_vcm(kr_t *s, float amount)
{
    if (amount < 0) amount = 0; else if (amount > 1) amount = 1;
    if (amount == s->vcm_amt) return;
    s->vcm_amt = amount;
    swtd_vcm_make(s->vcm, KR_MAXVOICE, 1, swtd_vcm_seed("kirre"), amount);
}
