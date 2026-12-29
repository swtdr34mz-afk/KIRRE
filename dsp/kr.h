/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (KIRRE) */
/* KIRRE: a virtual analogue synthesizer in the spirit of the Waldorf Kyra - its voice, one part of it, up to 32 voices.
 *
 *   OSC 1, OSC 2   each a group sounding together: SAW, PULSE (PW), WAVE (one of 128 single-cycle waves in eight
 *                  families) at their own levels; TUNE (+-24 semitones), OSC 2 also DETUNE (+-50 cents); LFO 1 to the
 *                  pitch, LFO 2 to the pulse width. A SUB under each (saw, square, pulse, triangle; the octave below
 *                  or the root; its own detune).
 *   common         HARD SYNC (OSC 1 restarted by OSC 2), FM (OSC 2's wave into OSC 1's frequency), AUX (white noise
 *                  or OSC 1 x OSC 2) at its level. HYPERSAW mode: OSC 1's saw becomes six saws (INTENSITY: the outer
 *                  ones' level, SPREAD: their detune, SUB: the outer two an octave down).
 *   DUAL           two voices on each key (DUAL DETUNE between them, PANORAMA: how far apart in the stereo field)
 *   filters        FILTER 1 and FILTER 2: ladders, LP / BP / HP at 2 or 4 poles; CUTOFF, RESONANCE, EG 2 (+-),
 *                  KEY; routed SINGLE, SERIAL, PARALLEL or DUAL STEREO (1 left, 2 right), with their BALANCE;
 *                  DRIVE into them; LFO 2 and LFO 3 to both cutoffs; velocity to EG 2's depth
 *   envelopes      EG 1 (the amp), EG 2 (the filters), EG 3 (free): ATTACK, DECAY, SUSTAIN, RELEASE and SLOPE (the
 *                  sustain moving on, up or down, while the key is held)
 *   LFOs           three: 16 shapes, RATE 0.1 .. 12.8 Hz (or the tempo), MONO / POLY / RANDOM phase, a DELAY (1, 2)
 *   amp            LEVEL, PAN, velocity, LFO 1 (tremolo), LFO 2 to the pan
 *   MOD MATRIX     six slots: SOURCE, DESTINATION, AMOUNT (+-)
 *   ARPEGGIATOR    UP, DOWN, UP & DOWN, CHORD, RANDOM over 1..3 octaves, 16 patterns, the division, GATE, its own
 *                  tempo or the host's, HOLD
 *   effects        EQ (low shelf, two sweepable bands with their Q, high shelf; each its frequency), FORMANT, DISTORTION (soft / hard rectifier, bit crusher I / II, gnasher), PHASER,
 *                  CHORUS / FLANGER / DOUBLER / SLAPBACK, DELAY (stereo / ping-pong / pong-ping, its own right time, mono; synced or free), REVERB; a
 *                  limiter at the end
 *   playing        GLIDE, MONO (legato glide), BEND RANGE; MPE (each note its own bend, pressure and slide)
 *
 * One kr_t is one instance; parameters are floats: a knob 0..1 (shown 0..127, or -64..+63 when bipolar), a choice its
 * index, a switch 0 / 1. All calls from one thread (the audio thread). */
#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum {
    /* voice */
    P_MODE, P_DUAL, P_DUAL_DET, P_PANORAMA, P_MONO, P_GLIDE, P_BEND, P_SYNC, P_FM, P_AUX_MODE, P_AUX_LEVEL, P_NOISE_HP,
    /* OSC 1 */
    P_O1_TUNE, P_O1_WAVE, P_O1_PW, P_O1_SAW, P_O1_WLVL, P_O1_PULSE, P_O1_LFO1, P_O1_LFO2,
    /* OSC 2 */
    P_O2_TUNE, P_O2_DETUNE, P_O2_WAVE, P_O2_PW, P_O2_SAW, P_O2_WLVL, P_O2_PULSE, P_O2_LFO1, P_O2_LFO2,
    /* subs */
    P_S1_SHAPE, P_S1_LEVEL, P_S1_OCT, P_S1_DETUNE, P_S2_SHAPE, P_S2_LEVEL, P_S2_OCT, P_S2_DETUNE,
    /* hypersaw */
    P_HS_INT, P_HS_SPREAD, P_HS_SUB,
    /* filters */
    P_F1_TYPE, P_F1_CUT, P_F1_RES, P_F1_ENV, P_F1_KEY,
    P_F2_TYPE, P_F2_CUT, P_F2_RES, P_F2_ENV, P_F2_KEY,
    P_F_ROUTE, P_F_BAL, P_DRIVE, P_F_LFO2, P_F_LFO3, P_F_VEL,
    /* envelopes */
    P_E1_A, P_E1_D, P_E1_S, P_E1_R, P_E1_SLOPE,
    P_E2_A, P_E2_D, P_E2_S, P_E2_R, P_E2_SLOPE,
    P_E3_A, P_E3_D, P_E3_S, P_E3_R, P_E3_SLOPE,
    /* amp */
    P_LEVEL, P_PAN, P_A_VEL, P_A_LFO1, P_PAN_LFO2,
    /* LFOs */
    P_L1_SHAPE, P_L1_RATE, P_L1_SYNC, P_L1_MODE, P_L1_DELAY,
    P_L2_SHAPE, P_L2_RATE, P_L2_SYNC, P_L2_MODE, P_L2_DELAY,
    P_L3_SHAPE, P_L3_RATE, P_L3_SYNC, P_L3_MODE,
    /* the modulation matrix: six slots of three */
    P_M1_SRC, P_M1_DST, P_M1_AMT, P_M2_SRC, P_M2_DST, P_M2_AMT, P_M3_SRC, P_M3_DST, P_M3_AMT,
    P_M4_SRC, P_M4_DST, P_M4_AMT, P_M5_SRC, P_M5_DST, P_M5_AMT, P_M6_SRC, P_M6_DST, P_M6_AMT,
    /* arpeggiator */
    P_ARP_ON, P_ARP_HOLD, P_ARP_MODE, P_ARP_RANGE, P_ARP_PATTERN, P_ARP_DIV, P_ARP_GATE, P_ARP_TEMPO, P_ARP_SYNC,
    /* effects */
    P_EQ_LOW, P_EQ_MIDF, P_EQ_MID, P_EQ_HIGH, P_EQ_LOWF, P_EQ_MIDQ, P_EQ_MID2F, P_EQ_MID2, P_EQ_MID2Q, P_EQ_HIGHF,
    P_FMT_TUNE, P_FMT_GAIN, P_FMT_RATE, P_FMT_DEPTH,
    P_DST_TYPE, P_DST_DRIVE, P_DST_TONE, P_DST_MIX, P_DST_LEVEL,
    P_PH_RATE, P_PH_DEPTH, P_PH_FB, P_PH_MIX,
    P_CH_MODE, P_CH_RATE, P_CH_DEPTH, P_CH_FB, P_CH_MIX,
    P_DL_TIME, P_DL_SYNC, P_DL_FB, P_DL_PING, P_DL_MIX, P_DL_RTIME, P_DL_MONO,
    P_RV_SIZE, P_RV_PRE, P_RV_DARK, P_RV_DAMP, P_RV_MIX,
    /* the instrument (not the patch's) */
    P_VOICES, P_TUNE, P_VOLUME, P_MPE, P_MPE_RANGE,
    KR_NPARAM
};
#define P_INSTRUMENT P_VOICES
#define KR_NSLOT 6

/* -------------------------------------------------------------------------- the parameters --- */
enum { PK_UNI, PK_BI, PK_CHOICE, PK_SWITCH };
typedef struct {
    const char *id;                      /* stable (the host's, the patch files'): "o1_wave" */
    const char *name;                    /* "OSC 1 WAVE" */
    const char *display;                 /* the display's words: "Osc 1 Wave" */
    uint8_t kind, count;                 /* count: a choice's choices */
    float def;                           /* INIT's value */
    const char *const *choice;
} kr_param_t;
const kr_param_t *kr_param_info(int p);
float kr_param_max(int p);               /* 1 for a knob or a switch, count - 1 for a choice */
int kr_param_find(const char *id);       /* -1: none */
void kr_value_text(int p, float v, char *out, int len);
static inline int kr_u127(float v) { int i = (int)(v * 127.0f + 0.5f); return i < 0 ? 0 : i > 127 ? 127 : i; }
static inline float kr_from127(int i) { return (float)i / 127.0f; }
static inline float kr_bip(float v) { int d = kr_u127(v) - 64; return d < 0 ? (float)d / 64.0f : (float)d / 63.0f; }   /* -1 .. 0 .. +1 (both ends reached) */
static inline float kr_from_bip(int i) { return (float)(i + 64) / 127.0f; }

/* the choices */
enum { MODE_WAVE, MODE_HYPERSAW };
enum { SUB_SAW, SUB_SQUARE, SUB_PULSE, SUB_TRI };
enum { AUX_NOISE, AUX_RING };
enum { FT_LP12, FT_LP24, FT_BP12, FT_BP24, FT_HP12, FT_HP24, NFT };
enum { FR_SINGLE, FR_SERIAL, FR_PARALLEL, FR_DUAL };
enum { LM_MONO, LM_POLY, LM_RANDOM };
#define KR_NLFOSHAPE 16
enum { MS_OFF, MS_WHEEL, MS_VELOCITY, MS_PRESSURE, MS_SLIDE, MS_KEY, MS_LFO1, MS_LFO2, MS_LFO3, MS_EG2, MS_EG3, MS_RANDOM,
       NMS };
enum { MD_OFF, MD_PITCH, MD_O1_PITCH, MD_O2_PITCH, MD_O1_WAVE, MD_O2_WAVE, MD_O1_PW, MD_O2_PW, MD_O1_SAW, MD_O1_WLVL,
       MD_O1_PULSE, MD_O2_SAW, MD_O2_WLVL, MD_O2_PULSE, MD_SUBS, MD_FM, MD_AUX, MD_HS_INT, MD_HS_SPREAD, MD_CUT, MD_F1_CUT,
       MD_F2_CUT, MD_F1_RES, MD_F2_RES, MD_DRIVE, MD_AMP, MD_PAN, MD_F_BAL, NMD };
enum { AM_UP, AM_DOWN, AM_UPDOWN, AM_CHORD, AM_RANDOM, NAM };
#define KR_NPATTERN 16
enum { AD_4, AD_8, AD_8T, AD_16, AD_16T, AD_32, NAD };
enum { DT_SOFT, DT_HARD, DT_CRUSH1, DT_CRUSH2, DT_GNASHER, NDT };
enum { CM_CHORUS, CM_FLANGER, CM_DOUBLER, CM_SLAPBACK, NCM };
#define KR_NSYNC 16                      /* the tempo divisions (Off first) */
extern const float KR_SYNC_BEATS[KR_NSYNC];

/* the waves: 128 single-cycle waves, eight families of sixteen */
#define KR_NWAVE 128
#define KR_NFAMILY 8
const char *kr_wave_name(int w);                    /* "FM 07" */
const char *kr_family_name(int f);                  /* "FM" */
float kr_noise_hp_hz(float v);                      /* NOISE HIGH PASS: its corner (20 Hz .. 8 kHz) */
void kr_tables_init(void);                          /* (once, before kr_new; kr_new calls it too) */
/* the wave as the display draws it: n points of one cycle, -1..1 */
void kr_wave_shape(int w, float *out, int n);

/* -------------------------------------------------------------------------------- the engine --- */
#define KR_MAXVOICE 32
typedef struct kr kr_t;
kr_t *kr_new(float sample_rate);
void kr_free(kr_t *u);
void kr_set_rate(kr_t *u, float sample_rate);      /* (silences) */
void kr_param(kr_t *u, int p, float v);
float kr_get(const kr_t *u, int p);
void kr_transport(kr_t *u, double bpm, double ppq, int playing);   /* each block, from the host (bpm 0: none) */

/* ch: the MIDI channel (1..16) - with MPE on, each note's own bend / pressure / slide come on it */
void kr_note_on(kr_t *u, int note, float vel);     /* vel 0..1 (channel 1) */
void kr_note_off(kr_t *u, int note);
void kr_note_on_ch(kr_t *u, int ch, int note, float vel);
void kr_note_off_ch(kr_t *u, int ch, int note);
void kr_note_off_any(kr_t *u, int ch, int note, int mpe);   /* a host's note-off: finds the key, whatever its channel */
void kr_pressure(kr_t *u, float v);                /* channel aftertouch 0..1 */
void kr_bend(kr_t *u, float v);                    /* -1..1 (the patch's bend range) */
void kr_modwheel(kr_t *u, float v);
void kr_brightness(kr_t *u, float v);              /* CC 74, 0..1: moves the cutoffs around their knobs (0.5: none) */
void kr_sustain(kr_t *u, int on);
/* MPE: a note's own channel (2..16) */
void kr_ch_bend(kr_t *u, int ch, float semis);
void kr_ch_pressure(kr_t *u, int ch, float v);
void kr_ch_slide(kr_t *u, int ch, float v);        /* CC 74 on the note's channel, 0..1 */
void kr_all_off(kr_t *u);
void kr_render(kr_t *u, float *l, float *r, int n);
void kr_vcm(kr_t *u, float amount);                /* VCM, 0..1: each voice its own small, fixed character (0: off) */

/* for the panel */
int kr_active(const kr_t *u);                      /* the voices sounding */
float kr_level(const kr_t *u);                     /* the output's level (peak, falling) */
int kr_overload(const kr_t *u);                    /* the output clipped lately */
int kr_arp_step(const kr_t *u);                    /* the arpeggiator's step in its pattern (-1: off) */
float kr_lfo_now(const kr_t *u, int l);            /* LFO 1 / 2 / 3 (their mono phase), -1..1 */
float kr_tempo(const kr_t *u);                     /* the tempo the arpeggiator and the synced LFOs / delay follow */
float kr_tempo_of(float v);                        /* the TEMPO knob: 58 .. 185 BPM */
float kr_eq_low_hz(float v), kr_eq_mid_hz(float v), kr_eq_high_hz(float v), kr_eq_q(float v);   /* the EQ's knobs */
float kr_lfo_rate_hz(float v);                     /* the RATE knob: 0.1 .. 12.8 Hz */
float kr_lfo_shape_at(int shape, float t);         /* an LFO shape at its phase t (S&H, random: a fixed pattern) */

#ifdef __cplusplus
}
#endif
