/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (KIRRE) */
/* The panel: laid out as the JP-8080's rack front - the sections as dark boxes on the lacquered body (flake in the
 * coat, its fine peel lit by a lamp over the top right), titles and print in the colours of Theme.h. The coat, the
 * boxes, the print, the knobs' scales, the fader slots and the rack ears are one picture (drawn again only when the
 * window grows; under a section zoom the section is drawn again on its own, sharp); the knobs, faders, keys, LEDs and
 * the display are drawn as they change. */
#include "PluginEditor.h"
#include "SwtdGesture.h"
#include "BinaryData.h"
#include "Art.h"
#include "Theme.h"
#include <cmath>
#include <algorithm>

using namespace kr_ui;
using juce::Colour;
using namespace kr_theme;

namespace {
constexpr float PI = 3.14159265f;
constexpr float CHEEK = 70.0f;                   /* the walnut cheeks, each side */
constexpr float X0 = CHEEK + 40.0f, X1 = PanelView::W - CHEEK - 40.0f, G = 10.0f;
constexpr float R1 = 74.0f, H1 = 250.0f, R2 = R1 + H1 + G, H2 = 400.0f, R3 = R2 + H2 + G, H3 = 380.0f, R4 = R3 + H3 + G, H4 = 246.0f;
constexpr float KD = 80.0f;                      /* the knobs */
constexpr float KS = 62.0f;                      /* the smaller ones (VOICE, the bottom row) */
constexpr float KB = 108.0f;                     /* the cutoff */
constexpr float LS = 24.0f;                      /* the print over the knobs, faders and keys */
juce::Image *coatImg = nullptr;
float coatScale = 0;
} // namespace

/* ten years, an hour a week: how much each knob and key was used (the rest: a little) */
static float usageOf(const juce::String &what)
{
    static const std::pair<const char *, float> U[] = {
        { "cutoff", 1.0f }, { "volume", 0.85f }, { "resonance", 0.85f }, { "env", 0.6f }, { "wavetable", 0.7f }, { "glide", 0.35f },
        { "rate", 0.6f }, { "intensity", 0.6f }, { "spread", 0.55f }, { "drive", 0.5f }, { "saw", 0.45f }, { "wave", 0.45f },
        { "pulse", 0.4f }, { "width", 0.42f }, { "detune", 0.45f }, { "fm", 0.35f }, { "level", 0.35f }, { "shape", 0.4f },
        { "tune", 0.3f }, { "vibrato", 0.22f }, { "pwm", 0.2f }, { "key", 0.22f }, { "lfo 2", 0.3f }, { "lfo 3", 0.12f },
        { "balance", 0.15f }, { "velocity", 0.12f }, { "delay", 0.2f }, { "clock", 0.12f }, { "pan", 0.06f }, { "tremolo", 0.05f },
        { "auto pan", 0.05f }, { "source", 0.12f }, { "target", 0.12f }, { "amount", 0.18f }, { "mode", 0.2f }, { "range", 0.12f },
        { "pattern", 0.25f }, { "division", 0.2f }, { "gate", 0.3f }, { "tempo", 0.3f }, { "bend", 0.04f }, { "voices", 0.02f },
        { "fx 1", 0.35f }, { "fx 2", 0.3f }, { "fx 3", 0.25f }, { "fx 4", 0.45f }, { "fx 5", 0.2f },
        /* keys */
        { "patch dec", 0.9f }, { "patch inc", 1.0f }, { "patch write", 0.35f }, { "patch compare", 0.15f }, { "patch faders", 0.05f },
        { "filter 1", 0.55f }, { "filter 2", 0.35f }, { "eg amp", 0.5f }, { "eg filter", 0.55f }, { "eg aux", 0.15f },
        { "lfo 1", 0.45f }, { "lfo 2", 0.3f }, { "lfo 3", 0.1f }, { "hypersaw", 0.6f }, { "dual", 0.45f }, { "mono", 0.3f },
        { "arp on", 0.55f }, { "arp hold", 0.25f }, { "sync", 0.25f }, { "sub 1", 0.3f }, { "sub 2", 0.15f },
        { "fx reverb", 0.5f }, { "fx delay", 0.5f }, { "fx chorus", 0.3f }, { "fx dist", 0.3f }, { "fx eq lo", 0.3f }, { "fx eq hi", 0.2f },
    };
    for (auto &u : U) if (what == u.first) return u.second;
    return 0.08f;
}

void kr_ui::releasePanelImages() { delete coatImg; coatImg = nullptr; coatScale = 0; }

PanelView::PanelView(Shell &s) : vfd(s), shell(s)
{
    setSize((int)W, (int)H);
    build();
    tag = juce::ImageCache::getFromMemory(BinaryData::swtdr34mztag_png, BinaryData::swtdr34mztag_pngSize);
}
PanelView::~PanelView()
{
    abortUpgrade.store(true);
    if (upgrader.joinable()) upgrader.join();
    delete upgraded.exchange(nullptr);
}

Knob *PanelView::knob(std::function<int()> t, const juce::String &label, float x, float y, float d, bool centreDot, int steps,
                      std::function<juce::String()> dyn)
{
    auto *k = new Knob(shell, std::move(t), dyn ? juce::String() : label, d);
    owned.emplace_back(k); addAndMakeVisible(k); controls.push_back(k);
    int size = (int)(d + 30);
    /* (a shared knob prints its own name over it, as it changes: its component reaches up for it) */
    int extra = dyn ? (int)Knob::LABEL_H + 6 : 0;
    int w = dyn ? juce::jmax(size, 96) : size;
    place(k, { (int)std::lround(x - (float)w * 0.5f), (int)std::lround(y - (float)size * 0.5f) - extra, w, size + extra });
    k->dynLabel = std::move(dyn);
    if (k->dynLabel) k->label = label;
    /* (each knob its own: no two alike, even with the same name) */
    k->reseed((juce::uint32)label.hashCode() * 2654435761u ^ (juce::uint32)(x * 73.0f) * 19349663u ^ (juce::uint32)(y * 31.0f));
    k->wear = usageOf(label);
    wearAt.push_back({ { x, y }, k->wear, d * 0.5f });
    dots.push_back({ { x, y }, d * 0.5f + 5.0f, steps, centreDot });
    if (label.isNotEmpty() && !k->dynLabel) text(x, y - d * 0.5f - 24.0f, label, LS, PRINT);
    if (centreDot) {
        float r = d * 0.5f + 26.0f;
        text(x - std::sin(0.75f * PI) * r - 2.0f, y + std::cos(0.75f * PI) * -r + 8.0f, "-", 20.0f, PRINT, 1, true);
        text(x + std::sin(0.75f * PI) * r + 2.0f, y + std::cos(0.75f * PI) * -r + 8.0f, "+", 20.0f, PRINT, 1, true);
    }
    return k;
}

Button *PanelView::button(const juce::String &name, float x, float y, const juce::String &label, std::function<void()> press,
                          std::function<float()> lit, float labelSize)
{
    if (labelSize < 22.0f) labelSize += 1.5f;
    auto *b = new Button(name);
    owned.emplace_back(b); addAndMakeVisible(b); buttons.push_back(b);
    place(b, { (int)std::lround(x - 32), (int)std::lround(y - 50), 64, 100 });   /* (as wide as key and glow: never over a neighbour, whose redraw cut the glow) */
    b->onPress = std::move(press);
    b->lit = std::move(lit);
    b->wear = usageOf(name);
    b->seed ^= (juce::uint32)(x * 97.0f) * 2246822519u;
    wearAt.push_back({ { x, y + Button::KEY_DY }, b->wear, 30.0f });
    if (label.isNotEmpty()) text(x, y + Button::LED_DY - 17.0f, label, labelSize, PRINT);
    return b;
}

LedList *PanelView::leds(std::function<int()> p, juce::StringArray names, float x, float y, float w, float row)
{
    auto *l = new LedList(shell, std::move(p), std::move(names), row);
    owned.emplace_back(l); addAndMakeVisible(l); controls.push_back(l);
    place(l, { (int)std::lround(x), (int)std::lround(y - LedList::PAD), (int)std::lround(w), (int)std::lround(row * (float)l->names.size() + 2 * LedList::PAD) });
    return l;
}

Screen *PanelView::screen(juce::Rectangle<float> r, std::function<void(juce::Graphics &, juce::Rectangle<float>)> draw, std::function<juce::String()> key)
{
    auto *sc = new Screen();
    owned.emplace_back(sc); addAndMakeVisible(sc); screens.push_back(sc);
    sc->draw = std::move(draw);
    sc->key = std::move(key);
    place(sc, r.toNearestInt());
    frames.push_back({ r.expanded(9.0f), 2 });
    return sc;
}

/* a fader: its slot cut into the box (drawn with the face), the cap drawn as it moves; y: the slot's top, h: its length */
PFader *PanelView::fader(int p, const juce::String &label, float x, float y, float h)
{
    return fader(std::function<int()>([p] { return p; }), label, x, y, h);
}
PFader *PanelView::fader(std::function<int()> t, const juce::String &label, float x, float y, float h)
{
    auto *f = new PFader(shell, std::move(t), label);
    owned.emplace_back(f); addAndMakeVisible(f); controls.push_back(f);
    place(f, { (int)std::lround(x - 35.0f), (int)std::lround(y - 16.0f), 70, (int)std::lround(h + 32.0f) });
    f->capScale = 1.2f;
    slots.push_back(f->track().translated((float)f->getX(), (float)f->getY()).expanded(4.0f, 8.0f));
    if (label.isNotEmpty()) text(x, y - 36.0f, label, LS, PRINT);
    return f;
}

/* a group's name over its controls, a line each side of it */
void PanelView::group(const juce::String &name, float x0, float x1, float y)
{
    auto f = Fonts::get().print(18.0f).withExtraKerningFactor(0.1f);
    float w = juce::GlyphArrangement::getStringWidth(f, name), cx = (x0 + x1) * 0.5f;
    texts.push_back({ { cx, y }, name, 18.0f, 1, GROUP, false, 0.1f });
    float ly = y - 6.0f;
    lines.push_back({ { x0, ly, cx - w * 0.5f - 10.0f, ly }, 1.4f, GROUP.withAlpha(0.8f) });
    lines.push_back({ { cx + w * 0.5f + 10.0f, ly, x1, ly }, 1.4f, GROUP.withAlpha(0.8f) });
    lines.push_back({ { x0, ly, x0, ly + 8.0f }, 1.4f, GROUP.withAlpha(0.8f) });
    lines.push_back({ { x1, ly, x1, ly + 8.0f }, 1.4f, GROUP.withAlpha(0.8f) });
}

void PanelView::section(juce::Rectangle<float> r, const juce::String &name)
{
    frames.push_back({ r, 0 });
    if (name.isEmpty()) return;
    /* the name at the field's top left, in copper; a click on it zooms (room for the magnifier after it) */
    const float size = 27.0f;
    auto font = Fonts::get().heading(size).withExtraKerningFactor(0.08f);
    float tx = r.getX() + 20.0f, ty = r.getY() + 36.0f;
    text(tx, ty, name, size, TITLE, 0, true, 0.08f);
    auto tab = szoom::tabFor(name, font, tx, ty - size * 0.82f, size * 1.05f);
    sections.push_back({ r, tab, name });
}

std::vector<szoom::Section> PanelView::zoomSections() const
{
    std::vector<szoom::Section> v;
    for (auto &x : sections) v.push_back({ x.r, x.title });
    return v;
}

juce::Rectangle<float> PanelView::sectionArea(const juce::String &name) const
{
    for (auto &x : sections) if (x.name.equalsIgnoreCase(name)) return x.r;
    return {};
}

/* the screens: a wave, an LFO's shape */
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

/* ----------------------------------------------------------------------------------- layout --- */
void PanelView::build()
{
    auto &S = shell;
    auto &P = S.proc;
    auto onoff = [&P](int p) { return [&P, p] { return P.value(p) > 0.5f ? 1.0f : 0.0f; }; };
    /* select keys, all alike: one LED lit in the group - the part the knobs show; pressing another moves the light
       there and the old one goes out (a dim "in use" glow read as an LED that would not turn off); the keys always
       spring back up - a key drawn held down looked stuck */
    auto selKey = [](Button *b, std::function<bool()> sel) {
        b->lit = [sel] { return sel() ? 1.0f : 0.0f; };
    };
    auto toggle = [&S, &P](int p) {
        return [&S, &P, p] {
            auto *par = P.param(p);
            swtd::gestureBegin(par); P.setValue(p, P.value(p) > 0.5f ? 0.0f : 1.0f); swtd::gestureEnd(par);
            S.touched(p);
        };
    };
    auto withParam = [](Button *b, int p) { b->param = [p] { return p; }; return b; };
    auto fixed = [](int p) { return std::function<int()>([p] { return p; }); };

    /* ================================================================ row 1: the name, VOICE, PATCH, MASTER */
    {
        float y = R1;
        text(X0 + 8, y + 162, "KIRRE", 96.0f, BRAND, 0, true, 0.1f);
        text(X0 + 14, y + 200, "VIRTUAL ANALOG SYNTHESIZER", 17.0f, BRAND2, 0, false, 0.16f);
        text(X0 + 14, y + 234, xmas ? "swtdr34mz   *   christmas edition" : "swtdr34mz", 19.0f, SUB, 0, true, 0.06f);

        float x = X0 + 440;
        section({ x, y, 840, H1 }, "VOICE");
        withParam(button("dual", x + 60, y + 150, "dual", toggle(P_DUAL), onoff(P_DUAL)), P_DUAL);
        withParam(button("mono", x + 150, y + 150, "mono", toggle(P_MONO), onoff(P_MONO)), P_MONO);
        withParam(button("mpe", x + 240, y + 150, "mpe", toggle(P_MPE), onoff(P_MPE)), P_MPE);
        group("DUAL", x + 300, x + 500, y + 70);
        knob(fixed(P_DUAL_DET), "detune", x + 345, y + 152, KS, true);
        knob(fixed(P_PANORAMA), "width", x + 455, y + 152, KS);
        knob(fixed(P_GLIDE), "glide", x + 570, y + 152, KS);
        knob(fixed(P_BEND), "bend", x + 680, y + 152, KS, false, 13);
        knob(fixed(P_VOICES), "voices", x + 785, y + 152, KS, false, 4);

        x = X0 + 1290;
        section({ x, y, 740, H1 }, "PATCH");
        addAndMakeVisible(vfd);
        place(&vfd, { (int)(x + 26), (int)(y + 64), 356, 112 });
        frames.push_back({ { x + 16, y + 54, 376, 132 }, 2 });
        {
            auto *dial = new DataKnob(S, 84);
            owned.emplace_back(dial);
            addAndMakeVisible(dial);
            place(dial, { (int)(x + 462 - 57), (int)(y + 150 - 57), 114, 114 });
            dots.push_back({ { x + 462, y + 150 }, 84 * 0.5f + 12.0f, -1, false });
            text(x + 462, y + 150 - 42 - 22, "value", LS, PRINT);
        }
        struct PK { const char *n; float px, py; };
        const PK pk[5] = { { "dec", 545, 108 }, { "inc", 625, 108 }, { "faders", 705, 108 }, { "write", 545, 204 }, { "compare", 625, 204 } };
        for (int k = 0; k < 5; k++) {
            std::function<void()> f;
            std::function<float()> l = [] { return 0.0f; };
            switch (k) {
            case 0: f = [&S] { S.stepPatch(-1); }; break;
            case 1: f = [&S] { S.stepPatch(1); }; break;
            case 2: f = [&S] { S.setPalette(!S.paletteOpen()); }; l = [&S] { return S.paletteOpen() ? 1.0f : 0.0f; }; break;
            case 3: f = [&S] { S.startWrite(); }; break;
            default: f = [&S, &P] { P.toggleCompare(); S.lastTouched = -1; S.message.clear(); }; l = [&P] { return P.comparing ? 1.0f : 0.0f; }; break;
            }
            button(juce::String("patch ") + pk[k].n, x + pk[k].px, y + pk[k].py, pk[k].n, f, l, 19.0f);
        }

        x = X0 + 2040;
        section({ x, y, X1 - x, H1 }, "MASTER");
        knob(fixed(P_VOLUME), "volume", x + 78, y + 150, KD)->black = true;
        knob(fixed(P_TUNE), "tune", x + 200, y + 150, KD, true);
    }

    /* ================================================================ row 2: OSC 1, OSC 2, SUBS, HYPERSAW, COMMON */
    {
        float x = X0, y = R2;
        for (int o = 0; o < 2; o++) {
            const bool two = o == 1;
            const float w = two ? 640.0f : 600.0f;
            section({ x, y, w, H2 }, two ? "OSC 2" : "OSC 1");
            const int tune = two ? P_O2_TUNE : P_O1_TUNE, wave = two ? P_O2_WAVE : P_O1_WAVE, pw = two ? P_O2_PW : P_O1_PW;
            float cx = x + 66;
            knob(fixed(tune), "tune", cx, y + 138, KD, true, 0); cx += 112;
            if (two) { knob(fixed(P_O2_DETUNE), "detune", cx, y + 138, KD, true); cx += 112; }
            knob(fixed(wave), "wavetable", cx, y + 138, KD); cx += 112;
            knob(fixed(pw), "width", cx, y + 138, KD); cx += 70;
            auto *wsc = screen({ cx, y + 66, x + w - 26 - cx, 132 }, [&P, wave](juce::Graphics &g, juce::Rectangle<float> r) {
                int wv = juce::jlimit(0, KR_NWAVE - 1, (int)std::lround(P.value(wave)));
                drawWave(g, r, wv, juce::String(kr_wave_name(wv)).toUpperCase());
            }, [&P, wave] { return juce::String((int)std::lround(P.value(wave))); });
            wsc->onClick = [&S, wave, wsc] { wavetableMenu(S, wave, *wsc); };   /* (click the screen: pick from all 128) */
            wsc->setMouseCursor(juce::MouseCursor::PointingHandCursor);
            const int lv[3] = { two ? P_O2_SAW : P_O1_SAW, two ? P_O2_WLVL : P_O1_WLVL, two ? P_O2_PULSE : P_O1_PULSE };
            const char *ln[3] = { "saw", "wave", "pulse" };
            group("MIX", x + 30, x + 326, y + 220);
            for (int k = 0; k < 3; k++) knob(fixed(lv[k]), ln[k], x + 66 + 112.0f * (float)k, y + 310, KD);
            group("LFO", x + 366, x + 550, y + 220);
            knob(fixed(two ? P_O2_LFO1 : P_O1_LFO1), "vibrato", x + 402, y + 310, KD, true);
            knob(fixed(two ? P_O2_LFO2 : P_O1_LFO2), "pwm", x + 514, y + 310, KD);
            x += w + G;
        }

        section({ x, y, 330, H2 }, "SUBS");
        for (int k = 0; k < 2; k++)
            selKey(button(juce::String("sub ") + juce::String(k + 1), x + 60 + 90.0f * (float)k, y + 140, "sub " + juce::String(k + 1),
                   [&S, k] { S.subSel = k; S.touched(S.subP(1)); },
                   [&P, k] { return P.value(k ? P_S2_LEVEL : P_S1_LEVEL) > 0.001f ? 1.0f : 0.0f; }), [&S, k] { return S.subSel == k; });
        leds([&S] { return S.subP(0); }, { "saw", "square", "pulse", "triangle" }, x + 206, y + 70, 120, 32);
        knob([&S] { return S.subP(1); }, "level", x + 66, y + 310, KD);
        knob([&S] { return S.subP(3); }, "detune", x + 178, y + 310, KD, true);
        button("sub octave", x + 280, y + 310, "-1 oct", [&S, &P] {
            int p = S.subP(2);
            auto *par = P.param(p); swtd::gestureBegin(par); P.setValue(p, P.value(p) > 0.5f ? 0.0f : 1.0f); swtd::gestureEnd(par);
            S.touched(p);
        }, [&S, &P] { return P.value(S.subP(2)) > 0.5f ? 1.0f : 0.0f; })->param = [&S] { return S.subP(2); };
        x += 330 + G;

        section({ x, y, 290, H2 }, "HYPERSAW");
        withParam(button("hypersaw", x + 75, y + 140, "on", [&S, &P] {
            auto *par = P.param(P_MODE); swtd::gestureBegin(par); P.setValue(P_MODE, P.value(P_MODE) > 0.5f ? 0.0f : 1.0f); swtd::gestureEnd(par);
            S.touched(P_MODE);
        }, onoff(P_MODE)), P_MODE);
        withParam(button("hs sub", x + 205, y + 140, "sub", toggle(P_HS_SUB), onoff(P_HS_SUB)), P_HS_SUB);
        knob(fixed(P_HS_INT), "intensity", x + 75, y + 310, KD);
        knob(fixed(P_HS_SPREAD), "spread", x + 205, y + 310, KD);
        x += 290 + G;

        section({ x, y, X1 - x, H2 }, "COMMON");
        withParam(button("sync", x + 70, y + 140, "sync", toggle(P_SYNC), onoff(P_SYNC)), P_SYNC);
        knob(fixed(P_DRIVE), "drive", x + 214, y + 138, KD);
        knob(fixed(P_FM), "fm", x + 340, y + 138, KD);
        group("AUX", x + 30, x + 390, y + 220);
        leds(fixed(P_AUX_MODE), { "noise", "ring mod" }, x + 34, y + 262, 130, 32);
        knob(fixed(P_AUX_LEVEL), "level", x + 214, y + 310, KD);
        knob(fixed(P_NOISE_HP), "noise hp", x + 340, y + 310, KD);
    }

    /* ================================================================ row 3: FILTERS, ENVELOPES, LFO, AMP */
    {
        float x = X0, y = R3;
        section({ x, y, 900, H3 }, "FILTERS");
        for (int k = 0; k < 2; k++)
            selKey(button(juce::String("filter ") + juce::String(k + 1), x + 60 + 90.0f * (float)k, y + 130, "filter " + juce::String(k + 1),
                   [&S, k] { S.fSel = k; S.touched(S.filterP(1)); },
                   [&P, k] { return (k == 0 || (int)std::lround(P.value(P_F_ROUTE)) != FR_SINGLE) ? 1.0f : 0.0f; }), [&S, k] { return S.fSel == k; });
        group("ROUTING", x + 20, x + 214, y + 212);
        leds(fixed(P_F_ROUTE), { "single", "serial", "parallel", "dual stereo" }, x + 22, y + 244, 190, 30);
        leds([&S] { return S.filterP(0); }, { "lp 12", "lp 24", "bp 12", "bp 24", "hp 12", "hp 24" }, x + 236, y + 74, 120, 32);
        knob([&S] { return S.filterP(1); }, "cutoff", x + 452, y + 146, KB)->black = true;
        knob([&S] { return S.filterP(2); }, "resonance", x + 596, y + 138, KD);
        knob([&S] { return S.filterP(3); }, "env", x + 712, y + 138, KD, true);
        knob([&S] { return S.filterP(4); }, "key", x + 828, y + 138, KD);
        knob(fixed(P_F_BAL), "balance", x + 412, y + 300, KD, true);
        knob(fixed(P_F_LFO2), "lfo 2", x + 524, y + 300, KD);
        knob(fixed(P_F_LFO3), "lfo 3", x + 636, y + 300, KD, true);
        knob(fixed(P_F_VEL), "velocity", x + 748, y + 300, KD);
        x += 900 + G;

        section({ x, y, 560, H3 }, "ENVELOPES");
        const char *en[3] = { "amp", "filter", "aux" };
        for (int k = 0; k < 3; k++)
            selKey(button(juce::String("eg ") + en[k], x + 64, y + 120 + 92.0f * (float)k, en[k], [&S, k] { S.egSel = k; S.touched(S.egP(0)); },
                   [&P, k] {   /* amp: always; filter: when it moves a cutoff or a matrix slot; aux: when a slot uses it */
                       if (k == 0) return 1.0f;
                       if (k == 1 && (kr_bip(P.value(P_F1_ENV)) != 0.0f
                                      || ((int)std::lround(P.value(P_F_ROUTE)) != FR_SINGLE && kr_bip(P.value(P_F2_ENV)) != 0.0f))) return 1.0f;
                       for (int m = 0; m < KR_NSLOT; m++)
                           if ((int)std::lround(P.value(P_M1_SRC + 3 * m)) == (k == 1 ? MS_EG2 : MS_EG3)
                               && (int)std::lround(P.value(P_M1_DST + 3 * m)) != MD_OFF && kr_bip(P.value(P_M1_AMT + 3 * m)) != 0.0f) return 1.0f;
                       return 0.0f;
                   }), [&S, k] { return S.egSel == k; });
        const char *fn[5] = { "attack", "decay", "sustain", "release", "slope" };
        for (int k = 0; k < 5; k++) fader([&S, k] { return S.egP(k); }, fn[k], x + 172 + 88.0f * (float)k, y + 96, 222);
        x += 560 + G;

        section({ x, y, 480, H3 }, "LFO");
        for (int k = 0; k < 3; k++)
            selKey(button(juce::String("lfo ") + juce::String(k + 1), x + 60, y + 120 + 92.0f * (float)k, "lfo " + juce::String(k + 1),
                   [&S, k] { S.lfoSel = k; S.touched(S.lfoP(1)); }, [&P, k] {
                       /* (an LFO in use blinks at its rate) */
                       return P.lfoShown[k].load() > 0.0f ? 1.0f : 0.0f;
                   }), [&S, k] { return S.lfoSel == k; });
        knob([&S] { return S.lfoP(0); }, "shape", x + 172, y + 138, KD, false, KR_NLFOSHAPE);
        knob([&S] { return S.lfoP(1); }, "rate", x + 284, y + 138, KD);
        screen({ x + 338, y + 70, 118, 100 }, [&S, &P](juce::Graphics &g, juce::Rectangle<float> r) {
            int sh = juce::jlimit(0, KR_NLFOSHAPE - 1, (int)std::lround(P.value(S.lfoP(0))));
            auto plot = r.reduced(9.0f, 10.0f).withTrimmedTop(16.0f);
            juce::Path p;
            for (int i = 0; i <= 96; i++) {
                float t = (float)i / 96.0f;
                float v = kr_lfo_shape_at(sh, t);
                float px = plot.getX() + plot.getWidth() * t, py = plot.getCentreY() - v * plot.getHeight() * 0.46f;
                if (i == 0) p.startNewSubPath(px, py); else p.lineTo(px, py);
            }
            g.setColour(VFD_GLOW); g.strokePath(p, juce::PathStrokeType(4.0f));
            g.setColour(VFD_ON); g.strokePath(p, juce::PathStrokeType(1.5f));
            g.setFont(Fonts::get().text(17.0f));
            g.drawText("LFO " + juce::String(S.lfoSel + 1), r.reduced(8.0f, 3.0f).withHeight(19.0f), juce::Justification::centredLeft, false);
        }, [&S, &P] { return juce::String(S.lfoSel) + ":" + juce::String((int)std::lround(P.value(S.lfoP(0)))); });
        knob([&S] { return S.lfoP(2); }, "clock", x + 172, y + 300, KD, false, KR_NSYNC);
        knob([&S] { return S.lfoP(4); }, "delay", x + 284, y + 300, KD);
        leds([&S] { return S.lfoP(3); }, { "mono", "poly", "random" }, x + 344, y + 248, 120, 30);
        x += 480 + G;

        section({ x, y, X1 - x, H3 }, "AMP");
        knob(fixed(P_LEVEL), "level", x + 60, y + 138, KD);
        knob(fixed(P_A_VEL), "velocity", x + 172, y + 138, KD);
        knob(fixed(P_PAN), "pan", x + 284, y + 138, KD, true);
        knob(fixed(P_A_LFO1), "tremolo", x + 60, y + 300, KD);
        knob(fixed(P_PAN_LFO2), "auto pan", x + 172, y + 300, KD);
    }

    /* ================================================================ row 4: MOD MATRIX, ARPEGGIATOR, EFFECTS */
    {
        float x = X0, y = R4;
        section({ x, y, 660, H4 }, "MOD MATRIX");
        for (int k = 0; k < KR_NSLOT; k++)
            selKey(button(juce::String("slot ") + juce::String(k + 1), x + 40 + 60.0f * (float)k, y + 150, juce::String(k + 1),
                   [&S, k] { S.slotSel = k; S.touched(S.slotP(1)); }, [&P, k] {
                       bool used = (int)std::lround(P.value(P_M1_SRC + 3 * k)) != MS_OFF && (int)std::lround(P.value(P_M1_DST + 3 * k)) != MD_OFF;
                       return used ? 1.0f : 0.0f;
                   }), [&S, k] { return S.slotSel == k; });
        knob([&S] { return S.slotP(0); }, "source", x + 418, y + 150, KS, false, NMS);
        knob([&S] { return S.slotP(1); }, "target", x + 512, y + 150, KS);
        knob([&S] { return S.slotP(2); }, "amount", x + 606, y + 150, KS, true);
        x += 660 + G;

        section({ x, y, 800, H4 }, "ARPEGGIATOR");
        withParam(button("arp on", x + 50, y + 150, "on", toggle(P_ARP_ON), [&P] {
            if (P.value(P_ARP_ON) < 0.5f) return 0.0f;
            int st = P.arpStep.load();
            return st < 0 || (st & 1) == 0 ? 1.0f : 0.45f;
        }), P_ARP_ON);
        withParam(button("arp hold", x + 122, y + 150, "hold", toggle(P_ARP_HOLD), onoff(P_ARP_HOLD)), P_ARP_HOLD);
        withParam(button("arp sync", x + 194, y + 150, "sync", toggle(P_ARP_SYNC), onoff(P_ARP_SYNC)), P_ARP_SYNC);
        const int ap[6] = { P_ARP_MODE, P_ARP_RANGE, P_ARP_PATTERN, P_ARP_DIV, P_ARP_GATE, P_ARP_TEMPO };
        const char *an[6] = { "mode", "range", "pattern", "division", "gate", "tempo" };
        const int as[6] = { NAM, 3, KR_NPATTERN, NAD, 0, 0 };
        for (int k = 0; k < 6; k++) knob(fixed(ap[k]), an[k], x + 280 + 94.0f * (float)k, y + 150, KS, false, as[k]);
        x += 800 + G;

        section({ x, y, X1 - x, H4 }, "EFFECTS");
        const char *fxn[8] = { "eq lo", "eq hi", "formant", "dist", "phaser", "chorus", "delay", "reverb" };
        for (int k = 0; k < 8; k++)
        {   /* as the other select keys: LED full on, the one the knobs show; a dim glow, that effect is on */
            auto *b = button(juce::String("fx ") + fxn[k], x + 52 + 88.0f * (float)(k % 4), y + (k < 4 ? 108.0f : 204.0f), fxn[k], [&S, k] { S.fxSel = k; S.touched(S.fxP(0)); },
                             [&S, k] { return S.fxInUse(k) ? 1.0f : 0.0f; }, 19.0f);
            selKey(b, [&S, k] { return S.fxSel == k; });
        }
        for (int k = 0; k < 5; k++)
            knob([&S, k] { return S.fxP(k); }, "fx " + juce::String(k + 1), x + 404 + 96.0f * (float)k, y + 160, KS, false, 0,
                 [&S, k] { return S.fxLabel(k); });
    }
    /* the line along the bottom, the maker's plaque at its right */
    {
        float y = R4 + H4 + 26.0f;
#ifdef JucePlugin_VersionString
        text(X0 + 4, y, juce::String("VERSION ") + JucePlugin_VersionString + "   |   UP TO 32 VOICES   |   HYPERSAW - DUAL MODE - 128 WAVES - MPE", 16.0f, SUB, 0, false, 0.1f);
#else
        text(X0 + 4, y, "UP TO 32 VOICES   |   HYPERSAW - DUAL MODE - 128 WAVES - MPE", 16.0f, SUB, 0, false, 0.1f);
#endif
        plaque = { X1 - 64, y - 6 };
    }
}

/* the rectangles the print and the parts take (the overlap check) */
std::vector<PanelView::Box> PanelView::boxes() const
{
    std::vector<Box> v;
    auto &F = Fonts::get();
    for (auto &t : texts) {
        auto font = (t.bold ? F.heading(t.size) : F.print(t.size)).withExtraKerningFactor(t.kern);
        float w = juce::GlyphArrangement::getStringWidth(font, t.s);
        float x = t.just == 1 ? t.at.x - w * 0.5f : t.just == 2 ? t.at.x - w : t.at.x;
        v.push_back({ { x, t.at.y - font.getAscent() * 0.78f, w, font.getAscent() * 0.78f + font.getDescent() * 0.6f }, "print '" + t.s + "'", 0 });
    }
    for (auto *c : controls) {
        if (auto *k = dynamic_cast<Knob *>(c)) {
            auto ctr = k->getBounds().toFloat().getCentre();
            float r = k->diameter * 0.5f + 16.0f;
            v.push_back({ { ctr.x - r, ctr.y - r, r * 2, r * 2 }, "knob " + k->label, 1 });
        } else if (auto *l = dynamic_cast<LedList *>(c)) {
            auto f = Fonts::get().print(20.5f);
            float w = 0;
            for (auto &n : l->names) w = juce::jmax(w, juce::GlyphArrangement::getStringWidth(f, n));
            auto b = l->getBounds().toFloat().reduced(0.0f, LedList::PAD);
            v.push_back({ b.withWidth(34.0f + w), "leds " + l->names[0], 1 });
        }
    }
    for (auto *b : buttons) {
        auto c = b->getBounds().toFloat().getCentre();
        v.push_back({ { c.x - Button::KW * 0.5f - 3, c.y + Button::LED_DY - 6, Button::KW + 6, Button::KEY_DY + Button::KH * 0.5f + 3 - (Button::LED_DY - 6) }, "key " + b->name, 1 });
    }
    v.push_back({ vfd.getBounds().toFloat().expanded(10.0f), "the LCD", 1 });
    for (auto &f : frames) if (f.kind != 2) v.push_back({ f.r, "frame", 2 });
    for (auto *c : controls)
        if (auto *f = dynamic_cast<PFader *>(c)) {
            auto t = f->track().translated((float)f->getX(), (float)f->getY());
            v.push_back({ { t.getCentreX() - 26.0f * f->capScale, t.getY() - 22.0f * f->capScale, 52.0f * f->capScale, t.getHeight() + 44.0f * f->capScale }, "fader " + f->label, 1 });
        }
    return v;
}

/* --------------------------------------------------------------------------------- the face --- */
static juce::Image makeCoat(float s, const std::atomic<bool> *abort, const std::vector<kr_art::Zone> &zones, juce::Rectangle<float> part = {})
{
    /* where hands go: the cutoff, the patch keys and VALUE, OSC 1's knobs, the delay; fingerprints near them, never on a
       knob (the knobs are drawn over the coat) */
    std::vector<juce::Rectangle<float>> wear = { { 500, 830, 130, 130 }, { 1800, 170, 130, 110 }, { 1860, 150, 230, 190 }, { 130, 420, 300, 240 },
                                                 { 1060, 1230, 480, 110 }, { 1980, 1240, 420, 110 } };
    /* (fingerprints on the body, where hands reach past the fields: between them, at the edges) */
    std::vector<kr_art::Print> prints = { { { 715, 560 }, 8.5f, 0.4f, 11 }, { { 1015, 960 }, 8.0f, -0.3f, 12 }, { { 1590, 1210 }, 8.0f, 1.2f, 13 },
                                          { { 2446, 760 }, 8.5f, 0.1f, 14 }, { { 760, 1398 }, 8.0f, -0.6f, 16 }, { { 2005, 1000 }, 9.0f, 0.8f, 15 } };
    return kr_art::paint((int)PanelView::W, (int)PanelView::H, s, BODY, 0x8080u, kr_art::LAMP, wear, prints, abort, 0.8f, 0.3f, part, &zones);
}

void PanelView::composeFace(float s)
{
    faceScale = s;
    face = juce::Image(juce::Image::ARGB, (int)std::lround(W * s), (int)std::lround(H * s), true);
    juce::Graphics fg(face);
    fg.addTransform(juce::AffineTransform::scale(s));
    paintFace(fg, *coatImg, { 0, 0, W, H });
}

void PanelView::renderFaceNow(float s)
{
    if (coatImg == nullptr || coatScale < s - 0.01f) { delete coatImg; coatImg = new juce::Image(makeCoat(s, nullptr, zones())); coatScale = s; }
    composeFace(s);
}

void PanelView::startUpgrade(float s)
{
    if (upgrader.joinable()) upgrader.join();
    delete upgraded.exchange(nullptr);
    upgrading = true;
    upgradedScale = s;
    upgrader = std::thread([this, s, z = zones()] {
        auto *im = new juce::Image(makeCoat(s, &abortUpgrade, z));
        if (abortUpgrade.load() || !im->isValid()) { delete im; return; }
        delete upgraded.exchange(im);
    });
}

/* (on the message thread, from tick: the finer picture, when the thread has it) */
void PanelView::takeUpgrade()
{
    auto *im = upgraded.exchange(nullptr);
    if (im == nullptr) return;
    if (upgrader.joinable()) upgrader.join();
    const float s = upgradedScale;
    if (s > coatScale) { delete coatImg; coatImg = new juce::Image(*im); coatScale = s; }
    delete im;
    upgrading = false;
    composeFace(coatScale);
    repaint();
}

void PanelView::paintFace(juce::Graphics &g, const juce::Image &coat, juce::Rectangle<float> coatArea)
{
    auto &F = Fonts::get();
    g.fillAll(Colour(0xff0a0a0b));
    const float CH = 70.0f;
    juce::Path panelShape;
    panelShape.addRoundedRectangle(CH, 0.0f, W - 2.0f * CH, H - 4.0f, 4.0f);
    {
        juce::Graphics::ScopedSaveState ss(g);
        g.reduceClipRegion(panelShape);
        g.drawImage(coat, coatArea, juce::RectanglePlacement::stretchToFit);
    }
    /* the edge of the panel: rolled, light along the top, dark under */
    g.setColour(Colour(0x55fff0e6)); g.drawLine(CH + 8, 1.6f, W - CH - 8, 1.6f, 1.2f);
    g.setColour(Colour(0x90000000)); g.strokePath(panelShape, juce::PathStrokeType(1.6f));
    g.setColour(Colour(0x40000000)); g.drawLine(CH + 8, H - 5.0f, W - CH - 8, H - 5.0f, 2.0f);
    /* the walnut cheeks */
    kr_art::wood(g, { 0, 0, CH, H }, 0x7A11u, true);
    kr_art::wood(g, { W - CH, 0, CH, H }, 0x7A22u, false);
    {
        /* ten years of hands resting on the cheeks: the oil worn lighter and smoother there, a dent or two */
        auto rest = [&g](juce::Point<float> c, float rx, float ry) {
            juce::ColourGradient wr(Colour(0x30d8b48a), c.x, c.y, Colour(0x00d8b48a), c.x + rx, c.y, true);
            g.setGradientFill(wr); g.fillEllipse(c.x - rx, c.y - ry, rx * 2, ry * 2);
        };
        rest({ 38, 980 }, 34, 190); rest({ W - 36, 520 }, 32, 150);
        g.setColour(Colour(0x50140b05)); g.fillEllipse(22, 612, 5, 2.5f); g.fillEllipse(W - 48, 1102, 4, 2);
        g.setColour(Colour(0x30ffe0c0)); g.drawLine(23, 611.5f, 26, 611.5f, 0.5f);
    }
    if (xmas) {
    /* a breath of snow: along the bottom edge, in the corners, where nothing is printed */
    kr_art::snow(g, { 1240, H - 34, 860, 30 }, 0x5A0u, 1);
    kr_art::snow(g, { CH + 2, H - 60, 30, 56 }, 0x5A1u, 2);
    kr_art::snow(g, { W - CH - 32, H - 70, 30, 66 }, 0x5A2u, 3);
    kr_art::snow(g, { W - CH - 26, 76, 24, 250 }, 0x5A3u, 3);
    kr_art::snow(g, { CH + 2, 330, 26, 380 }, 0x5A4u, 2);
    }

    /* the sections: dark boxes printed on the body, their edge catching a little light; the display's window */
    for (auto &f : frames) {
        if (f.kind == 0) {
            /* (the box itself is ink in the coat - see zones(); here only the ink's thin edge catching the light) */
            auto r = f.r;
            g.setColour(BOX_EDGE); g.drawRoundedRectangle(r.reduced(0.6f), 9.0f, 0.8f);
        } else if (f.kind == 2) {
            kr_art::recess(g, f.r, 5.0f, 5.0f);
            g.setColour(Colour(0xff030405)); g.fillRoundedRectangle(f.r, 5.0f);
            g.setColour(Colour(0x30ffffff)); g.drawRoundedRectangle(f.r.expanded(1.0f), 6.0f, 0.8f);
        }
    }
    for (auto &l : lines) { g.setColour(l.c); g.drawLine(l.l, l.w); }
    /* dust: it gathers along the lower inside edge of the fields and in their corners */
    {
        juce::Random rd(0xD057);
        for (auto &f : frames) {
            if (f.kind != 0) continue;
            for (int q = 0; q < (int)(f.r.getWidth() * 0.16f); q++) {
                float x = f.r.getX() + 4.0f + rd.nextFloat() * (f.r.getWidth() - 8.0f);
                float y = f.r.getBottom() - 2.0f - std::pow(rd.nextFloat(), 3.0f) * 14.0f;
                g.setColour(Colour::greyLevel(0.72f + 0.15f * rd.nextFloat()).withAlpha(0.18f + 0.3f * rd.nextFloat()));
                float sz = 0.5f + rd.nextFloat() * rd.nextFloat() * 1.4f;
                g.fillEllipse(x, y, sz, sz * 0.8f);
            }
            for (int corner = 0; corner < 4; corner++)
                for (int q = 0; q < 14; q++) {
                    float cx = corner & 1 ? f.r.getRight() - 3.0f : f.r.getX() + 3.0f, cy = corner & 2 ? f.r.getBottom() - 3.0f : f.r.getY() + 3.0f;
                    float a = rd.nextFloat() * 1.57f, rr = std::pow(rd.nextFloat(), 2.0f) * 16.0f;
                    float px = cx + (corner & 1 ? -1.0f : 1.0f) * std::cos(a) * rr, py = cy + (corner & 2 ? -1.0f : 1.0f) * std::sin(a) * rr;
                    g.setColour(Colour::greyLevel(0.7f).withAlpha(0.2f + 0.25f * rd.nextFloat()));
                    g.fillEllipse(px, py, 0.7f, 0.6f);
                }
        }
    }
    /* the faders' slots: cut into the box, a scale printed beside each, rubbed thin where the thumbs go */
    {
        juce::Random rnd(0x5107u);
        for (auto &sl : slots) {
            kr_art::recess(g, sl.expanded(2.0f, 1.5f), 2.0f, 3.0f);
            kr_art::sliderSlot(g, sl);
            const float worn = 0.55f + 0.45f * rnd.nextFloat();
            for (int q = 0; q <= 10; q++) {
                float yy = sl.getY() + 6.0f + (sl.getHeight() - 12.0f) * (float)q / 10.0f;
                float len = (q % 5 == 0) ? 12.0f : 7.0f;
                float a = (q >= 3 && q <= 7) ? worn * (0.75f + 0.25f * rnd.nextFloat()) : 0.9f + 0.1f * rnd.nextFloat();
                g.setColour(SCALE.withAlpha(a * 0.85f));
                g.drawLine(sl.getX() - 16.0f - len, yy, sl.getX() - 16.0f, yy, (q % 5 == 0) ? 2.0f : 1.4f);
            }
            g.setColour(Colour(0x24301e08)); g.fillEllipse(sl.getCentreX() - 4.0f, sl.getBottom() - 6.0f, 8.0f, 5.0f);
        }
    }
    /* the knobs' scales: white strokes round them as the JP prints them (a choice: one for each step), the ends and
       a bipolar knob's middle longer */
    for (auto &d : dots) {
        if (d.steps < 0) continue;
        int n = d.steps > 1 && d.steps <= 16 ? d.steps : 21;
        for (int q = 0; q < n; q++) {
            float t = n > 1 ? (float)q / (float)(n - 1) : 0.5f;
            float a = (-0.75f + 1.5f * t) * PI;
            bool major = q == 0 || q == n - 1 || (d.centre && n == 21 && q == 10);
            float r0 = d.r + 1.0f, r1 = d.r + (major ? 11.0f : 7.0f);
            float sx = std::sin(a), sy = -std::cos(a);
            g.setColour(SCALE.withAlpha(major ? 0.85f : 0.55f)); g.drawLine(d.c.x + sx * r0, d.c.y + sy * r0, d.c.x + sx * r1, d.c.y + sy * r1, major ? 1.8f : 1.1f);
        }
    }
    /* the print: white ink on the lacquer, a hair of shadow */
    for (auto &t : texts) {
        auto font = (t.bold ? F.heading(t.size) : F.print(t.size)).withExtraKerningFactor(t.kern);
        float w = juce::GlyphArrangement::getStringWidth(font, t.s);
        float x = t.just == 1 ? t.at.x - w * 0.5f : t.just == 2 ? t.at.x - w : t.at.x;
        /* ten years: print next to the busiest controls rubbed thin by fingers (in places, never all of it) */
        float rub = 0.0f;
        for (auto &wa : wearAt) {
            if (wa.w < 0.45f) continue;
            float dx = (x + w * 0.5f) - wa.c.x, dy = t.at.y - 8.0f - wa.c.y, reach = wa.r + 40.0f;
            float d2 = dx * dx + dy * dy;
            if (d2 < reach * reach) rub = juce::jmax(rub, (wa.w - 0.45f) / 0.55f * (1.0f - std::sqrt(d2) / reach));
        }
        g.setFont(font);
        g.setColour(Colour(0x50000000).withMultipliedAlpha(1.0f - 0.5f * rub));
        g.drawSingleLineText(t.s, (int)std::lround(x + 0.6f), (int)std::lround(t.at.y + 0.8f));
        g.setColour(t.c.withMultipliedAlpha(1.0f - 0.28f * rub));
        g.drawSingleLineText(t.s, (int)std::lround(x), (int)std::lround(t.at.y));
        if (rub > 0.05f) {
            /* (worn through: little gaps in the ink, the box's colour showing) */
            juce::Random rr((juce::int64)(t.s.hashCode() ^ (int)x));
            g.setColour(BOX.withAlpha(0.85f));
            for (int q = 0; q < (int)(rub * 14.0f); q++)
                g.fillEllipse(x + rr.nextFloat() * w, t.at.y - t.size * 0.9f * rr.nextFloat(), 0.8f + rr.nextFloat() * 1.4f, 0.6f + rr.nextFloat());
        }
    }
    /* four screws at the panel's corners, the scratches a screwdriver left */
    kr_art::screw(g, { CH + 16, 16 }, 6.0f, 0xA11u, false);
    kr_art::screw(g, { W - CH - 16, 16 }, 6.0f, 0xA12u, false);
    kr_art::screw(g, { CH + 16, H - 18 }, 6.0f, 0xA13u, false);
    kr_art::screw(g, { W - CH - 16, H - 18 }, 6.0f, 0xA14u, false);
    kr_art::scratch(g, { CH + 26, 22 }, 0.3f, 16, 0.2f, 0.4f, 0x51u);
    kr_art::scratch(g, { W - CH - 40, H - 30 }, 0.4f, 22, 0.2f, 0.45f, 0x53u);
    kr_art::scratch(g, { 1240, H - 12 }, 0.02f, 34, 0.1f, 0.3f, 0x55u);
    kr_art::chip(g, { CH, H - 22, 18, 18 }, 2, 0xC41u);
    /* the decoration: the string of lights along the top (the bulbs themselves are drawn as they twinkle), the fir
       twig with its baubles and the bow in the corner by the name */
    if (xmas) {
    kr_art::lightString(&g, CH + 70, W - CH - 70, 14.0f, 22.0f, 30);
    kr_art::firTwig(g, { 250, 92 }, { 525, 142 }, 15.0f, 0xF1Au);
    kr_art::firTwig(g, { 272, 98 }, { 400, 80 }, 12.0f, 0xF1Bu);
    kr_art::bauble(g, { 352, 136 }, 15.0f, BAUBLE_RED, { 348, 108 }, 0xBA1u);
    kr_art::bauble(g, { 430, 150 }, 12.0f, BAUBLE_GOLD, { 428, 120 }, 0xBA2u);
    kr_art::bauble(g, { 494, 126 }, 9.0f, Colour(0xffe9e4da), { 488, 100 }, 0xBA3u);
    kr_art::bow(g, { 252, 100 }, 30.0f, 0xB0E1u);
    }
    /* the maker's plaque */
    if (tag.isValid()) {
        float pw = 116.0f, ph = pw * (float)tag.getHeight() / (float)juce::jmax(1, tag.getWidth());
        auto r = juce::Rectangle<float>(pw, ph).withCentre(plaque);
        kr_art::recess(g, r.expanded(3), 3.0f, 3.0f);
        g.setColour(Colour(0xff050506)); g.fillRoundedRectangle(r.expanded(3), 3.0f);
        g.drawImage(tag, r);
        g.setColour(Colour(0x16ffffff)); g.fillRect(r.withHeight(r.getHeight() * 0.3f));
    }
}

void PanelView::paint(juce::Graphics &g)
{
    const float density = g.getInternalContext().getPhysicalPixelScaleFactor();
    /* (under a zoom the whole picture stays about the size it has without it; the section is drawn sharp below) */
    const float full = sharp.fullCapped(density, W, H, 24.0f);
    const float need = juce::jlimit(1.0f, 2.5f, std::ceil(full * 2.0f) / 2.0f);
    if (!face.isValid()) {
        float s0 = juce::jmin(need, 1.0f);
        if (coatImg == nullptr || coatScale < s0 - 0.01f) { delete coatImg; coatImg = new juce::Image(makeCoat(s0, nullptr, zones())); coatScale = s0; }
        composeFace(coatScale);
    }
    if (need > faceScale + 0.01f && !upgrading && !sharp.moving) {
        if (coatScale >= need - 0.01f) composeFace(coatScale);
        else startUpgrade(need);
    }
    g.drawImage(face, juce::Rectangle<float>(0, 0, W, H), juce::RectanglePlacement::stretchToFit);
    sharp.draw(g, density, faceScale, [this](juce::Graphics &zg, float zd) {
        /* the shown section's coat made anew at its size (the grain, the oil, the dust where they are on the whole) */
        auto part = sharp.r.expanded(4.0f).getIntersection({ 0, 0, W, H });
        auto coat = makeCoat(juce::jmin(zd, 3.5f), nullptr, zones(), part);
        paintFace(zg, coat, part);
    });
}

/* the section boxes, as printed into the coat */
std::vector<kr_art::Zone> PanelView::zones() const
{
    std::vector<kr_art::Zone> z;
    for (auto &f : frames) if (f.kind == 0) z.push_back({ f.r, 7.0f, BOX, 1.35f });
    return z;
}

/* the room's light over all of it - the knobs, faders and keys included (a section under the zoom too) */
void PanelView::paintOverChildren(juce::Graphics &g)
{
    /* the fairy lights: each bulb twinkling at its own pace */
    static const Colour COL[4] = { Colour(0xffff3b2a), Colour(0xffffc24a), Colour(0xff4fd26a), Colour(0xfffff1d6) };
    if (!xmas) { kr_art::roomLight(g, { 0, 0, W, H }, kr_art::LAMP); return; }
    auto at = kr_art::lightString(nullptr, 70.0f + 70.0f, W - 70.0f - 70.0f, 14.0f, 22.0f, 30);
    const double t = juce::Time::getMillisecondCounterHiRes() * 0.001;
    for (size_t k = 0; k < at.size(); k++) {
        float rate = 0.35f + 0.13f * (float)((k * 7) % 5), ph = (float)k * 1.7f;
        float on = 0.72f + 0.28f * std::sin((float)t * rate * 2.0f * PI + ph);
        if (lightsStill) on = 0.9f;
        kr_art::bulb(g, at[k], COL[k % 4], on, ((float)((k * 5) % 7) - 3.0f) * 0.06f);
    }
    kr_art::roomLight(g, { 0, 0, W, H }, kr_art::LAMP);
}

void PanelView::tick()
{
    takeUpgrade();
    for (auto *c : controls) if (c->changed()) c->repaint();
    for (auto *b : buttons) b->refresh();
    for (auto *sc : screens) sc->refresh();
    for (auto *c : controls) if (auto *k = dynamic_cast<Knob *>(c)) if (k->labelChanged()) k->repaint();
    vfd.refresh();
    if (xmas && !lightsStill && ++twinkle % 3 == 0) repaint(0, 0, (int)W, 72);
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
