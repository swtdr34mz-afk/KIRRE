/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (KIRRE) */
/* The panel: its picture (Plates.h) with everything still on it - lacquer, print, knobs, dark keys - and over it what
 * moves: which part stands where comes from PanelLayout.h, what each sets is told here. And what the screens show. */
#include "PluginEditor.h"
#include "SwtdGesture.h"
#include "Plates.h"
#include "Theme.h"
#include <cmath>
#include <algorithm>
#include <complex>

using namespace kr_ui;
using juce::Colour;
using namespace kr_theme;
using juce::Justification;

namespace {
constexpr float PI = 3.14159265f;
template <class T, size_t N> const T &find(const T (&list)[N], const juce::String &id)
{
    for (auto &x : list) if (id == x.id) return x;
    jassertfalse;                            /* (the layout and the code know the same names) */
    return list[0];
}
/* the screens' ink: bright, and the smaller print */
const Colour INK(0xffdcf2ff), DIM(0xff8cc4f5);

void mono(juce::Graphics &g, const juce::String &t, juce::Rectangle<float> r, float size, Colour c, Justification j)
{
    auto f = juce::Font(juce::FontOptions(Fonts::get().mono).withHeight(size * 1.12f));
    const float w = juce::GlyphArrangement::getStringWidth(f, t);
    if (w > r.getWidth() && w > 0) f = f.withHorizontalScale(juce::jmax(0.7f, r.getWidth() / w));
    g.setFont(f); g.setColour(c);
    g.drawText(t, r, j, false);
}
void trace(juce::Graphics &g, const juce::Path &p, float w = 2.4f)
{
    for (float k : { 4.6f, 3.4f, 2.4f, 1.6f }) {   /* (its glow: soft, no edge) */
        g.setColour(DIM.withAlpha(0.07f)); g.strokePath(p, juce::PathStrokeType(w * k, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    g.setColour(INK); g.strokePath(p, juce::PathStrokeType(w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}
juce::String value(KrProcessor &P, int p) { return krValueText(p, P.value(p)); }
}

PanelView::PanelView(Shell &s) : shell(s)
{
    setOpaque(true);
    setSize((int)W, (int)H);
    build();
    buildScreens();
}

Knob *PanelView::knob(const juce::String &id, std::function<int()> t, const juce::String &tip, int second, const juce::String &tip2)
{
    auto &at = find(kr_layout::KNOBS, id);
    Names *n = nullptr;
    if (second >= 0) {
        /* two names: the lower one, taken, puts the knob on the second parameter */
        n = own(new Names(*this));
        names.push_back(n);
        place(n, { at.x - at.labelW * 0.5f, at.y + at.r * 1.17f + 7.0f, at.labelW, 48.0f });
        n->name[0] = tip; n->name[1] = tip2;
        n->param[0] = t(); n->param[1] = second;
        n->setTitle(id);
        n->setMouseCursor(juce::MouseCursor::PointingHandCursor);
        t = [n, t, second] { return n->second ? second : t(); };
    }
    auto *k = own(new Knob(shell, std::move(t), tip, at.r, at.black));
    k->at = { at.x, at.y };
    controls.push_back(k);
    const int size = 2 * (int)std::ceil(at.r + Knob::MARGIN);
    k->setBounds((int)std::lround(at.x) - size / 2, (int)std::lround(at.y) - size / 2, size, size);
    k->setTitle(id);
    if (n) n->knob = k;
    return k;
}

void PanelView::flip(const juce::String &id, bool second)
{
    for (auto *n : names) if (n->getTitle() == id) n->set(second);
}

Key *PanelView::key(const juce::String &id, std::function<void()> press, std::function<float()> lit, int param)
{
    auto &at = find(kr_layout::KEYS, id);
    auto *k = own(new Key(*this, id, { at.x - at.w * 0.5f, at.y - at.h * 0.5f, at.w, at.h }));
    keys.push_back(k);
    place(k, k->key.expanded(Key::MARGIN));
    k->onPress = std::move(press);
    k->lit = std::move(lit);
    if (param >= 0) k->param = [param] { return param; };
    return k;
}

Screen *PanelView::screen(const juce::String &id, std::function<void(juce::Graphics &, juce::Rectangle<float>)> draw, std::function<juce::String()> what)
{
    auto &at = find(kr_layout::SCREENS, id);
    auto *sc = own(new Screen());
    screens.push_back(sc);
    sc->glass = false;                       /* (it is in the picture) */
    sc->draw = std::move(draw);
    sc->key = std::move(what);
    place(sc, { at.x, at.y, at.w, at.h });
    sc->setTitle(id);
    return sc;
}

std::vector<szoom::Section> PanelView::zoomSections() const
{
    std::vector<szoom::Section> v;
    auto f = Fonts::get().text(30.0f);
    for (auto &s : kr_layout::SECTIONS) {
        const float w = juce::GlyphArrangement::getStringWidth(f, s.name);
        v.push_back({ { s.x, s.y, s.w, s.h }, { s.tx - w * 0.5f - 4.0f, s.ty - 15.0f, w + 24.0f, 30.0f } });
    }
    return v;
}

juce::Rectangle<float> PanelView::sectionArea(const juce::String &name) const
{
    for (auto &s : kr_layout::SECTIONS) if (name.equalsIgnoreCase(s.name)) return { s.x, s.y, s.w, s.h };
    return {};
}

/* --------------------------------------------------------------------------- what everything sets --- */
void PanelView::build()
{
    auto &S = shell;
    auto &P = S.proc;
    auto fixed = [](int p) { return std::function<int()>([p] { return p; }); };
    auto onoff = [&P](int p) { return [&P, p] { return P.value(p) > 0.5f ? 1.0f : 0.0f; }; };
    auto set = [&S, &P](int p, float v) {
        auto *par = P.param(p);
        swtd::gestureBegin(par); P.setValue(p, v); swtd::gestureEnd(par);
        S.touched(p);
    };
    auto toggle = [&P, set](int p) { return [&P, set, p] { set(p, P.value(p) > 0.5f ? 0.0f : 1.0f); }; };
    auto choice = [&P](int p) { return (int)std::lround(P.value(p)); };
    /* (a key that picks a part: lit while its part is the one the knobs show; one of its group is always lit) */
    auto sw = [&](const char *id, int p) { key(id, toggle(p), onoff(p), p); };

    /* ---- the top */
    knob("Volume", fixed(P_VOLUME), "volume", P_TUNE, "tune");
    knob("Drive", fixed(P_DRIVE), "filter drive", P_FM, "fm");
    sw("Dual Mode", P_DUAL); sw("Osc Sync", P_SYNC); sw("Mono", P_MONO); keys.back()->name = "voice mono"; sw("MPE", P_MPE);
    knob("Glide", fixed(P_GLIDE), "glide", P_PANORAMA, "voice width");
    knob("Dual Detune", fixed(P_DUAL_DET), "voice detune");
    knob("Voices", fixed(P_VOICES), "voices", P_BEND, "bend");
    key("On", toggle(P_ARP_ON), [&P] {
        if (P.value(P_ARP_ON) < 0.5f) return 0.0f;
        const int st = P.arpStep.load();
        return st < 0 || (st & 1) == 0 ? 1.0f : 0.45f;
    }, P_ARP_ON);
    sw("Hold", P_ARP_HOLD); sw("Sync", P_ARP_SYNC);
    keys.back()->name = "arp sync";
    knob("Mode", fixed(P_ARP_MODE), "arp mode", P_ARP_RANGE, "range");
    knob("Pattern", fixed(P_ARP_PATTERN), "pattern", P_ARP_DIV, "division");
    knob("Gate", fixed(P_ARP_GATE), "gate", P_ARP_TEMPO, "tempo");

    key("prev", [&S] { S.stepPatch(-1); })->name = "previous patch";
    key("next", [&S] { S.stepPatch(1); })->name = "next patch";
    key("Write", [&S] { S.startWrite(); });
    key("Compare", [&S, &P] { P.toggleCompare(); S.lastTouched = -1; S.message.clear(); }, [&P] { return P.comparing ? 1.0f : 0.0f; });
    auto *browse = key("Browse", {});
    browse->onPress = [&S, browse] { S.choosePatch(browse); };
    key("Faders", [&S] { S.setPalette(true); });
    {
        auto *dial = own(new DataKnob(S, 23.0f));
        dial->setBounds((int)(W * 0.5f) - 30, 300 - 30, 60, 60);
        dial->setTitle("value");
    }

    /* ---- the oscillators and their subs */
    for (int o = 0; o < 2; o++) {
        const juce::String k = o ? "o2 " : "o1 ", s = o ? "sub2 " : "sub1 ", osc = o ? "osc 2 " : "osc 1 ";
        const int S0 = o ? P_S2_SHAPE : P_S1_SHAPE;
        knob(k + "Tune", fixed(o ? P_O2_TUNE : P_O1_TUNE), osc + "tune", o ? P_O2_LFO1 : P_O1_LFO1, "vibrato");
        knob(k + "Wavetable", fixed(o ? P_O2_WAVE : P_O1_WAVE), "wavetable");
        knob(k + "Pulse Width", fixed(o ? P_O2_PW : P_O1_PW), osc + "width", o ? P_O2_LFO2 : P_O1_LFO2, "pwm");
        knob(k + "Saw Level", fixed(o ? P_O2_SAW : P_O1_SAW), osc + "saw");
        knob(k + "Wave Level", fixed(o ? P_O2_WLVL : P_O1_WLVL), osc + "wave");
        knob(k + "Pulse Level", fixed(o ? P_O2_PULSE : P_O1_PULSE), osc + "pulse");
        static const char *const SH[4] = { "saw", "sqr", "pls", "tri" };
        for (int i = 0; i < 4; i++)
            key(s + SH[i], [set, S0, i] { set(S0, (float)i); }, [choice, S0, i] { return choice(S0) == i ? 1.0f : 0.0f; }, S0)->name = "sub wave";
        key(s + "oct", toggle(S0 + 2), onoff(S0 + 2), S0 + 2)->name = "sub octave";
        knob(s + "level", fixed(S0 + 1), "sub level");
        knob(s + "detune", fixed(S0 + 3), "sub detune");
    }
    sw("Hypersaw", P_MODE); sw("HS Sub", P_HS_SUB);
    knob("o1 HS Intensity", fixed(P_HS_INT), "intensity");
    knob("o1 HS Spread", fixed(P_HS_SPREAD), "spread");
    for (int i = 0; i < 2; i++)
        key(i ? "Ring" : "Noise", [set, i] { set(P_AUX_MODE, (float)i); }, [choice, i] { return choice(P_AUX_MODE) == i ? 1.0f : 0.0f; }, P_AUX_MODE);
    knob("o2 Detune", fixed(P_O2_DETUNE), "osc 2 detune");
    knob("o2 Aux Level", fixed(P_AUX_LEVEL), "aux level", P_NOISE_HP, "noise hp");

    /* ---- the filters and envelope 2, which is theirs */
    for (int i = 0; i < 2; i++)
        key("filter " + juce::String(i + 1), [&S, i] { S.fSel = i; S.touched(S.filterP(1)); }, [&S, i] { return S.fSel == i ? 1.0f : 0.0f; });
    key("filter Route", [set, choice] { set(P_F_ROUTE, (float)((choice(P_F_ROUTE) + 1) % 4)); },
        [choice] { return choice(P_F_ROUTE) != FR_SINGLE ? 1.0f : 0.0f; }, P_F_ROUTE)->name = "routing";
    static const char *const FT[6] = { "12dB LP", "24dB LP", "12dB BP", "24dB BP", "12dB HP", "24dB HP" };
    for (int i = 0; i < 6; i++) {
        auto *k = key(FT[i], [&S, set, i] { set(S.filterP(0), (float)i); }, [&S, choice, i] { return choice(S.filterP(0)) == i ? 1.0f : 0.0f; });
        k->param = [&S] { return S.filterP(0); };
        k->name = "filter type";
    }
    auto row = [&](std::function<int()> t, const juce::String &tip, auto &list) {
        std::vector<juce::Rectangle<float>> each;
        juce::Rectangle<float> all;
        for (auto &l : list) {
            each.push_back({ l.x, l.y, l.w, 0.0f });
            juce::Rectangle<float> r(l.x - 17.0f, l.y - 17.0f, l.w + 19.0f, 34.0f);
            all = all.isEmpty() ? r : all.getUnion(r);
        }
        auto *r = own(new LedRow(*this, S, std::move(t), tip, std::move(each)));
        controls.push_back(r);
        place(r, all);
    };
    row(fixed(P_F_ROUTE), "routing", kr_layout::ROUTE);
    knob("Frequency", [&S] { return S.filterP(1); }, "cutoff");
    {   /* (the first names are of the filter picked, the second ones of both: asked for as they are used) */
        struct Two { const char *id; int k; const char *tip; int second; const char *tip2; };
        static const Two T[3] = { { "Resonance", 2, "resonance", P_F_BAL, "filter balance" }, { "EG2 > Freq", 3, "env", P_F_LFO2, "lfo2 > freq" }, { "Keytrack", 4, "key", P_F_LFO3, "lfo3 > freq" } };
        for (auto &t : T) knob(t.id, [&S, k = t.k] { return S.filterP(k); }, t.tip, t.second, t.tip2);
    }
    knob("Velocity", fixed(P_F_VEL), "filters velocity");
    static const char *const EG[5] = { "Attack", "Decay", "Sustain", "Release", "EG Slope" };
    static const char *const EGT[5] = { "attack", "decay", "sustain", "release", "slope" };
    for (int i = 0; i < 5; i++) {
        knob(juce::String("f ") + EG[i], fixed(P_E2_A + i), juce::String("filter ") + EGT[i]);
        knob(juce::String("e ") + EG[i], [&S, i] { return S.egP(i); }, EGT[i]);
    }

    /* ---- the amp's and the free envelope, the amp */
    for (int i = 0; i < 2; i++)
        key(i ? "Aux" : "Amp", [&S, i] { S.egSel = 2 * i; S.touched(S.egP(0)); }, [&S, i] { return S.egSel == 2 * i ? 1.0f : 0.0f; })->name = i ? "aux envelope" : "amp envelope";
    knob("Amp Level", fixed(P_LEVEL), "amp level");
    knob("Amp Velocity", fixed(P_A_VEL), "amp velocity");
    knob("Pan", fixed(P_PAN), "pan");
    knob("Auto Pan", fixed(P_PAN_LFO2), "auto pan");
    knob("Tremolo", fixed(P_A_LFO1), "tremolo");

    /* ---- the LFOs, the matrix, the effects */
    for (int i = 0; i < 3; i++)
        key("lfo " + juce::String(i + 1), [&S, i] { S.lfoSel = i; S.touched(S.lfoP(1)); }, [&S, i] { return S.lfoSel == i ? 1.0f : 0.0f; });
    row([&S] { return S.lfoP(3); }, "lfo mode", kr_layout::LFOMODE);
    static const char *const LF[4] = { "Shape", "Rate", "Clock", "Delay" };
    static const int LP[4] = { 0, 1, 2, 4 };
    for (int i = 0; i < 4; i++) knob(LF[i], [&S, i] { return S.lfoP(LP[i]); }, juce::String("lfo ") + juce::String(LF[i]).toLowerCase());
    key("Select", [&S] { S.slotSel = (S.slotSel + 1) % KR_NSLOT; });
    static const char *const MM[3] = { "Source", "Target", "Amount" };
    for (int i = 0; i < 3; i++) knob(MM[i], [&S, i] { return S.slotP(i); }, MM[i]);

    fx = own(new FxTable(*this, S));
    {
        using namespace kr_layout;
        place(fx, { FX_X0, FX_Y - FX_ROW * 0.5f, FX_X1 - FX_X0, FX_ROW * 8.0f });
    }
    key("up", [&S] { S.fxSel = (S.fxSel + 7) % 8; })->name = "effects";
    key("down", [&S] { S.fxSel = (S.fxSel + 1) % 8; })->name = "effects";
    for (int i = 0; i < 5; i++) knob("fx " + juce::String(i + 1), [&S, i] { return S.fxP(i); }, juce::String());   /* (its name: the parameter's) */
}

/* ------------------------------------------------------------------------------- the three screens --- */
void PanelView::buildScreens()
{
    auto &S = shell;
    auto &P = S.proc;
    /* the display: the patch (or what was touched last and where it stands), and what the sound is made of - the two
       waves, the filter's curve. A click on the name: all patches; on a wave: all wavetables; the wheel: the next patch */
    auto line = [&S, &P](juce::String &a, juce::String &b, juce::String &small) {
        const auto now = juce::Time::getMillisecondCounter();
        if (S.message.isNotEmpty() && now - S.messageAt < 1900) { a = S.message.trim(); b = S.message2.trim(); small = {}; return; }
        if (S.lastTouched >= 0 && now - S.touchedAt < 2600) {
            a = kr_param_info(S.lastTouched)->display;
            b = value(P, S.lastTouched);
            small = S.context(S.lastTouched);
            if (small == "voice" || small == "system" || small.startsWith("osc") || small.startsWith("sub") || a.containsIgnoreCase(small)) small = {};
            return;
        }
        const int prog = P.currentPatch();
        a = S.programNumber(prog) + "  " + P.patchName(prog) + (P.edited() ? "*" : "");
        small = P.comparing ? "COMPARE" : P.arpStep.load() >= 0 ? "ARP " + juce::String(P.arpStep.load() + 1)
              : prog < KR_NPRESETS ? juce::String(KR_PRESETS[prog].category) : juce::String("USER");
        b = {};
    };
    oled = screen("oled", [&S, &P, line](juce::Graphics &g, juce::Rectangle<float> r) {
        auto in = r.reduced(22.0f, 0.0f);
        juce::String a, b, small;
        line(a, b, small);
        auto top = in.withTrimmedTop(13.0f).withHeight(40.0f);
        if (b.isNotEmpty()) {
            mono(g, b, top.removeFromRight(230.0f), 30.0f, INK, Justification::centredRight);
            mono(g, small, top.removeFromRight(110.0f), 17.0f, DIM, Justification::centredRight);
        } else
            mono(g, small, top.removeFromRight(150.0f), 20.0f, DIM.withAlpha(0.85f), Justification::centredRight);
        mono(g, a, top, 30.0f, INK, Justification::centredLeft);
        g.setColour(DIM.withAlpha(0.45f)); g.fillRect(r.getX() + 20.0f, r.getY() + 58.0f, r.getWidth() - 40.0f, 1.2f);

        const float gap = 26.0f, w = (in.getWidth() - 2.0f * gap) / 3.0f;
        for (int k = 0; k < 3; k++) {
            juce::Rectangle<float> box(in.getX() + (w + gap) * (float)k, r.getY() + 68.0f, w, 78.0f);
            juce::Rectangle<float> foot(box.getX(), r.getBottom() - 29.0f, w, 22.0f);
            juce::Path p;
            juce::String name, right;
            if (k < 2) {
                const int wv = juce::jlimit(0, KR_NWAVE - 1, (int)std::lround(P.value(k ? P_O2_WAVE : P_O1_WAVE)));
                float pts[160];
                kr_wave_shape(wv, pts, 160);
                for (int i = 0; i <= 160; i++) {
                    const float x = box.getX() + w * (float)i / 160.0f, y = box.getCentreY() - pts[i % 160] * 32.0f;
                    if (i == 0) p.startNewSubPath(x, y); else p.lineTo(x, y);
                }
                name = "OSC " + juce::String(k + 1);
                right = juce::String(kr_wave_name(wv)).toUpperCase();
            } else {
                /* the filter picked, as the engine's ladder answers: 20 Hz to 20 kHz, +24 to -36 dB */
                static const float M[NFT][5] = { { 0, 0, 1, 0, 0 }, { 0, 0, 0, 0, 1 }, { 0, 2, -2, 0, 0 }, { 0, 0, 4, -8, 4 }, { 1, -2, 1, 0, 0 }, { 1, -4, 6, -4, 1 } };
                static const char *const FN[NFT] = { "LP 12", "LP 24", "BP 12", "BP 24", "HP 12", "HP 24" };
                const int type = juce::jlimit(0, NFT - 1, (int)std::lround(P.value(S.filterP(0))));
                const float fc = 440.0f * std::exp2((14.0f + 121.0f * P.value(S.filterP(1)) - 69.0f) / 12.0f), res = P.value(S.filterP(2));
                const float fb = 4.1f * res * res * 0.97f;
                for (int i = 0; i <= 120; i++) {
                    const float f = 20.0f * std::pow(1000.0f, (float)i / 120.0f);
                    const std::complex<float> s1 = 1.0f / std::complex<float>(1.0f, f / fc);
                    std::complex<float> t(1.0f, 0.0f), sum(0.0f, 0.0f);
                    for (int m = 0; m < 5; m++) { sum += M[type][m] * t; t *= s1; }
                    const float db = 20.0f * std::log10(juce::jmax(1.0e-4f, std::abs(sum / (1.0f + fb * s1 * s1 * s1 * s1))));
                    const float y = juce::jlimit(box.getY(), box.getBottom(), box.getY() + box.getHeight() * (24.0f - db) / 60.0f), x = box.getX() + w * (float)i / 120.0f;
                    if (i == 0) p.startNewSubPath(x, y); else p.lineTo(x, y);
                }
                juce::Path under(p);
                under.lineTo(box.getRight(), box.getBottom()); under.lineTo(box.getX(), box.getBottom()); under.closeSubPath();
                g.setColour(DIM.withAlpha(0.16f)); g.fillPath(under);
                name = "F" + juce::String(S.fSel + 1) + " " + FN[type];
                right = fc >= 1000.0f ? juce::String(fc / 1000.0f, 1) + " kHz" : juce::String((int)std::lround(fc)) + " Hz";
            }
            trace(g, p, 2.2f);
            mono(g, name, foot, 17.0f, DIM.withAlpha(0.9f), Justification::centredLeft);
            mono(g, right, foot.withTrimmedLeft(w * 0.4f), 17.0f, INK.withAlpha(0.9f), Justification::centredRight);
        }
    }, [&S, &P, line] {
        juce::String a, b, small;
        line(a, b, small);
        return a + "|" + b + "|" + small + "|" + juce::String(P.value(P_O1_WAVE)) + "|" + juce::String(P.value(P_O2_WAVE)) + "|" + juce::String(S.fSel) + "|"
             + juce::String(P.value(S.filterP(0))) + "|" + juce::String(P.value(S.filterP(1)), 4) + "|" + juce::String(P.value(S.filterP(2)), 4);
    });
    oled->onClickAt = [this, &S](juce::Point<float> p) {
        if (p.y < 0.34f || p.x > 0.67f) S.choosePatch(oled);
        else wavetableMenu(S, p.x < 0.34f ? P_O1_WAVE : P_O2_WAVE, *oled);
    };
    oled->onWheel = [&S](int d) { S.stepPatch(-d); };
    oled->setMouseCursor(juce::MouseCursor::PointingHandCursor);

    /* the envelope picked (the filters' own, while one of its knobs is moved) */
    auto which = [&S] {
        const bool filter = S.lastTouched >= P_E2_A && S.lastTouched <= P_E2_SLOPE && juce::Time::getMillisecondCounter() - S.touchedAt < 2600;
        return filter ? 1 : S.egSel;
    };
    screen("env", [&P, which](juce::Graphics &g, juce::Rectangle<float> r) {
        static const char *const N[3] = { "AMP", "FILTER", "AUX" };
        const int e = which(), p0 = P_E1_A + 5 * e;
        auto v = [&P, p0](int k) { return P.value(p0 + k); };
        auto box = r.reduced(14.0f, 0.0f).withTrimmedTop(12.0f).withTrimmedBottom(30.0f);
        const float each = box.getWidth() * 0.27f, hold = box.getWidth() * 0.19f;
        const float x1 = box.getX() + each * v(0), x2 = x1 + each * v(1), x3 = x2 + hold, x4 = x3 + each * v(3);
        const float s = v(2), s2 = juce::jlimit(0.0f, 1.0f, s + kr_bip(v(4)) * 0.6f);
        auto y = [&box](float l) { return box.getBottom() - box.getHeight() * l; };
        juce::Path p;
        p.startNewSubPath(box.getX(), y(0));
        p.lineTo(x1, y(1));
        p.quadraticTo(x1 + (x2 - x1) * 0.35f, y(s + (1.0f - s) * 0.18f), x2, y(s));
        p.lineTo(x3, y(s2));
        p.quadraticTo(x3 + (x4 - x3) * 0.35f, y(s2 * 0.18f), x4, y(0));
        juce::Path under(p);
        under.closeSubPath();
        g.setColour(DIM.withAlpha(0.14f)); g.fillPath(under);
        g.setColour(DIM.withAlpha(0.3f)); g.fillRect(box.getX(), box.getBottom(), box.getWidth(), 1.0f);
        trace(g, p);
        auto foot = r.reduced(14.0f, 0.0f).withTrimmedTop(r.getHeight() - 26.0f).withTrimmedBottom(4.0f);
        mono(g, N[e], foot, 17.0f, DIM, Justification::centredLeft);
        mono(g, "A " + value(P, p0) + "  R " + value(P, p0 + 3), foot.withTrimmedLeft(78.0f), 17.0f, DIM, Justification::centredRight);
    }, [&P, which] {
        const int e = which();
        juce::String k(e);
        for (int i = 0; i < 5; i++) k << "|" << juce::String(P.value(P_E1_A + 5 * e + i), 4);
        return k;
    });

    /* the six slots: what drives what; the one the knobs set lies on a bar; a click picks */
    auto *m = screen("matrix", [&S, &P](juce::Graphics &g, juce::Rectangle<float> r) {
        const float w = r.getWidth() * 0.5f, h = r.getHeight() / 3.0f;
        for (int i = 0; i < KR_NSLOT; i++) {
            const int p = P_M1_SRC + 3 * i;
            const bool used = (int)std::lround(P.value(p)) != MS_OFF && (int)std::lround(P.value(p + 1)) != MD_OFF;
            juce::Rectangle<float> b(r.getX() + w * (float)(i / 3), r.getY() + h * (float)(i % 3), w, h);
            if (i == S.slotSel) { g.setColour(DIM.withAlpha(0.27f)); g.fillRoundedRectangle(b.reduced(4.0f, 2.0f), 3.0f); }
            const Colour c = used ? INK : DIM.withAlpha(i == S.slotSel ? 0.95f : 0.78f);
            auto t = b.reduced(12.0f, 0.0f);
            mono(g, juce::String(i + 1), t.removeFromLeft(18.0f), 17.0f, c, Justification::centredLeft);
            mono(g, value(P, p), t.removeFromLeft(68.0f), 17.0f, c, Justification::centredLeft);
            if ((int)std::lround(P.value(p + 1)) != MD_OFF) mono(g, value(P, p + 1), t.withTrimmedLeft(4.0f), 17.0f, c, Justification::centredRight);
        }
    }, [&S, &P] {
        juce::String k(S.slotSel);
        for (int i = 0; i < 3 * KR_NSLOT; i++) if (i % 3 != 2) k << "|" << (int)std::lround(P.value(P_M1_SRC + i));
        return k;
    });
    m->onClickAt = [&S](juce::Point<float> p) {
        S.slotSel = juce::jlimit(0, 1, (int)(p.x * 2.0f)) * 3 + juce::jlimit(0, 2, (int)(p.y * 3.0f));
    };
    m->setMouseCursor(juce::MouseCursor::PointingHandCursor);
}

/* ------------------------------------------------------------------------------------- the picture --- */
void PanelView::paint(juce::Graphics &g)
{
    const float density = g.getInternalContext().getPhysicalPixelScaleFactor();
    /* (under a zoom the whole picture stays as it is without it; the shown section is cut out sharp on top) */
    const float full = juce::jlimit(0.2f, 2.0f, sharp.full(density));
    if (!face.isValid()) { face = kr_plates::cut(false, { 0, 0, W, H }, full); faceDensity = wanted = full; }
    if (std::abs(full - wanted) > 0.0005f && !sharp.moving) {
        /* (while the window is being pulled larger the picture is only stretched; made anew when it has come to rest) */
        wanted = full;
        wantedAt = juce::Time::getMillisecondCounter();
    }
    g.drawImage(face, { 0, 0, W, H }, juce::RectanglePlacement::stretchToFit);
    sharp.draw(g, density, faceDensity, [this](juce::Graphics &zg, float d) {
        zg.drawImage(kr_plates::cut(false, sharp.r, d), sharp.r, juce::RectanglePlacement::stretchToFit);
    });
}

void PanelView::tick()
{
    if (std::abs(wanted - faceDensity) > 0.0005f && juce::Time::getMillisecondCounter() - wantedAt > 120) {
        faceDensity = wanted;
        face = kr_plates::cut(false, { 0, 0, W, H }, wanted);
        repaint();
    }
    for (auto *c : controls) if (c->changed()) c->repaint();
    for (auto *k : keys) k->refresh();
    for (auto *s : screens) s->refresh();
    fx->refresh();
}

/* the fader page's wave screens */
void kr_ui::drawWave(juce::Graphics &g, juce::Rectangle<float> r, int wave, const juce::String &title)
{
    float pts[160];
    kr_wave_shape(wave, pts, 160);
    auto plot = r.reduced(10.0f, 8.0f).withTrimmedTop(20.0f);
    juce::Path p;
    for (int i = 0; i <= 160; i++) {
        float x = plot.getX() + plot.getWidth() * (float)i / 160.0f, y = plot.getCentreY() - pts[i % 160] * plot.getHeight() * 0.46f;
        if (i == 0) p.startNewSubPath(x, y); else p.lineTo(x, y);
    }
    g.setColour(VFD_GLOW); g.strokePath(p, juce::PathStrokeType(4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour(VFD_ON); g.strokePath(p, juce::PathStrokeType(1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour(VFD_ON.withAlpha(0.25f)); g.drawLine(plot.getX(), plot.getCentreY(), plot.getRight(), plot.getCentreY(), 0.6f);
    g.setFont(Fonts::get().text(19.0f));
    g.setColour(VFD_ON);
    g.drawText(title, r.reduced(10.0f, 4.0f).withHeight(22.0f), juce::Justification::centredLeft, false);
}

void kr_ui::wavetableMenu(Shell &S, int p, juce::Component &near)
{
    auto &P = S.proc;
    const int cur = (int)std::lround(P.value(p));
    juce::PopupMenu m;
    for (int f = 0; f < KR_NFAMILY; f++) {
        juce::PopupMenu sub;
        for (int i = f * 16; i < f * 16 + 16 && i < KR_NWAVE; i++)
            sub.addItem(i + 1, juce::String(kr_wave_name(i)), true, i == cur);
        m.addSubMenu(juce::String(kr_family_name(f)), sub, true, nullptr, cur / 16 == f);
    }
    juce::Component::SafePointer<juce::Component> sp(&near);
    m.setLookAndFeel(&near.getLookAndFeel());   /* (the editor's MenuLook: the menu sits on the desktop, not in the panel) */
    m.showMenuAsync(menuAt(near), [&S, &P, p, sp](int r) {
        if (r <= 0 || sp == nullptr) return;
        auto *par = P.param(p);
        swtd::gestureBegin(par); P.setValue(p, (float)(r - 1)); swtd::gestureEnd(par);
        S.touched(p);
    });
}
