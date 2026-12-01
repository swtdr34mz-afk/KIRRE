#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 swtdr34mz (KIRRE)
"""The factory patches (a knob 0..127, a bipolar one -64..+63, a choice by its name), made into
dsp/presets.c:   python3 tools/make_presets.py > dsp/presets.c
tools/levels.json (tools/calibrate.sh) sets each patch's PATCH VOLUME so they all play about as loud."""
import json, os, subprocess, tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

def table():
    exe = os.path.join(tempfile.gettempdir(), "kirre_params_dump")
    subprocess.run(["cc", "-O1", "-o", exe, os.path.join(ROOT, "tools/params_dump.c"), os.path.join(ROOT, "dsp/params.c"), "-lm"], check=True)
    return {p["id"]: p for p in json.loads(subprocess.run([exe], capture_output=True, text=True, check=True).stdout)}

T = table()
PRESETS = []

def norm(pid, v):
    p = T[pid]
    k = p["kind"]
    if k == 0: return max(0, min(127, int(v))) / 127.0
    if k == 1: return (max(-64, min(63, int(v))) + 64) / 127.0
    if k == 3: return 1.0 if v else 0.0
    if isinstance(v, str):
        if v not in p["choices"]: raise SystemExit(f"{pid}: no choice '{v}' in {p['choices']}")
        return float(p["choices"].index(v))
    return float(v)

def patch(name, cat, *parts, **kv):
    d = {}
    for part in parts:
        for k, v in part.items():
            if k == "_mods":
                d.setdefault("_mods", []).extend(v)
            else:
                d[k] = v
    d.update(kv)
    mods = d.pop("_mods", [])
    for i, (src, dst, amt) in enumerate(mods):
        d[f"m{i+1}_src"] = src; d[f"m{i+1}_dst"] = dst; d[f"m{i+1}_amt"] = amt
    for k in d:
        if k not in T: raise SystemExit(f"{name}: no parameter '{k}'")
    PRESETS.append((name, cat, d))

def semi(n): return "0" if n == 0 else f"{n:+d}"

# ------------------------------------------------------------------------------------------- builders ---
def o1(saw=100, wlvl=0, wave=None, pulse=0, pw=64, tune=0, lfo1=0, lfo2=0):
    d = {"o1_saw": saw, "o1_wlevel": wlvl, "o1_pulse": pulse, "o1_pw": pw, "o1_tune": semi(tune), "o1_lfo1": lfo1, "o1_lfo2": lfo2}
    if wave: d["o1_wave"] = wave
    return d
def o2(saw=0, wlvl=0, wave=None, pulse=0, pw=64, tune=0, detune=6, lfo1=0, lfo2=0):
    d = {"o2_saw": saw, "o2_wlevel": wlvl, "o2_pulse": pulse, "o2_pw": pw, "o2_tune": semi(tune), "o2_detune": detune, "o2_lfo1": lfo1, "o2_lfo2": lfo2}
    if wave: d["o2_wave"] = wave
    return d
def sub1(shape="Square", level=60, oct="-1 Oct", detune=0): return {"s1_shape": shape, "s1_level": level, "s1_oct": oct, "s1_detune": detune}
def sub2(shape="Saw", level=60, oct="-1 Oct", detune=0): return {"s2_shape": shape, "s2_level": level, "s2_oct": oct, "s2_detune": detune}
def hyper(intensity=90, spread=56, sub=0): return {"mode": "Hypersaw", "hs_intensity": intensity, "hs_spread": spread, "hs_sub": sub}
def common(sync=0, fm=0, aux="Noise", auxl=0): return {"sync": sync, "fm": fm, "aux_mode": aux, "aux_level": auxl}
def f1(type="LP 24", cut=127, res=0, env=0, key=64): return {"f1_type": type, "f1_cutoff": cut, "f1_reso": res, "f1_env": env, "f1_key": key}
def f2(type="HP 12", cut=20, res=0, env=0, key=64): return {"f2_type": type, "f2_cutoff": cut, "f2_reso": res, "f2_env": env, "f2_key": key}
def route(r="Single", bal=0, drive=16, lfo2=0, lfo3=0, vel=0):
    return {"f_route": r, "f_balance": bal, "drive": drive, "f_lfo2": lfo2, "f_lfo3": lfo3, "f_vel": vel}
def eg(n, a=0, d=64, s=127, r=40, slope=0): return {f"e{n}_a": a, f"e{n}_d": d, f"e{n}_s": s, f"e{n}_r": r, f"e{n}_slope": slope}
def amp(a=0, d=64, s=127, r=40, slope=0, vel=40, level=100, lfo1=0, panlfo=0):
    d_ = eg(1, a, d, s, r, slope); d_.update({"a_vel": vel, "level": level, "a_lfo1": lfo1, "pan_lfo2": panlfo}); return d_
def lfo(n, shape="Sine", rate=64, sync="Off", mode=None, delay=0):
    d = {f"l{n}_shape": shape, f"l{n}_rate": rate, f"l{n}_sync": sync}
    if mode: d[f"l{n}_mode"] = mode
    if n < 3: d[f"l{n}_delay"] = delay
    return d
def mods(*m): return {"_mods": list(m)}
def dual(det=8, pano=80): return {"dual": 1, "dual_detune": det, "panorama": pano}
def mono(glide=30): return {"mono": 1, "glide": glide}
def glide(t): return {"glide": t}
def eq(low=0, midf=64, mid=0, high=0): return {"eq_low": low, "eq_midf": midf, "eq_mid": mid, "eq_high": high}
def formant(tune=64, gain=60, rate=40, depth=0): return {"fmt_tune": tune, "fmt_gain": gain, "fmt_rate": rate, "fmt_depth": depth}
def dist(type="Soft Rectifier", drive=40, tone=100, mix=50, level=90): return {"dst_type": type, "dst_drive": drive, "dst_tone": tone, "dst_mix": mix, "dst_level": level}
def phaser(rate=30, depth=80, fb=20, mix=50): return {"ph_rate": rate, "ph_depth": depth, "ph_fb": fb, "ph_mix": mix}
def chorus(mode="Chorus", rate=36, depth=64, fb=0, mix=50): return {"ch_mode": mode, "ch_rate": rate, "ch_depth": depth, "ch_fb": fb, "ch_mix": mix}
def delay(mix=40, sync="1/8.", fb=50, ping="Ping-Pong", time=60): return {"dl_mix": mix, "dl_sync": sync, "dl_fb": fb, "dl_ping": ping, "dl_time": time}
def reverb(mix=24, size=60, pre=12, dark=40, damp=50): return {"rv_mix": mix, "rv_size": size, "rv_pre": pre, "rv_dark": dark, "rv_damp": damp}
def arp(mode="Up", range="1 Oct", pattern="Straight", div="1/16", gate=64, hold=0):
    return {"arp_on": 1, "arp_mode": mode, "arp_range": range, "arp_pattern": pattern, "arp_div": div, "arp_gate": gate, "arp_hold": hold}

# ---------------------------------------------------------------------------------------------- INIT ---
patch("Init Patch", "INIT")

# ------------------------------------------------------------------------------- the first ten: the best ---
patch("Kirre Wall", "PAD", hyper(100, 62, 1), o1(saw=110), o2(saw=60, tune=12, detune=10), dual(10, 100),
      f1(cut=88, res=14, env=22), eg(2, a=40, d=80, s=80, r=70), amp(a=34, d=80, s=120, r=76), route(drive=24),
      lfo(2, "Triangle", 22, mode="Random"), route(lfo2=10), chorus(mix=36, depth=72), delay(26, "1/4.", 46), reverb(22, 70))
patch("Glass Choir", "PAD", o1(saw=0, wlvl=110, wave="Vocal 03"), o2(saw=0, wlvl=96, wave="Vocal 09", detune=12), dual(12, 96),
      f1(type="LP 12", cut=96, res=10, env=10), eg(2, a=70, d=90, s=96, r=80), amp(a=56, d=90, s=118, r=84, slope=-6),
      lfo(3, "Smooth Rnd", 26, mode="Poly"), mods(("LFO 3", "Osc 1 Wave", 10), ("Mod Wheel", "Osc 2 Wave", 22), ("LFO 2", "F1 Cutoff", 14)),
      lfo(2, "Sine", 30, mode="Random"), chorus(mix=40, rate=24, depth=80), reverb(32, 84, pre=20, dark=50))
patch("Velvet Ladder Bass", "BASS", o1(saw=118), o2(saw=0, pulse=70, pw=40, tune=-12, detune=4), sub1("Square", 84),
      f1(cut=38, res=46, env=36, key=80), eg(2, a=0, d=52, s=30, r=30), amp(d=70, s=120, r=22, vel=56), mono(18), route(drive=58),
      mods(("Velocity", "F1 Cutoff", 20)))
patch("Pluck Garden", "PLUCK", o1(saw=40, wlvl=110, wave="FM 06"), o2(saw=0, wlvl=70, wave="Overtone 08", tune=12, detune=8),
      f1(cut=56, res=20, env=44), eg(2, a=0, d=50, s=0, r=46), amp(d=62, s=0, r=58, vel=60), route(vel=60),
      delay(42, "1/8.", 54), reverb(20, 64), dual(6, 70))
patch("Dual Stereo Sweep", "POLY", o1(saw=100, pulse=60, pw=50, lfo2=30), o2(saw=90, detune=14), route("Dual Stereo", bal=25, drive=30, lfo3=40),
      f1(type="LP 24", cut=64, res=40, env=18), f2(type="BP 24", cut=74, res=46, env=18), lfo(3, "Triangle", 18, mode="Mono"),
      eg(2, d=74, s=60, r=60), amp(a=8, d=80, s=118, r=62), mods(("LFO 3", "Filter Bal", -40)), delay(30, "1/4", 44), reverb(18, 60))
patch("Trance Gate Pad", "ARP", hyper(110, 70, 0), o1(saw=110), dual(12, 110), f1(cut=82, res=16, env=16), eg(2, d=70, s=90, r=40),
      amp(a=0, d=60, s=127, r=24), arp("Chord", "1 Oct", "Trance Gate", "1/16", 70), delay(30, "1/8.", 44), reverb(16, 60))
patch("Hollow Brass", "POLY", o1(saw=100, pulse=50, pw=40), o2(saw=84, detune=10), f1(cut=58, res=10, env=34, key=80),
      eg(2, a=18, d=64, s=70, r=40, slope=-10), amp(a=12, d=70, s=118, r=40, slope=-4, vel=64), dual(6, 60), route(drive=36, vel=40),
      lfo(1, "Triangle", 76, delay=60), o1(saw=100, pulse=50, pw=40, lfo1=6), chorus(mix=26), reverb(16, 54))
patch("Organ Drift", "KEYS", o1(saw=0, wlvl=110, wave="Organ 06"), o2(saw=0, wlvl=70, wave="Organ 03", tune=12, detune=4),
      f1(cut=112, res=0), amp(d=60, s=127, r=24, vel=0), phaser(rate=46, depth=70, fb=24, mix=40), chorus("Chorus", 70, 40, mix=30),
      dist("Soft Rectifier", 26, 90, 22), reverb(16, 46))
patch("Bell Tower", "KEYS", o1(saw=0, wlvl=110, wave="Metal 05"), o2(saw=0, wlvl=74, wave="Metal 12", tune=19, detune=10),
      f1(cut=108, res=6), amp(d=104, s=0, r=96, vel=70), dual(10, 80), delay(26, "1/4.", 40), reverb(38, 96, pre=28, dark=60))
patch("Acid Kirre", "BASS", o1(saw=120), sub1("Square", 40), f1(cut=30, res=96, env=48, key=60), eg(2, d=40, s=0, r=30),
      amp(d=60, s=110, r=20, vel=70), mono(14), route(drive=70, vel=70), dist("Gnasher", 34, 70, 34), delay(24, "1/16", 40),
      arp("Up", "2 Oct", "Accent 3", "1/16", 50))

# ---------------------------------------------------------------------------------------------- LEAD ---
patch("Sync Hunter", "LEAD", o1(saw=110), o2(saw=0, pulse=40, tune=-12), common(sync=1), mono(26), f1(cut=92, res=24, env=18),
      eg(2, d=60, s=80), amp(r=34), lfo(1, "Triangle", 74, delay=70), o1(saw=110, lfo1=8), mods(("EG 3 Aux", "Osc 1 Pitch", 22)),
      eg(3, d=58, s=0), delay(30, "1/8.", 40), reverb(12, 50))
patch("Hypersaw Lead", "LEAD", hyper(96, 48, 0), o1(saw=110), mono(20), f1(cut=100, res=12, env=14), amp(r=40), lfo(1, delay=64),
      o1(saw=110, lfo1=7), chorus(mix=24), delay(36, "1/8.", 46), reverb(12, 56))
patch("FM Whistle", "LEAD", o1(saw=0, wlvl=110, wave="Basic 01"), o2(saw=0, wlvl=0, wave="Basic 01", tune=12), common(fm=40), mono(24),
      f1(cut=120), amp(a=6, r=40), lfo(1, "Sine", 80, delay=70), o1(saw=0, wlvl=110, wave="Basic 01", lfo1=10),
      mods(("Mod Wheel", "FM", 40)), delay(40, "1/8.", 46), reverb(18, 64))
patch("Gnash Lead", "LEAD", o1(saw=100, pulse=60, pw=30), o2(saw=80, detune=14), mono(16), f1(cut=82, res=30, env=20),
      dist("Gnasher", 50, 70, 48), amp(r=30), delay(28, "1/8", 36), reverb(10, 40))
patch("Vowel Lead", "LEAD", o1(saw=0, wlvl=110, wave="Vocal 05"), o2(saw=60, detune=10), mono(22), f1(cut=100, res=16),
      formant(30, 70, 26, 70), amp(a=4, r=36), lfo(1, delay=50), o1(saw=0, wlvl=110, wave="Vocal 05", lfo1=8),
      mods(("Mod Wheel", "Osc 1 Wave", 26)), delay(34, "1/8.", 44), reverb(14, 50))

# ----------------------------------------------------------------------------------------------- PAD ---
patch("Slow Silk", "PAD", o1(saw=90, pulse=50, lfo2=30), o2(saw=80, detune=16), dual(10, 100), f1(type="LP 12", cut=70, res=10, env=20),
      eg(2, a=80, d=100, s=70, r=90), amp(a=76, d=100, s=118, r=96), lfo(2, "Sine", 20, mode="Random"), chorus(mix=40), reverb(30, 86))
patch("Ice Field", "PAD", o1(saw=0, wlvl=110, wave="Digital 06"), o2(saw=0, wlvl=90, wave="Overtone 10", tune=12, detune=10), dual(10, 110),
      f1(cut=90, res=20), lfo(3, "Smooth Rnd", 20, mode="Poly"), mods(("LFO 3", "Osc 1 Wave", 16), ("LFO 2", "Pan", 30)),
      amp(a=70, d=90, s=118, r=96), phaser(rate=14, depth=90, fb=30, mix=30), reverb(34, 100, pre=30, dark=56))
patch("Warm Strings", "PAD", o1(saw=110), o2(saw=100, detune=18), dual(14, 100), f1(cut=74, res=4, env=10, key=90),
      eg(2, a=40, d=80, s=90, r=70), amp(a=46, d=80, s=124, r=70), chorus(mix=46, rate=30, depth=80), reverb(26, 74), eq(low=-6, high=4))
patch("Formant Clouds", "PAD", o1(saw=80, wlvl=80, wave="Vocal 11"), o2(saw=0, wlvl=80, wave="Vocal 14", detune=12), dual(10, 100),
      f1(cut=84), formant(50, 60, 18, 90), amp(a=80, d=100, s=118, r=100), reverb(34, 90))
patch("Dark Matter", "PAD", hyper(70, 30, 1), o1(saw=110), o2(saw=0, wlvl=80, wave="Metal 02", tune=-12), f1(cut=46, res=34, env=20),
      route(lfo3=24, drive=40), lfo(3, "Smooth Rnd", 14), amp(a=90, d=100, s=118, r=100), eg(2, a=90, d=100, s=80, r=100),
      reverb(30, 100, dark=90), delay(20, "1/2", 50))

# ---------------------------------------------------------------------------------------------- BASS ---
patch("Sub Pressure", "BASS", o1(saw=0, wlvl=110, wave="Basic 01"), sub1("Triangle", 90), f1(cut=50), mono(10),
      amp(d=60, s=127, r=18, vel=30), route(drive=50), mods(("Velocity", "Drive", 20)))
patch("Pulse Bass", "BASS", o1(saw=0, pulse=110, pw=40, lfo2=20), sub1("Square", 70), f1(cut=44, res=30, env=40, key=70),
      eg(2, d=46, s=20, r=24), amp(d=60, s=120, r=16), mono(8), lfo(2, "Triangle", 40))
patch("Reese Kirre", "BASS", o1(saw=110), o2(saw=110, detune=20), dual(14, 60), f1(cut=56, res=20), mono(16), route(drive=60),
      lfo(3, "Sine", 12), mods(("LFO 3", "F1 Cutoff", 14)), amp(r=20))
patch("FM Slap", "BASS", o1(saw=0, wlvl=110, wave="FM 03"), o2(saw=0, wlvl=0, wave="Basic 01", tune=-12), common(fm=30),
      mods(("EG 3 Aux", "FM", 40)), eg(3, d=40, s=0), f1(cut=80, env=20), eg(2, d=40, s=40), amp(d=60, s=100, r=20, vel=60), mono(8))
patch("Hyper Bass", "BASS", hyper(60, 30, 1), o1(saw=110), sub1("Square", 60), f1(cut=48, res=26, env=40), eg(2, d=50, s=20, r=30),
      amp(d=60, s=110, r=20), mono(12), route(drive=50))

# ------------------------------------------------------------------------------------- KEYS / POLY ---
patch("Electric Tines", "KEYS", o1(saw=0, wlvl=110, wave="FM 02"), o2(saw=0, wlvl=50, wave="Overtone 06", tune=12), f1(cut=100),
      amp(d=90, s=40, r=60, vel=80), mods(("Velocity", "Osc 1 Wave", 10)), phaser(rate=30, depth=50, mix=24), reverb(16, 50))
patch("Poly Stab", "POLY", o1(saw=110), o2(saw=100, tune=7, detune=10), f1(cut=62, res=24, env=40), eg(2, d=44, s=10, r=30),
      amp(d=50, s=0, r=40, vel=60), delay(36, "1/8.", 48), reverb(16, 50))
patch("Soft Comp", "POLY", o1(saw=80, pulse=60, pw=50), o2(saw=60, detune=10), f1(type="LP 12", cut=70, res=6, env=26),
      eg(2, d=60, s=40, r=40), amp(a=4, d=70, s=90, r=50), dual(8, 70), chorus(mix=30), reverb(16, 50))
patch("Digital Harp", "PLUCK", o1(saw=0, wlvl=110, wave="Digital 10"), o2(saw=0, wlvl=70, wave="Overtone 15", tune=12), f1(cut=80, env=30),
      eg(2, d=56, s=0, r=50), amp(d=80, s=0, r=70, vel=60), delay(40, "1/8", 50), reverb(26, 70))
patch("Clav Kirre", "KEYS", o1(saw=0, pulse=110, pw=24), f1(type="BP 12", cut=90, res=30, env=20, key=100), eg(2, d=40, s=20, r=20),
      amp(d=50, s=50, r=16, vel=70), phaser(rate=40, depth=60, mix=26))

# ----------------------------------------------------------------------------------------------- ARP ---
patch("Arp Sparkle", "ARP", o1(saw=40, wlvl=110, wave="Overtone 05"), f1(cut=90, env=20), eg(2, d=40, s=20), amp(d=56, s=20, r=40),
      arp("Up&Down", "3 Oct", "Accent 1", "1/16", 50), delay(44, "1/8.", 56), reverb(20, 70))
patch("Gallop Run", "ARP", o1(saw=110), o2(saw=0, pulse=80, tune=12), f1(cut=60, res=40, env=40), eg(2, d=36, s=10), amp(d=40, s=0, r=24),
      arp("Up", "2 Oct", "Gallop", "1/16", 60), delay(30, "1/8.", 40))
patch("Random Bits", "ARP", o1(saw=0, wlvl=110, wave="Digital 02"), f1(cut=80, res=30, env=30), eg(2, d=30, s=0), amp(d=40, s=0, r=30),
      arp("Random", "2 Oct", "Random Velo", "1/16", 40), delay(40, "1/16T", 50), reverb(16, 50))

# ------------------------------------------------------------------------------------------------ FX ---
patch("Ring Lab", "FX", o1(saw=60, pulse=40), o2(saw=0, wlvl=80, wave="Metal 03", tune=7), common(aux="Ring Mod", auxl=110),
      f1(cut=100, res=20), lfo(1, "S&H", 80), mods(("LFO 1", "Osc 2 Pitch", 20)), amp(r=60), delay(40, "1/16", 60), reverb(20, 70))
patch("Noise Wind", "FX", o1(saw=0), common(auxl=110), f1(type="BP 24", cut=60, res=80), route(lfo3=50), lfo(3, "Smooth Rnd", 30),
      amp(a=60, r=100), reverb(40, 100))
patch("Crushed Saw", "FX", o1(saw=110), o2(saw=90, detune=12), f1(cut=100), dist("Bit Crusher II", 60, 80, 70), amp(r=30),
      delay(30, "1/8", 40))
patch("Laser Drop", "FX", o1(saw=110), mods(("EG 3 Aux", "Pitch", 60)), eg(3, d=70, s=0), f1(cut=110), amp(d=74, s=0, r=60), delay(44, "1/8.", 50))

# ---------------------------------------------------------------------------------------------- out ---
def main():
    levels = {}
    lp = os.path.join(ROOT, "tools/levels.json")
    if os.path.exists(lp) and not os.environ.get("KR_NOLEVELS"):
        levels = json.load(open(lp))
    out = []
    w = out.append
    w("/* SPDX-License-Identifier: MPL-2.0\n * Copyright (C) 2026 swtdr34mz (KIRRE) */")
    w("/* Made by tools/make_presets.py - not to be edited by hand. */")
    w('#include "presets.h"')
    w("#include <string.h>\n")
    w("typedef struct { const char *id; float v; } kv_t;\n")
    for i, (name, cat, d) in enumerate(PRESETS):
        d = dict(d)
        if name in levels:
            d["level"] = int(round(max(20, min(127, d.get("level", 100) * 10 ** (levels[name] / 40.0)))))
        w(f"static const kv_t P{i}[] = {{")
        for k, v in d.items():
            w(f'    {{ "{k}", {norm(k, v):.6f}f }},')
        w("    { 0, 0 } };")
    w("\nconst kr_preset_t KR_PRESETS[] = {")
    for name, cat, d in PRESETS: w(f'    {{ "{name}", "{cat}" }},')
    w("};")
    w(f"const int KR_NPRESETS = {len(PRESETS)};")
    w("static const kv_t *const PV[] = { " + ", ".join(f"P{i}" for i in range(len(PRESETS))) + " };\n")
    w("void kr_preset_values(int i, float *v)")
    w("{")
    w("    static int idx[%d][160];" % len(PRESETS))
    w("    static int ready = 0;")
    w("    if (!ready) {")
    w("        for (int p = 0; p < KR_NPRESETS; p++)")
    w("            for (int k = 0; PV[p][k].id && k < 160; k++) idx[p][k] = kr_param_find(PV[p][k].id);")
    w("        ready = 1;")
    w("    }")
    w("    for (int k = 0; k < KR_NPARAM; k++) v[k] = kr_param_info(k)->def;")
    w("    if (i < 0 || i >= KR_NPRESETS) return;")
    w("    for (int k = 0; PV[i][k].id && k < 160; k++) if (idx[i][k] >= 0) v[idx[i][k]] = PV[i][k].v;")
    w("}")
    for name, cat, d in PRESETS:
        if len(d) >= 160: raise SystemExit(f"{name}: too many values")
        if len(name) > 18: raise SystemExit(f"{name}: a name has 18 characters at the most")
    print("\n".join(out))

main()
