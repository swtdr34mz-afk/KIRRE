/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (KIRRE) */
/* The parameters: one table, built once. Each: its stable id, its name for the host, its words on the display, its
 * kind, its default (INIT PATCH), its choices. And the texts the display shows. */
#include "kr.h"
#include "swtd_delay.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static const char *const OFFON[] = { "Off", "On" };
static const char *const MODES[] = { "Wave", "Hypersaw" };
static const char *const SUBS[] = { "Saw", "Square", "Pulse", "Triangle" };
static const char *const SUBOCT[] = { "Root", "-1 Oct" };
static const char *const AUXM[] = { "Noise", "Ring Mod" };
static const char *const FTYPE[] = { "LP 12", "LP 24", "BP 12", "BP 24", "HP 12", "HP 24" };
static const char *const ROUTE[] = { "Single", "Serial", "Parallel", "Dual Stereo" };
static const char *const LMODE[] = { "Mono", "Poly", "Random" };
static const char *const LSHAPE[KR_NLFOSHAPE] = { "Sine", "Triangle", "Saw Up", "Saw Down", "Square", "Pulse 25", "S&H",
                                                  "Smooth Rnd", "Exp Up", "Exp Down", "Stairs 4", "Stairs 8", "Bounce",
                                                  "Sine+3rd", "Trapezoid", "Wobble" };
static const char *const MSRC[NMS] = { "Off", "Mod Wheel", "Velocity", "Pressure", "Slide", "Key", "LFO 1", "LFO 2",
                                       "LFO 3", "EG 2 Filter", "EG 3 Aux", "Random" };
static const char *const MDST[NMD] = { "Off", "Pitch", "Osc 1 Pitch", "Osc 2 Pitch", "Osc 1 Wave", "Osc 2 Wave", "Osc 1 PW",
                                       "Osc 2 PW", "Osc 1 Saw", "Osc 1 WaveLvl", "Osc 1 Pulse", "Osc 2 Saw", "Osc 2 WaveLvl",
                                       "Osc 2 Pulse", "Sub Levels", "FM", "Aux", "HS Intensity", "HS Spread", "Cutoff",
                                       "F1 Cutoff", "F2 Cutoff", "F1 Resonance", "F2 Resonance", "Drive", "Amp", "Pan",
                                       "Filter Bal" };
static const char *const AMODE[NAM] = { "Up", "Down", "Up&Down", "Chord", "Random" };
static const char *const ARANGE[] = { "1 Oct", "2 Oct", "3 Oct" };
static const char *const APAT[KR_NPATTERN] = { "Straight", "Accent 1", "Accent 3", "Offbeat", "Gallop", "Skip", "Dotted",
                                              "Clave", "Trance Gate", "Stutter", "Waltz", "Bounce", "Push", "Sparse", "Rolling",
                                              "Random Velo" };
static const char *const ADIV[NAD] = { "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32" };
static const char *const DTYPE[NDT] = { "Soft Rectifier", "Hard Rectifier", "Bit Crusher I", "Bit Crusher II", "Gnasher" };
static const char *const CMODE[NCM] = { "Chorus", "Flanger", "Doubler", "Slapback" };
static const char *const SYNCS[KR_NSYNC] = { "Off", "1/32", "1/16T", "1/16", "1/8T", "1/16.", "1/8", "1/4T", "1/8.", "1/4",
                                             "1/2T", "1/4.", "1/2", "1 bar", "2 bars", "4 bars" };
const float KR_SYNC_BEATS[KR_NSYNC] = { 0, 1.0f / 8, 1.0f / 6, 1.0f / 4, 1.0f / 3, 3.0f / 8, 1.0f / 2, 2.0f / 3, 3.0f / 4, 1,
                                        4.0f / 3, 1.5f, 2, 4, 8, 16 };
static const char *const VOICES[] = { "8", "16", "24", "32" };
static const char *const MPER[] = { "12", "24", "48" };
static const char *SEMIS[49], *BENDS[13], *WAVES[KR_NWAVE];
static char semi_txt[49][8], bend_txt[13][8], wave_txt[KR_NWAVE][16];
static const char *const FAMILY[KR_NFAMILY] = { "Basic", "Analog", "FM", "Overtone", "Vocal", "Digital", "Organ", "Metal" };

static kr_param_t table[KR_NPARAM];
static int built = 0;

static void set(int p, const char *id, const char *name, const char *display, int kind, float def, const char *const *ch, int count)
{
    table[p].id = id; table[p].name = name; table[p].display = display;
    table[p].kind = (uint8_t)kind; table[p].def = def; table[p].choice = ch; table[p].count = (uint8_t)count;
}
#define UNI(p, id, nm, ds, d) set(p, id, nm, ds, PK_UNI, (float)(d) / 127.0f, 0, 0)
#define BI(p, id, nm, ds, d) set(p, id, nm, ds, PK_BI, kr_from_bip(d), 0, 0)
#define CH(p, id, nm, ds, c, d) set(p, id, nm, ds, PK_CHOICE, (float)(d), c, (int)(sizeof c / sizeof c[0]))
#define CHN(p, id, nm, ds, c, n, d) set(p, id, nm, ds, PK_CHOICE, (float)(d), c, n)
#define SW(p, id, nm, ds, d) set(p, id, nm, ds, PK_SWITCH, (float)(d), OFFON, 2)

const char *kr_wave_name(int w) { if (!built) kr_param_info(0); return w >= 0 && w < KR_NWAVE ? WAVES[w] : ""; }
const char *kr_family_name(int f) { return f >= 0 && f < KR_NFAMILY ? FAMILY[f] : ""; }

static void build(void)
{
    if (built) return;
    for (int i = 0; i < 49; i++) { snprintf(semi_txt[i], 8, "%+d", i - 24); SEMIS[i] = semi_txt[i]; }
    snprintf(semi_txt[24], 8, "0");
    for (int i = 0; i < 13; i++) { snprintf(bend_txt[i], 8, "%d", i); BENDS[i] = bend_txt[i]; }
    for (int i = 0; i < KR_NWAVE; i++) { snprintf(wave_txt[i], 16, "%s %02d", FAMILY[i / 16], i % 16 + 1); WAVES[i] = wave_txt[i]; }

    CH(P_MODE, "mode", "VOICE MODE", "Voice Mode", MODES, MODE_WAVE);
    SW(P_DUAL, "dual", "DUAL MODE", "Dual Mode", 0);
    BI(P_DUAL_DET, "dual_detune", "DUAL DETUNE", "Dual Detune", 8);
    UNI(P_PANORAMA, "panorama", "PANORAMA", "Panorama", 80);
    SW(P_MONO, "mono", "MONO", "Key Mode Mono", 0);
    UNI(P_GLIDE, "glide", "GLIDE", "Glide Time", 0);
    CHN(P_BEND, "bend", "BEND RANGE", "Bend Range", BENDS, 13, 2);
    SW(P_SYNC, "sync", "HARD SYNC", "Hard Sync", 0);
    UNI(P_FM, "fm", "FM", "FM Osc2>Osc1", 0);
    CH(P_AUX_MODE, "aux_mode", "AUX MODE", "Aux Mode", AUXM, AUX_NOISE);
    UNI(P_AUX_LEVEL, "aux_level", "AUX LEVEL", "Aux Level", 0);
    UNI(P_NOISE_HP, "noise_hp", "NOISE HIGH PASS", "Noise HighPass", 0);

    CHN(P_O1_TUNE, "o1_tune", "OSC 1 TUNE", "Osc 1 Tune", SEMIS, 49, 24);
    CHN(P_O1_WAVE, "o1_wave", "OSC 1 WAVE", "Osc 1 Wave", WAVES, KR_NWAVE, 16);
    UNI(P_O1_PW, "o1_pw", "OSC 1 PULSE WIDTH", "Osc 1 PW", 64);
    UNI(P_O1_SAW, "o1_saw", "OSC 1 SAW LEVEL", "Osc 1 Saw", 100);
    UNI(P_O1_WLVL, "o1_wlevel", "OSC 1 WAVE LEVEL", "Osc 1 Wave Lvl", 0);
    UNI(P_O1_PULSE, "o1_pulse", "OSC 1 PULSE LEVEL", "Osc 1 Pulse", 0);
    BI(P_O1_LFO1, "o1_lfo1", "OSC 1 LFO 1 PITCH", "Osc 1 LFO1>Pitch", 0);
    UNI(P_O1_LFO2, "o1_lfo2", "OSC 1 LFO 2 PW", "Osc 1 LFO2>PW", 0);

    CHN(P_O2_TUNE, "o2_tune", "OSC 2 TUNE", "Osc 2 Tune", SEMIS, 49, 24);
    BI(P_O2_DETUNE, "o2_detune", "OSC 2 DETUNE", "Osc 2 Detune", 6);
    CHN(P_O2_WAVE, "o2_wave", "OSC 2 WAVE", "Osc 2 Wave", WAVES, KR_NWAVE, 17);
    UNI(P_O2_PW, "o2_pw", "OSC 2 PULSE WIDTH", "Osc 2 PW", 64);
    UNI(P_O2_SAW, "o2_saw", "OSC 2 SAW LEVEL", "Osc 2 Saw", 0);
    UNI(P_O2_WLVL, "o2_wlevel", "OSC 2 WAVE LEVEL", "Osc 2 Wave Lvl", 0);
    UNI(P_O2_PULSE, "o2_pulse", "OSC 2 PULSE LEVEL", "Osc 2 Pulse", 0);
    BI(P_O2_LFO1, "o2_lfo1", "OSC 2 LFO 1 PITCH", "Osc 2 LFO1>Pitch", 0);
    UNI(P_O2_LFO2, "o2_lfo2", "OSC 2 LFO 2 PW", "Osc 2 LFO2>PW", 0);

    CH(P_S1_SHAPE, "s1_shape", "SUB 1 SHAPE", "Sub 1 Shape", SUBS, SUB_SQUARE);
    UNI(P_S1_LEVEL, "s1_level", "SUB 1 LEVEL", "Sub 1 Level", 0);
    CH(P_S1_OCT, "s1_oct", "SUB 1 OCTAVE", "Sub 1 Octave", SUBOCT, 1);
    BI(P_S1_DETUNE, "s1_detune", "SUB 1 DETUNE", "Sub 1 Detune", 0);
    CH(P_S2_SHAPE, "s2_shape", "SUB 2 SHAPE", "Sub 2 Shape", SUBS, SUB_SAW);
    UNI(P_S2_LEVEL, "s2_level", "SUB 2 LEVEL", "Sub 2 Level", 0);
    CH(P_S2_OCT, "s2_oct", "SUB 2 OCTAVE", "Sub 2 Octave", SUBOCT, 1);
    BI(P_S2_DETUNE, "s2_detune", "SUB 2 DETUNE", "Sub 2 Detune", 0);

    UNI(P_HS_INT, "hs_intensity", "HYPERSAW INTENSITY", "Hypersaw Intens", 90);
    UNI(P_HS_SPREAD, "hs_spread", "HYPERSAW SPREAD", "Hypersaw Spread", 56);
    SW(P_HS_SUB, "hs_sub", "HYPERSAW SUB", "Hypersaw Sub", 0);

    CH(P_F1_TYPE, "f1_type", "FILTER 1 TYPE", "Filter 1 Type", FTYPE, FT_LP24);
    UNI(P_F1_CUT, "f1_cutoff", "FILTER 1 CUTOFF", "F1 Cutoff", 127);
    UNI(P_F1_RES, "f1_reso", "FILTER 1 RESONANCE", "F1 Resonance", 0);
    BI(P_F1_ENV, "f1_env", "FILTER 1 EG 2", "F1 EG2 Depth", 0);
    UNI(P_F1_KEY, "f1_key", "FILTER 1 KEY FOLLOW", "F1 Key Follow", 64);
    CH(P_F2_TYPE, "f2_type", "FILTER 2 TYPE", "Filter 2 Type", FTYPE, FT_HP12);
    UNI(P_F2_CUT, "f2_cutoff", "FILTER 2 CUTOFF", "F2 Cutoff", 20);
    UNI(P_F2_RES, "f2_reso", "FILTER 2 RESONANCE", "F2 Resonance", 0);
    BI(P_F2_ENV, "f2_env", "FILTER 2 EG 2", "F2 EG2 Depth", 0);
    UNI(P_F2_KEY, "f2_key", "FILTER 2 KEY FOLLOW", "F2 Key Follow", 64);
    CH(P_F_ROUTE, "f_route", "FILTER ROUTING", "Filter Routing", ROUTE, FR_SINGLE);
    BI(P_F_BAL, "f_balance", "FILTER BALANCE", "Filter 1/2 Bal", 0);
    UNI(P_DRIVE, "drive", "DRIVE", "Filter Drive", 16);
    UNI(P_F_LFO2, "f_lfo2", "LFO 2 TO CUTOFF", "LFO2>Cutoff", 0);
    BI(P_F_LFO3, "f_lfo3", "LFO 3 TO CUTOFF", "LFO3>Cutoff", 0);
    UNI(P_F_VEL, "f_vel", "VELOCITY TO EG 2", "Velo>EG2 Depth", 0);

    UNI(P_E1_A, "e1_a", "EG 1 ATTACK", "Amp EG Attack", 0);
    UNI(P_E1_D, "e1_d", "EG 1 DECAY", "Amp EG Decay", 64);
    UNI(P_E1_S, "e1_s", "EG 1 SUSTAIN", "Amp EG Sustain", 127);
    UNI(P_E1_R, "e1_r", "EG 1 RELEASE", "Amp EG Release", 40);
    BI(P_E1_SLOPE, "e1_slope", "EG 1 SLOPE", "Amp EG Slope", 0);
    UNI(P_E2_A, "e2_a", "EG 2 ATTACK", "Filter EG Attack", 0);
    UNI(P_E2_D, "e2_d", "EG 2 DECAY", "Filter EG Decay", 64);
    UNI(P_E2_S, "e2_s", "EG 2 SUSTAIN", "Filter EG Sust", 127);
    UNI(P_E2_R, "e2_r", "EG 2 RELEASE", "Filter EG Rel", 40);
    BI(P_E2_SLOPE, "e2_slope", "EG 2 SLOPE", "Filter EG Slope", 0);
    UNI(P_E3_A, "e3_a", "EG 3 ATTACK", "Aux EG Attack", 0);
    UNI(P_E3_D, "e3_d", "EG 3 DECAY", "Aux EG Decay", 64);
    UNI(P_E3_S, "e3_s", "EG 3 SUSTAIN", "Aux EG Sustain", 0);
    UNI(P_E3_R, "e3_r", "EG 3 RELEASE", "Aux EG Release", 40);
    BI(P_E3_SLOPE, "e3_slope", "EG 3 SLOPE", "Aux EG Slope", 0);

    UNI(P_LEVEL, "level", "PATCH VOLUME", "Patch Volume", 100);
    BI(P_PAN, "pan", "PAN", "Panorama Pos", 0);
    UNI(P_A_VEL, "a_vel", "VELOCITY TO AMP", "Velo>Amp", 40);
    UNI(P_A_LFO1, "a_lfo1", "LFO 1 TO AMP", "LFO1>Amp", 0);
    UNI(P_PAN_LFO2, "pan_lfo2", "LFO 2 TO PAN", "LFO2>Pan", 0);

    CH(P_L1_SHAPE, "l1_shape", "LFO 1 SHAPE", "LFO 1 Shape", LSHAPE, 1);
    UNI(P_L1_RATE, "l1_rate", "LFO 1 RATE", "LFO 1 Rate", 72);
    CH(P_L1_SYNC, "l1_sync", "LFO 1 CLOCK", "LFO 1 Clock", SYNCS, 0);
    CH(P_L1_MODE, "l1_mode", "LFO 1 MODE", "LFO 1 Mode", LMODE, LM_POLY);
    UNI(P_L1_DELAY, "l1_delay", "LFO 1 DELAY", "LFO 1 Delay", 0);
    CH(P_L2_SHAPE, "l2_shape", "LFO 2 SHAPE", "LFO 2 Shape", LSHAPE, 0);
    UNI(P_L2_RATE, "l2_rate", "LFO 2 RATE", "LFO 2 Rate", 50);
    CH(P_L2_SYNC, "l2_sync", "LFO 2 CLOCK", "LFO 2 Clock", SYNCS, 0);
    CH(P_L2_MODE, "l2_mode", "LFO 2 MODE", "LFO 2 Mode", LMODE, LM_RANDOM);
    UNI(P_L2_DELAY, "l2_delay", "LFO 2 DELAY", "LFO 2 Delay", 0);
    CH(P_L3_SHAPE, "l3_shape", "LFO 3 SHAPE", "LFO 3 Shape", LSHAPE, 0);
    UNI(P_L3_RATE, "l3_rate", "LFO 3 RATE", "LFO 3 Rate", 30);
    CH(P_L3_SYNC, "l3_sync", "LFO 3 CLOCK", "LFO 3 Clock", SYNCS, 0);
    CH(P_L3_MODE, "l3_mode", "LFO 3 MODE", "LFO 3 Mode", LMODE, LM_MONO);

    {
        static const char *ids[KR_NSLOT][3] = { { "m1_src", "m1_dst", "m1_amt" }, { "m2_src", "m2_dst", "m2_amt" }, { "m3_src", "m3_dst", "m3_amt" },
                                               { "m4_src", "m4_dst", "m4_amt" }, { "m5_src", "m5_dst", "m5_amt" }, { "m6_src", "m6_dst", "m6_amt" } };
        static const char *nm[KR_NSLOT][3] = { { "MOD 1 SOURCE", "MOD 1 DESTINATION", "MOD 1 AMOUNT" }, { "MOD 2 SOURCE", "MOD 2 DESTINATION", "MOD 2 AMOUNT" },
                                              { "MOD 3 SOURCE", "MOD 3 DESTINATION", "MOD 3 AMOUNT" }, { "MOD 4 SOURCE", "MOD 4 DESTINATION", "MOD 4 AMOUNT" },
                                              { "MOD 5 SOURCE", "MOD 5 DESTINATION", "MOD 5 AMOUNT" }, { "MOD 6 SOURCE", "MOD 6 DESTINATION", "MOD 6 AMOUNT" } };
        static const char *ds[KR_NSLOT][3] = { { "Mod 1 Source", "Mod 1 Dest", "Mod 1 Amount" }, { "Mod 2 Source", "Mod 2 Dest", "Mod 2 Amount" },
                                              { "Mod 3 Source", "Mod 3 Dest", "Mod 3 Amount" }, { "Mod 4 Source", "Mod 4 Dest", "Mod 4 Amount" },
                                              { "Mod 5 Source", "Mod 5 Dest", "Mod 5 Amount" }, { "Mod 6 Source", "Mod 6 Dest", "Mod 6 Amount" } };
        for (int k = 0; k < KR_NSLOT; k++) {
            CH(P_M1_SRC + 3 * k, ids[k][0], nm[k][0], ds[k][0], MSRC, MS_OFF);
            CH(P_M1_DST + 3 * k, ids[k][1], nm[k][1], ds[k][1], MDST, MD_OFF);
            BI(P_M1_AMT + 3 * k, ids[k][2], nm[k][2], ds[k][2], 0);
        }
    }

    SW(P_ARP_ON, "arp_on", "ARPEGGIATOR", "Arpeggiator", 0);
    SW(P_ARP_HOLD, "arp_hold", "ARP HOLD", "Arp Hold", 0);
    CH(P_ARP_MODE, "arp_mode", "ARP MODE", "Arp Mode", AMODE, AM_UP);
    CH(P_ARP_RANGE, "arp_range", "ARP RANGE", "Arp Range", ARANGE, 0);
    CH(P_ARP_PATTERN, "arp_pattern", "ARP PATTERN", "Arp Pattern", APAT, 0);
    CH(P_ARP_DIV, "arp_div", "ARP DIVISION", "Arp Division", ADIV, AD_16);
    UNI(P_ARP_GATE, "arp_gate", "ARP GATE", "Arp Gate Length", 64);
    UNI(P_ARP_TEMPO, "arp_tempo", "ARP TEMPO", "Arp Tempo", 62);   /* 120 BPM */
    SW(P_ARP_SYNC, "arp_sync", "ARP HOST TEMPO", "Arp Host Sync", 1);

    BI(P_EQ_LOW, "eq_low", "EQ LOW", "EQ Low Gain", 0);
    UNI(P_EQ_MIDF, "eq_midf", "EQ MID FREQUENCY", "EQ Mid Freq", 64);
    BI(P_EQ_MID, "eq_mid", "EQ MID", "EQ Mid Gain", 0);
    BI(P_EQ_HIGH, "eq_high", "EQ HIGH", "EQ High Gain", 0);
    UNI(P_EQ_LOWF, "eq_lowf", "EQ LOW FREQUENCY", "EQ Low Freq", 65);         /* 140 Hz */
    UNI(P_EQ_MIDQ, "eq_midq", "EQ MID Q", "EQ Mid Q", 42);
    UNI(P_EQ_MID2F, "eq_mid2f", "EQ MID 2 FREQUENCY", "EQ Mid 2 Freq", 93);    /* 3 kHz */
    BI(P_EQ_MID2, "eq_mid2", "EQ MID 2", "EQ Mid 2 Gain", 0);
    UNI(P_EQ_MID2Q, "eq_mid2q", "EQ MID 2 Q", "EQ Mid 2 Q", 42);
    UNI(P_EQ_HIGHF, "eq_highf", "EQ HIGH FREQUENCY", "EQ High Freq", 74);       /* 6 kHz */
    UNI(P_FMT_TUNE, "fmt_tune", "FORMANT TUNE", "Formant Tune", 64);
    UNI(P_FMT_GAIN, "fmt_gain", "FORMANT GAIN", "Formant Gain", 0);
    UNI(P_FMT_RATE, "fmt_rate", "FORMANT LFO RATE", "Formant LFO Rate", 40);
    UNI(P_FMT_DEPTH, "fmt_depth", "FORMANT LFO DEPTH", "Formant LFO Dpth", 0);
    CH(P_DST_TYPE, "dst_type", "DISTORTION TYPE", "Distortion Type", DTYPE, DT_SOFT);
    UNI(P_DST_DRIVE, "dst_drive", "DISTORTION DRIVE", "Distortion Drive", 40);
    UNI(P_DST_TONE, "dst_tone", "DISTORTION ROLLOFF", "Dist Rolloff", 100);
    UNI(P_DST_MIX, "dst_mix", "DISTORTION MIX", "Distortion Mix", 0);
    UNI(P_DST_LEVEL, "dst_level", "DISTORTION LEVEL", "Dist Level", 90);
    UNI(P_PH_RATE, "ph_rate", "PHASER RATE", "Phaser Rate", 40);
    UNI(P_PH_DEPTH, "ph_depth", "PHASER DEPTH", "Phaser Depth", 80);
    BI(P_PH_FB, "ph_fb", "PHASER FEEDBACK", "Phaser Feedback", 20);
    UNI(P_PH_MIX, "ph_mix", "PHASER MIX", "Phaser Mix", 0);
    CH(P_CH_MODE, "ch_mode", "CHORUS MODE", "Chorus Mode", CMODE, CM_CHORUS);
    UNI(P_CH_RATE, "ch_rate", "CHORUS RATE", "Chorus Rate", 36);
    UNI(P_CH_DEPTH, "ch_depth", "CHORUS DEPTH", "Chorus Depth", 64);
    BI(P_CH_FB, "ch_fb", "CHORUS FEEDBACK", "Chorus Feedback", 0);
    UNI(P_CH_MIX, "ch_mix", "CHORUS MIX", "Chorus Mix", 0);
    UNI(P_DL_TIME, "dl_time", "DELAY TIME", "Delay Time", 60);
    CH(P_DL_SYNC, "dl_sync", "DELAY CLOCK", "Delay Clock", SYNCS, 8);
    UNI(P_DL_FB, "dl_fb", "DELAY FEEDBACK", "Delay Feedback", 50);
    CHN(P_DL_PING, "dl_ping", "DELAY MODE", "Delay Mode", SWTD_DL_MODE_NAMES, SWTD_DL_NMODE, 1);
    UNI(P_DL_MIX, "dl_mix", "DELAY MIX", "Delay Mix", 0);
    CHN(P_DL_RTIME, "dl_rtime", "DELAY RIGHT TIME", "Delay R Time", SWTD_DL_RATIO_NAMES, SWTD_DL_NRATIO, 0);
    SW(P_DL_MONO, "dl_mono", "DELAY MONO", "Delay Mono", 0);
    UNI(P_RV_SIZE, "rv_size", "REVERB TIME", "Reverb Time", 60);
    UNI(P_RV_PRE, "rv_pre", "REVERB PRE-DELAY", "Reverb PreDelay", 12);
    UNI(P_RV_DARK, "rv_dark", "REVERB DARKNESS", "Reverb Darkness", 40);
    UNI(P_RV_DAMP, "rv_damp", "REVERB DAMPING", "Reverb Damping", 50);
    UNI(P_RV_MIX, "rv_mix", "REVERB MIX", "Reverb Mix", 0);

    CH(P_VOICES, "voices", "VOICES", "Voices", VOICES, 3);
    BI(P_TUNE, "tune", "MASTER TUNE", "Master Tune", 0);
    UNI(P_VOLUME, "volume", "MASTER VOLUME", "Master Volume", 100);
    SW(P_MPE, "mpe", "MPE", "MPE", 0);
    CH(P_MPE_RANGE, "mpe_range", "MPE BEND RANGE", "MPE Bend Range", MPER, 2);
    built = 1;
}

const kr_param_t *kr_param_info(int p)
{
    build();
    return p >= 0 && p < KR_NPARAM ? &table[p] : 0;
}
float kr_param_max(int p)
{
    const kr_param_t *d = kr_param_info(p);
    if (!d) return 1.0f;
    return d->kind == PK_CHOICE ? (float)(d->count - 1) : 1.0f;
}
int kr_param_find(const char *id)
{
    build();
    for (int i = 0; i < KR_NPARAM; i++) if (strcmp(table[i].id, id) == 0) return i;
    return -1;
}

float kr_tempo_of(float v) { return 58.0f + v * 127.0f; }
float kr_lfo_rate_hz(float v) { return 0.1f * powf(128.0f, v); }

float kr_eq_low_hz(float v) { return 30.0f * powf(20.0f, v); }
float kr_noise_hp_hz(float v) { return 20.0f * powf(400.0f, v); }
float kr_eq_mid_hz(float v) { return 200.0f * powf(40.0f, v); }
float kr_eq_high_hz(float v) { return 1500.0f * powf(10.6667f, v); }
float kr_eq_q(float v) { return 0.3f * powf(26.6667f, v); }
static void freq_text(float hz, char *out, int len)
{
    if (hz < 1000.0f) snprintf(out, (size_t)len, "%d Hz", (int)lrintf(hz));
    else snprintf(out, (size_t)len, "%.1f kHz", hz / 1000.0f);
}

static void time_text(float s, char *out, int len)
{
    if (s < 0.995f) snprintf(out, (size_t)len, "%d ms", (int)lrintf(s * 1000.0f));
    else snprintf(out, (size_t)len, "%.2f s", s);
}

void kr_value_text(int p, float v, char *out, int len)
{
    const kr_param_t *d = kr_param_info(p);
    if (!d) { snprintf(out, (size_t)len, "-"); return; }
    if (d->kind == PK_CHOICE || d->kind == PK_SWITCH) {
        int i = (int)lrintf(v);
        if (i < 0) i = 0;
        if (i >= d->count) i = d->count - 1;
        snprintf(out, (size_t)len, "%s", d->choice[i]);
        return;
    }
    switch (p) {
    case P_ARP_TEMPO: snprintf(out, (size_t)len, "%d BPM", (int)lrintf(kr_tempo_of(v))); return;
    case P_O2_DETUNE: case P_DUAL_DET: snprintf(out, (size_t)len, "%+d cent", (int)lrintf(kr_bip(v) * 50.0f)); return;
    case P_S1_DETUNE: case P_S2_DETUNE: snprintf(out, (size_t)len, "%+d cent", (int)lrintf(kr_bip(v) * 50.0f)); return;
    case P_TUNE: snprintf(out, (size_t)len, "%.1f Hz", 440.0 * pow(2.0, kr_bip(v) * 50.0 / 1200.0)); return;
    case P_L1_RATE: case P_L2_RATE: case P_L3_RATE: snprintf(out, (size_t)len, "%.2f Hz", kr_lfo_rate_hz(v)); return;
    case P_GLIDE: if (v < 0.004f) snprintf(out, (size_t)len, "Off"); else time_text(2.5f * v * v, out, len); return;
    case P_E1_A: case P_E2_A: case P_E3_A: case P_E1_D: case P_E2_D: case P_E3_D: case P_E1_R: case P_E2_R: case P_E3_R:
        time_text(0.0005f + 12.0f * v * v * v, out, len); return;
    case P_L1_DELAY: case P_L2_DELAY: time_text(5.0f * v * v, out, len); return;
    case P_DL_TIME: time_text(0.002f + 2.7f * v * v, out, len); return;
    case P_RV_SIZE: snprintf(out, (size_t)len, "%.1f s", 0.3f + 19.7f * v * v * v); return;
    case P_RV_PRE: time_text(1.0f * v * v, out, len); return;
    case P_EQ_MIDF: case P_EQ_MID2F: freq_text(kr_eq_mid_hz(v), out, len); return;
    case P_EQ_LOWF: freq_text(kr_eq_low_hz(v), out, len); return;
    case P_NOISE_HP: if (v < 0.004f) { snprintf(out, (size_t)len, "off"); return; } freq_text(kr_noise_hp_hz(v), out, len); return;
    case P_EQ_HIGHF: freq_text(kr_eq_high_hz(v), out, len); return;
    case P_EQ_MIDQ: case P_EQ_MID2Q: snprintf(out, (size_t)len, "Q %.2f", kr_eq_q(v)); return;
    case P_EQ_LOW: case P_EQ_MID: case P_EQ_HIGH: case P_EQ_MID2: snprintf(out, (size_t)len, "%+.1f dB", kr_bip(v) * 18.0f); return;
    case P_DL_MIX: snprintf(out, (size_t)len, "%d %%", (int)lrintf(v * 50.0f)); return;
    case P_DST_MIX: case P_PH_MIX: case P_CH_MIX: case P_RV_MIX:
        snprintf(out, (size_t)len, "%d %%", (int)lrintf(v * 100.0f)); return;
    case P_F_BAL: {
        int b = kr_u127(v) - 64;
        if (b == -64) snprintf(out, (size_t)len, "F1");
        else if (b == 63) snprintf(out, (size_t)len, "F2");
        else snprintf(out, (size_t)len, "%+d", b);
        return;
    }
    case P_PAN: {
        int b = kr_u127(v) - 64;
        if (b == 0) snprintf(out, (size_t)len, "Center");
        else snprintf(out, (size_t)len, b < 0 ? "L%d" : "R%d", b < 0 ? -b : b);
        return;
    }
    default: break;
    }
    if (d->kind == PK_BI) { int b = kr_u127(v) - 64; snprintf(out, (size_t)len, b == 0 ? "0" : "%+d", b); return; }
    snprintf(out, (size_t)len, "%d", kr_u127(v));
}
