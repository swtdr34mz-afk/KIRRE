/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (KIRRE) */
/* The fader page (as on JD-NEIN, SCHULTZ and SUPERLOVA): FADERS swaps the panel for it, at the same size, PANEL swaps
 * back. Every parameter straight to hand - faders for values (drag, Shift: fine, double-click: its default, the wheel),
 * LEDs for a few choices (a click), small LCD windows for long lists (a click: the list; the wheel: the next).
 * Right-click: the host's menu. The sections flow into as many rows as the width needs, each row spread to fill it. */
#include "PluginEditor.h"
#include "SwtdGesture.h"
#include "Art.h"
#include "Plates.h"
#include "Theme.h"
#include <cmath>
#include "../common/SwtdPicture.h"

using namespace kr_ui;
using juce::Colour;

namespace {
/* the panel's colours (Theme.h) */
#define C_COAT kr_theme::BODY
#define C_INK kr_theme::PRINT
#define C_LED kr_theme::LED
constexpr float FW = 70.0f, LW = 118.0f, SW = 160.0f;   /* a fader's column, an LED list's, a window's */
constexpr float EAR = 70.0f, UTOP = 0.0f, HEADH = 150.0f, BOTTOM = 26.0f, SIDE = EAR + 10.0f;
juce::uint32 hashOf(const juce::String &s, int x, int y) { return (juce::uint32)s.hashCode() * 2654435761u ^ (juce::uint32)(x * 73856093 ^ y * 19349663); }
}

/* --------------------------------------------------------------------------------- controls --- */
void PFader::paint(juce::Graphics &g)
{
    auto t = track();
    float y = t.getBottom() - norm() * t.getHeight();
    float sc = juce::jlimit(1.0f, 3.0f, std::ceil(g.getInternalContext().getPhysicalPixelScaleFactor() * 2.0f) / 2.0f);
    const juce::uint32 hs = hashOf(label, getX(), getY());
    if (bare) {
        /* the stem without its cap: a flat steel tab, a bit of grime at its foot */
        juce::Rectangle<float> st(t.getCentreX() - 4.5f, y - 13.0f, 9.0f, 26.0f);
        g.setColour(Colour(0x55000000)); g.fillRoundedRectangle(st.translated(1.6f, 2.2f).expanded(1.0f), 1.5f);
        juce::ColourGradient m(Colour(0xff6c6f72), st.getX(), 0, Colour(0xff2a2c2e), st.getRight(), 0, false);
        m.addColour(0.35, Colour(0xffc9cdd0)); m.addColour(0.55, Colour(0xff8d9195));
        g.setGradientFill(m); g.fillRoundedRectangle(st, 1.2f);
        g.setColour(Colour(0x60000000)); g.drawRoundedRectangle(st, 1.2f, 0.8f);
        g.setColour(Colour(0x30ffffff)); g.drawLine(st.getX() + 2.0f, st.getY() + 3.0f, st.getX() + 2.0f, st.getBottom() - 3.0f, 0.7f);
        g.setColour(Colour(0x40281e0a)); g.fillRect(st.getX() + 1.0f, st.getBottom() - 5.0f, st.getWidth() - 2.0f, 4.0f);
        return;
    }
    /* no two caps sit quite the same: a hair to one side, one or two a little tilted, the grip of some rubbed shiny */
    const float jx = ((float)(hs % 7u) - 3.0f) * 0.25f, tilt = (hs % 9u == 0) ? ((hs >> 8) % 2u ? 0.03f : -0.025f) : 0.0f;
    auto img = kr_art::cap(hs, sc, (float)getX() + t.getCentreX(), (float)getY() + t.getCentreY());
    const float cs = capScale;
    juce::Rectangle<float> cr(t.getCentreX() + (jx - kr_art::CAP_CX) * cs, y - kr_art::CAP_CY * cs, kr_art::CAP_W * cs, kr_art::CAP_H * cs);
    juce::Graphics::ScopedSaveState ss(g);
    if (tilt != 0.0f) g.addTransform(juce::AffineTransform::rotation(tilt, cr.getCentreX(), cr.getCentreY()));
    g.setOpacity(1.0f);   /* (an image takes the last colour's alpha: the part must not be see-through) */
    g.drawImage(img, cr, juce::RectanglePlacement::stretchToFit);
    if (hs % 4u == 1u) {
        /* a thumb's polish on the grip */
        juce::ColourGradient p(Colour(0x1cffffff), cr.getCentreX(), cr.getY() + 18.0f, Colour(0x00ffffff), cr.getCentreX() + 12.0f, cr.getY() + 18.0f, true);
        g.setGradientFill(p); g.fillEllipse(cr.getCentreX() - 12.0f, cr.getY() + 13.0f, 24.0f, 10.0f);
    }
}
void PFader::mouseDown(const juce::MouseEvent &e) { if (hostMenu(e)) return; startV = norm(); begin(); }
void PFader::mouseDrag(const juce::MouseEvent &e)
{
    if (menuClick) return;
    float sens = track().getHeight() * (e.mods.isShiftDown() ? 5.0f : 1.0f);
    setNorm(startV - (float)e.getDistanceFromDragStartY() / sens);
}
void PFader::mouseUp(const juce::MouseEvent &) { if (!menuClick) end(); menuClick = false; }
void PFader::mouseDoubleClick(const juce::MouseEvent &e) { if (!e.mods.isPopupMenu()) resetToDefault(); }
void PFader::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w)
{
    if (w.deltaY == 0.0f) return;
    int i = index();
    auto k = kr_param_info(i)->kind;
    float step = (k == PK_CHOICE || k == PK_SWITCH) ? 1.0f / juce::jmax(1.0f, kr_param_max(i)) : 1.0f / 127.0f;
    if (int d = swtd::wheelSteps(this, w)) { swtd::gestureTouch(this, shell.proc.param(i)); setNorm(norm() + (float)d * step); }
}

void PLeds::paint(juce::Graphics &g)
{
    int sel = (int)std::lround(value());
    g.setFont(Fonts::get().print(16.0f));
    for (int i = 0; i < names.size(); i++) {
        float y = PAD + ROW * 0.5f + ROW * (float)i;
        kr_art::led(g, { 14.0f, y }, 4.5f, C_LED, i == sel ? 1.0f : 0.0f);
        g.setColour(i == sel ? C_INK : C_INK.withAlpha(0.7f));
        g.drawText(names[i], juce::Rectangle<float>(27.0f, y - ROW * 0.5f, (float)getWidth() - 27.0f, ROW), juce::Justification::centredLeft);
    }
}
void PLeds::mouseDown(const juce::MouseEvent &e)
{
    if (hostMenu(e)) return;
    int i = juce::jlimit(0, names.size() - 1, (int)((e.position.y - PAD) / ROW));
    begin(); setValue((float)i); end();
    repaint();
}

void PSelect::paint(juce::Graphics &g)
{
    /* a small LCD window, set into the lacquer (its bezel black, a hair of light along its lower edge) */
    auto r = getLocalBounds().toFloat().reduced(3.0f);
    g.setColour(Colour(0x55000000)); g.fillRoundedRectangle(r.expanded(2.5f).translated(0, -0.8f), 4.0f);
    g.setColour(Colour(0x40fffff0)); g.drawLine(r.getX() + 3, r.getBottom() + 2.6f, r.getRight() - 3, r.getBottom() + 2.6f, 0.8f);
    g.setColour(Colour(0xff050507)); g.fillRoundedRectangle(r, 3.0f);
    auto in = r.reduced(3.0f);
    g.setColour(kr_theme::VFD_BG); g.fillRoundedRectangle(in, 2.0f);
    juce::String t = index() >= 0 ? krValueText(index(), value()) : juce::String();
    g.setFont(Fonts::get().text(21.0f));
    g.setColour(kr_theme::VFD_GLOW); g.drawFittedText(t, in.reduced(8, 0).toNearestInt().translated(0, 1), juce::Justification::centredLeft, 1, 0.7f);
    g.setColour(kr_theme::WIN_TEXT); g.drawFittedText(t, in.reduced(8, 0).toNearestInt(), juce::Justification::centredLeft, 1, 0.7f);
    juce::Path p; float x = in.getRight() - 10, y = in.getCentreY();
    p.addTriangle(x - 4, y - 2, x + 4, y - 2, x, y + 3);
    g.setColour(kr_theme::WIN_TEXT.withAlpha(0.6f)); g.fillPath(p);
    kr_art::vfdGlass(g, in);
}
void PSelect::mouseDown(const juce::MouseEvent &e)
{
    if (hostMenu(e)) return;
    juce::PopupMenu m;
    int p = index();
    auto *d = kr_param_info(p);
    int cur = (int)std::lround(value());
    for (int i = 0; i < d->count; i++) m.addItem(i + 1, krValueText(p, (float)i), true, i == cur);
    juce::Component::SafePointer<PSelect> self(this);
    m.setLookAndFeel(&getLookAndFeel());   /* (the editor's MenuLook: the menu sits on the desktop, not in the panel) */
    m.showMenuAsync(menuAt(*this), [self](int r) {
        if (r <= 0 || !self) return;
        self->begin(); self->setValue((float)(r - 1)); self->end();
        self->repaint();
    });
}
void PSelect::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w)
{
    if (w.deltaY == 0.0f) return;
    int d = (-swtd::wheelSteps(this, w));
    if (d == 0) return;
    swtd::gestureTouch(this, shell.proc.param(index()));
    setValue(juce::jlimit(0.0f, kr_param_max(index()), value() + (float)d));
    repaint();
}

/* ----------------------------------------------------------------------------------- layout --- */
Palette::Palette(Shell &s) : vfd(s), back("panel"), shell(s)
{
    addAndMakeVisible(vfd);
    back.onPress = [&s] { s.setPalette(false); };
    back.lit = [] { return 0.0f; };
    addAndMakeVisible(back);
}

void Palette::layout(float width, float height)
{
    ctrls.clear(); screens.clear(); bands.clear(); labels.clear(); slots.clear();
    bg = {}; bgScale = 0;
    w = width; h = height;
    /* the head: the name, the LCD (the same as the panel's: click for the patches, the wheel steps), PANEL */
    head = { SIDE, 22.0f, w - 2 * SIDE, HEADH - 22.0f };
    {
        const float vw = 400.0f, vh = 96.0f;
        vfd.setBounds((int)std::lround(head.getCentreX() - vw * 0.5f), (int)std::lround(head.getCentreY() - vh * 0.5f), (int)vw, (int)vh);
        float bx = head.getRight() - 80.0f, by = head.getCentreY() - 14.0f;
        back.setBounds((int)(bx - 50), (int)(by - 50), 100, 100);
    }
    struct Col { int kind; int p; juce::String l; juce::StringArray names; int p2 = -1; juce::String l2;
                 float colW() const { return kind == 0 ? FW : kind == 1 ? (names.size() <= 2 ? 88.0f : LW) : kind == 3 ? 190.0f : SW; } };
    auto F = [](int p, const char *l) { return Col{ 0, p, l, {} }; };
    auto L = [](int p, const char *l, juce::StringArray n) { return Col{ 1, p, l, std::move(n) }; };
    auto Sl = [](int p, const char *l, int p2 = -1, const char *l2 = "") { return Col{ 2, p, l, {}, p2, l2 }; };
    auto Wv = [](int p) { return Col{ 3, p, "", {} }; };   /* the wavetable's screen (click: all 128) */
    struct Sec { juce::String title; std::vector<Col> cols; float width() const {
        float x = 14.0f; for (auto &c : cols) x += c.colW(); return x; } };
    const juce::StringArray OFFON{ "off", "on" };
    std::vector<Sec> secs = {
        { "VOICE", { L(P_MODE, "mode", { "wave", "hyper" }), L(P_DUAL, "dual", OFFON), F(P_DUAL_DET, "detune"), F(P_PANORAMA, "width"),
                     L(P_MONO, "mono", OFFON), F(P_GLIDE, "glide"), Sl(P_BEND, "bend", P_VOICES, "voices"), L(P_MPE, "mpe", OFFON),
                     Sl(P_MPE_RANGE, "mpe range") } },
        { "OSC 1", { Sl(P_O1_TUNE, "tune", P_O1_WAVE, "wavetable"), Wv(P_O1_WAVE), F(P_O1_PW, "width"), F(P_O1_SAW, "saw"), F(P_O1_WLVL, "wave"),
                     F(P_O1_PULSE, "pulse"), F(P_O1_LFO1, "vibrato"), F(P_O1_LFO2, "pwm") } },
        { "OSC 2", { Sl(P_O2_TUNE, "tune", P_O2_WAVE, "wavetable"), Wv(P_O2_WAVE), F(P_O2_DETUNE, "detune"), F(P_O2_PW, "width"), F(P_O2_SAW, "saw"),
                     F(P_O2_WLVL, "wave"), F(P_O2_PULSE, "pulse"), F(P_O2_LFO1, "vibrato"), F(P_O2_LFO2, "pwm") } },
        { "SUBS", { L(P_S1_SHAPE, "sub 1", { "saw", "square", "pulse", "tri" }), F(P_S1_LEVEL, "level"), L(P_S1_OCT, "oct", { "root", "-1" }),
                    F(P_S1_DETUNE, "detune"), L(P_S2_SHAPE, "sub 2", { "saw", "square", "pulse", "tri" }), F(P_S2_LEVEL, "level"),
                    L(P_S2_OCT, "oct", { "root", "-1" }), F(P_S2_DETUNE, "detune") } },
        { "HYPERSAW / COMMON", { F(P_HS_INT, "intensity"), F(P_HS_SPREAD, "spread"), L(P_HS_SUB, "hs sub", OFFON), L(P_SYNC, "sync", OFFON),
                                 F(P_FM, "fm"), L(P_AUX_MODE, "aux", { "noise", "ring" }), F(P_AUX_LEVEL, "aux lvl"), F(P_NOISE_HP, "noise hp") } },
        { "FILTER 1", { L(P_F1_TYPE, "type", { "lp 12", "lp 24", "bp 12", "bp 24", "hp 12", "hp 24" }), F(P_F1_CUT, "cutoff"), F(P_F1_RES, "reso"),
                        F(P_F1_ENV, "env"), F(P_F1_KEY, "key") } },
        { "FILTER 2", { L(P_F2_TYPE, "type", { "lp 12", "lp 24", "bp 12", "bp 24", "hp 12", "hp 24" }), F(P_F2_CUT, "cutoff"), F(P_F2_RES, "reso"),
                        F(P_F2_ENV, "env"), F(P_F2_KEY, "key") } },
        { "ROUTING", { L(P_F_ROUTE, "routing", { "single", "serial", "parallel", "dual" }), F(P_F_BAL, "balance"), F(P_DRIVE, "drive"),
                       F(P_F_LFO2, "lfo 2"), F(P_F_LFO3, "lfo 3"), F(P_F_VEL, "velo") } },
        { "AMP EG", { F(P_E1_A, "A"), F(P_E1_D, "D"), F(P_E1_S, "S"), F(P_E1_R, "R"), F(P_E1_SLOPE, "slope") } },
        { "FILTER EG", { F(P_E2_A, "A"), F(P_E2_D, "D"), F(P_E2_S, "S"), F(P_E2_R, "R"), F(P_E2_SLOPE, "slope") } },
        { "AUX EG", { F(P_E3_A, "A"), F(P_E3_D, "D"), F(P_E3_S, "S"), F(P_E3_R, "R"), F(P_E3_SLOPE, "slope") } },
        { "AMP", { F(P_LEVEL, "level"), F(P_A_VEL, "velo"), F(P_PAN, "pan"), F(P_A_LFO1, "tremolo"), F(P_PAN_LFO2, "autopan") } },
        { "LFO 1", { Sl(P_L1_SHAPE, "shape", P_L1_SYNC, "clock"), F(P_L1_RATE, "rate"), F(P_L1_DELAY, "delay"), L(P_L1_MODE, "mode", { "mono", "poly", "random" }) } },
        { "LFO 2", { Sl(P_L2_SHAPE, "shape", P_L2_SYNC, "clock"), F(P_L2_RATE, "rate"), F(P_L2_DELAY, "delay"), L(P_L2_MODE, "mode", { "mono", "poly", "random" }) } },
        { "LFO 3", { Sl(P_L3_SHAPE, "shape", P_L3_SYNC, "clock"), F(P_L3_RATE, "rate"), L(P_L3_MODE, "mode", { "mono", "poly", "random" }) } },
        { "MOD MATRIX", { Sl(P_M1_SRC, "1 source", P_M1_DST, "1 target"), F(P_M1_AMT, "amt 1"), Sl(P_M2_SRC, "2 source", P_M2_DST, "2 target"), F(P_M2_AMT, "amt 2"),
                          Sl(P_M3_SRC, "3 source", P_M3_DST, "3 target"), F(P_M3_AMT, "amt 3") } },
        { "MOD MATRIX 4-6", { Sl(P_M4_SRC, "4 source", P_M4_DST, "4 target"), F(P_M4_AMT, "amt 4"), Sl(P_M5_SRC, "5 source", P_M5_DST, "5 target"), F(P_M5_AMT, "amt 5"),
                              Sl(P_M6_SRC, "6 source", P_M6_DST, "6 target"), F(P_M6_AMT, "amt 6") } },
        { "ARPEGGIATOR", { L(P_ARP_ON, "arp", OFFON), L(P_ARP_HOLD, "hold", OFFON), Sl(P_ARP_MODE, "mode", P_ARP_RANGE, "range"),
                           Sl(P_ARP_PATTERN, "pattern", P_ARP_DIV, "division"), F(P_ARP_GATE, "gate"), F(P_ARP_TEMPO, "tempo"), L(P_ARP_SYNC, "host", OFFON) } },
        { "EQ", { F(P_EQ_LOWF, "low f"), F(P_EQ_LOW, "low"), F(P_EQ_MIDF, "mid f"), F(P_EQ_MIDQ, "mid q"), F(P_EQ_MID, "mid"),
                  F(P_EQ_MID2F, "mid2 f"), F(P_EQ_MID2Q, "mid2 q"), F(P_EQ_MID2, "mid 2"), F(P_EQ_HIGHF, "high f"), F(P_EQ_HIGH, "high") } },
        { "FORMANT", { F(P_FMT_TUNE, "tune"), F(P_FMT_GAIN, "gain"), F(P_FMT_RATE, "rate"), F(P_FMT_DEPTH, "depth") } },
        { "DISTORTION", { Sl(P_DST_TYPE, "type"), F(P_DST_DRIVE, "drive"), F(P_DST_TONE, "rolloff"), F(P_DST_MIX, "mix"), F(P_DST_LEVEL, "level") } },
        { "PHASER / CHORUS", { F(P_PH_RATE, "ph.rate"), F(P_PH_DEPTH, "ph.depth"), F(P_PH_FB, "ph.fdbk"), F(P_PH_MIX, "ph.mix"), Sl(P_CH_MODE, "chorus"),
                               F(P_CH_RATE, "rate"), F(P_CH_DEPTH, "depth"), F(P_CH_FB, "fdbk"), F(P_CH_MIX, "mix") } },
        { "DELAY / REVERB", { F(P_DL_TIME, "time"), Sl(P_DL_SYNC, "clock", P_DL_PING, "mode"), Sl(P_DL_RTIME, "r time"), L(P_DL_MONO, "mono", OFFON), F(P_DL_FB, "fdbk"), F(P_DL_MIX, "dly mix"),
                              F(P_RV_SIZE, "rv time"), F(P_RV_PRE, "pre"), F(P_RV_DARK, "dark"), F(P_RV_DAMP, "damp"), F(P_RV_MIX, "rv mix") } },
        { "MASTER", { F(P_VOLUME, "volume"), F(P_TUNE, "tune") } },
    };

    /* the sections into rows (each as wide as the window lets it), each row spread to fill its width */
    const float avail = w - 2 * SIDE;
    /* (as many rows as the width needs, the sections spread evenly over them - no row left half empty) */
    float total = 0;
    for (auto &sc : secs) total += sc.width();
    const int nrows = juce::jmax(1, (int)std::ceil(total / (avail * 0.94f)));   /* (a little room in each) */
    const float target = total / (float)nrows;
    std::vector<std::vector<size_t>> rows(1);
    float at = 0;
    for (size_t i = 0; i < secs.size(); i++) {
        float sw = secs[i].width();
        if (!rows.back().empty() && at + sw * 0.5f > target * (float)rows.size() && (int)rows.size() < nrows) rows.emplace_back();
        at += sw;
        rows.back().push_back(i);
    }
    float y = head.getBottom() + 12.0f;
    const float rowH = (h - BOTTOM - y) / (float)rows.size();
    const float fh = juce::jlimit(110.0f, 270.0f, rowH - 100.0f);
    for (auto &row : rows) {
        float rowW = 0;
        for (auto i : row) rowW += secs[i].width();
        float stretch = avail / rowW;
        float x = SIDE;
        for (auto i : row) {
            auto &sc = secs[i];
            float sw = sc.width() * stretch;
            bands.push_back({ { x, y, sw, rowH }, sc.title });
            float cx = x + 7.0f * stretch, cy = y + 50.0f;
            for (auto &c : sc.cols) {
                float cw = c.colW() * stretch;
                int p = c.p;
                if (c.kind == 0) {
                    auto f = std::make_unique<PFader>(shell, [p] { return p; }, c.l);
                    /* two caps went missing over the years: OSC 2's fine and the delay's feedback */
                    f->bare = (sc.title == "OSC 2" && c.l == "detune") || (sc.title == "DELAY / REVERB" && c.l == "pre");
                    f->setBounds((int)std::lround(cx + cw * 0.5f - FW * 0.5f), (int)cy, (int)FW, (int)fh);
                    slots.push_back(f->track().translated((float)f->getX(), (float)f->getY()).expanded(0.0f, 6.0f));
                    labels.push_back({ { cx + cw * 0.5f, cy + fh + 32.0f }, c.l });
                    addAndMakeVisible(*f); ctrls.push_back(std::move(f));
                } else if (c.kind == 1) {
                    auto l = std::make_unique<PLeds>(shell, p, c.l, c.names);
                    l->setBounds((int)(cx + 1), (int)(cy + 28 - PLeds::PAD), (int)(cw - 8), (int)(PLeds::ROW * (float)c.names.size() + 2 * PLeds::PAD));
                    labels.push_back({ { cx + cw * 0.5f, cy + 14.0f }, c.l });
                    addAndMakeVisible(*l); ctrls.push_back(std::move(l));
                } else if (c.kind == 3) {
                    auto sc = std::make_unique<Screen>();
                    auto &P = shell.proc;
                    sc->draw = [&P, p](juce::Graphics &g, juce::Rectangle<float> r) {
                        int wv = juce::jlimit(0, KR_NWAVE - 1, (int)std::lround(P.value(p)));
                        drawWave(g, r, wv, juce::String(kr_wave_name(wv)).toUpperCase());
                    };
                    sc->key = [&P, p] { return juce::String((int)std::lround(P.value(p))); };
                    auto *raw = sc.get();
                    sc->onClick = [this, p, raw] { wavetableMenu(shell, p, *raw); };
                    sc->setMouseCursor(juce::MouseCursor::PointingHandCursor);
                    sc->setBounds((int)std::lround(cx + 8), (int)(cy + 26), (int)std::lround(cw - 16), (int)juce::jmin(136.0f, fh * 0.6f));
                    addAndMakeVisible(*sc); screens.push_back(std::move(sc));
                } else {
                    auto s1 = std::make_unique<PSelect>(shell, [p] { return p; }, c.l);
                    s1->setBounds((int)(cx + 6), (int)(cy + 26), (int)(cw - 14), 44);
                    labels.push_back({ { cx + cw * 0.5f, cy + 14.0f }, c.l });
                    addAndMakeVisible(*s1); ctrls.push_back(std::move(s1));
                    if (c.p2 >= 0) {
                        int p2 = c.p2;
                        auto s2 = std::make_unique<PSelect>(shell, [p2] { return p2; }, c.l2);
                        /* (inside its box: never over the line under it, however low the row) */
                        const float y2 = juce::jmin(118.0f, y + rowH - cy - 44.0f - 14.0f);
                        s2->setBounds((int)(cx + 6), (int)(cy + y2), (int)(cw - 14), 44);
                        labels.push_back({ { cx + cw * 0.5f, cy + y2 - 12.0f }, c.l2 });
                        addAndMakeVisible(*s2); ctrls.push_back(std::move(s2));
                    }
                }
                cx += cw;
            }
            x += sw;
        }
        y += rowH;
    }
    setSize((int)w, (int)h);
}

void Palette::paint(juce::Graphics &g)
{
    float sc = juce::jlimit(1.0f, 2.5f, std::ceil(g.getInternalContext().getPhysicalPixelScaleFactor() * 2.0f) / 2.0f);
    if (!bg.isValid() || bgScale < sc - 0.01f) {
        /* the same blue lacquer with its flake, the lamp where it is over the panel; where hands go to the faders, a
           little polish and a fingerprint or two (never on a cap: the caps are drawn on top) */
        std::vector<juce::Rectangle<float>> wear;
        std::vector<kr_art::Print> prints;
        for (size_t k = 0; k < bands.size(); k += 3) wear.push_back(bands[k].r.reduced(bands[k].r.getWidth() * 0.3f, 60.0f));
        for (size_t k = 1; k < bands.size(); k += 4)
            prints.push_back({ { bands[k].r.getCentreX() + 30.0f, bands[k].r.getBottom() - 30.0f }, 8.5f, 0.3f * (float)k, (juce::uint32)(40 + k) });
        std::vector<kr_art::Zone> zones;
        for (auto &bd : bands) zones.push_back({ bd.r.reduced(3.0f), 9.0f, kr_theme::BOX, 1.12f });
        auto coat = kr_art::paint((int)w, (int)h, sc, C_COAT, 0x7B3u, kr_art::LAMP, wear, prints, nullptr, 0.45f, 0.0f, {}, &zones);
        bg = swtd::picture(juce::Image::RGB, (int)std::lround(w * sc), (int)std::lround(h * sc), false);
        juce::Graphics b(bg);
        b.addTransform(juce::AffineTransform::scale(sc));
        b.fillAll(Colour(0xff0a0a0b));
        juce::Path unit;
        unit.addRoundedRectangle(EAR, 0.0f, w - 2.0f * EAR, h - 4.0f, 4.0f);
        {
            juce::Graphics::ScopedSaveState ss(b);
            b.reduceClipRegion(unit);
            b.drawImage(coat, { 0, 0, w, h });
        }
        b.setColour(Colour(0x55fff0e6)); b.drawLine(EAR + 8, 1.6f, w - EAR - 8, 1.6f, 1.2f);
        b.setColour(Colour(0x90000000)); b.strokePath(unit, juce::PathStrokeType(1.6f));
        /* the walnut cheeks, a breath of snow at the bottom */
        /* (the panel's own cheeks) */
        const float cheek = 60.0f, dens = sc * EAR / cheek;
        b.drawImage(kr_plates::cut(false, { 0, 0, cheek, kr_layout::H }, dens), juce::Rectangle<float>(0, 0, EAR, h), juce::RectanglePlacement::stretchToFit);
        b.drawImage(kr_plates::cut(false, { kr_layout::W - cheek, 0, cheek, kr_layout::H }, dens), juce::Rectangle<float>(w - EAR, 0, EAR, h), juce::RectanglePlacement::stretchToFit);
        if (kr_theme::xmas) kr_art::snow(b, { w * 0.5f, h - 26, w * 0.4f, 22 }, 0x5A0u, 1);
        /* years of use: the lacquer chipped at a few frame corners, a scratch here and there where a cap was pushed past */
        juce::Random rnd(0x5EEDu);
        for (size_t k = 0; k < bands.size(); k++) {
            if (k % 4 == 2) kr_art::scratch(b, { bands[k].r.getX() + bands[k].r.getWidth() * (0.25f + 0.5f * rnd.nextFloat()), bands[k].r.getBottom() - 40.0f },
                                             -0.2f + 0.4f * rnd.nextFloat(), 18.0f + 30.0f * rnd.nextFloat(), 0.15f, 0.35f, (juce::uint32)(0x5C0u + k));
        }
        /* the sections: printed white lines, their names */
        for (auto &bd : bands) {
            auto r = bd.r.reduced(3.0f);
            b.setColour(kr_theme::BOX_EDGE); b.drawRoundedRectangle(r.reduced(0.6f), 9.0f, 0.8f);
            auto f = Fonts::get().heading(26.0f).withExtraKerningFactor(0.06f);
            b.setFont(f);
            b.setColour(kr_theme::TITLE); b.drawSingleLineText(bd.title, (int)(r.getX() + 18), (int)(r.getY() + 36));
        }
        /* the head: the name left, the LCD's bezel, PANEL's name */
        {
            auto r = head;
            auto hf = Fonts::get().heading(58.0f).withExtraKerningFactor(0.04f);
            b.setFont(hf);
            b.setColour(Colour(0x50000000)); b.drawSingleLineText("KIRRE", (int)(r.getX() + 14.6f), (int)(r.getCentreY() + 14.8f));
            b.setColour(kr_theme::BRAND); b.drawSingleLineText("KIRRE", (int)(r.getX() + 14), (int)(r.getCentreY() + 14));
            auto pf = Fonts::get().print(19.0f);
            b.setFont(pf);
            b.setColour(C_INK.withAlpha(0.85f));
            b.drawSingleLineText("FADER PAGE", (int)(r.getX() + 17), (int)(r.getCentreY() + 42));   /* (under the name) */
            auto vb = vfd.getBounds().toFloat();
            kr_art::recess(b, vb.expanded(13.0f, 12.0f), 6.0f, 5.0f);
            b.setColour(Colour(0xff06080b)); b.fillRoundedRectangle(vb.expanded(9.0f, 8.0f), 4.0f);
            auto c = back.getBounds().toFloat().getCentre();
            float tw = juce::GlyphArrangement::getStringWidth(pf, back.name);
            b.setColour(C_INK); b.drawSingleLineText(back.name, (int)std::lround(c.x - tw * 0.5f), (int)std::lround(c.y + Button::KEY_DY + Button::KH * 0.5f + 30.0f));
        }
        /* each fader's slot: cut into the lacquer, its scale printed beside it, rubbed thin where the thumbs go */
        for (size_t k = 0; k < slots.size(); k++) {
            auto s = slots[k];
            kr_art::recess(b, s.expanded(2.5f, 1.5f), 3.0f, 3.0f);
            kr_art::sliderSlot(b, s);
            const float worn = 0.55f + 0.45f * rnd.nextFloat();
            for (int q = 0; q <= 10; q++) {
                float yy = s.getY() + 6.0f + (s.getHeight() - 12.0f) * (float)q / 10.0f;
                float len = (q % 5 == 0) ? 10.0f : 6.0f;
                float a = (q >= 3 && q <= 7) ? worn * (0.75f + 0.25f * rnd.nextFloat()) : 0.9f + 0.1f * rnd.nextFloat();
                b.setColour(Colour(0x30000000).withMultipliedAlpha(a)); b.drawLine(s.getX() - 6.0f - len + 0.4f, yy + 0.6f, s.getX() - 6.0f + 0.4f, yy + 0.6f, 1.4f);
                b.setColour(C_INK.withAlpha(a * 0.9f)); b.drawLine(s.getX() - 6.0f - len, yy, s.getX() - 6.0f, yy, (q % 5 == 0) ? 1.8f : 1.2f);
            }
            if (k % 5 == 3) {
                float yy = s.getY() + s.getHeight() * (0.3f + 0.4f * rnd.nextFloat());
                b.setColour(Colour(0x16ffffff)); b.drawLine(s.getRight() + 5.0f, yy, s.getRight() + 13.0f, yy + 2.0f, 0.8f);
                b.setColour(Colour(0x12000000)); b.drawLine(s.getRight() + 5.0f, yy + 0.8f, s.getRight() + 13.0f, yy + 2.8f, 0.6f);
            }
            b.setColour(Colour(0x24301e08));
            b.fillEllipse(s.getCentreX() - 4.0f, s.getBottom() - 6.0f, 8.0f, 5.0f);
            (void)k;
        }
        /* the print */
        auto f = Fonts::get().print(18.0f);
        b.setFont(f);
        for (auto &l : labels) {
            float tw = juce::GlyphArrangement::getStringWidth(f, l.s);
            b.setColour(Colour(0x40000000)); b.drawSingleLineText(l.s, (int)std::lround(l.at.x - tw * 0.5f + 0.6f), (int)std::lround(l.at.y + 0.8f));
            b.setColour(C_INK); b.drawSingleLineText(l.s, (int)std::lround(l.at.x - tw * 0.5f), (int)std::lround(l.at.y));
        }
        bgScale = sc;
    }
    g.drawImage(bg, { 0, 0, w, h });
}

void Palette::paintOverChildren(juce::Graphics &g) { kr_art::roomLight(g, { 0, 0, w, h }, kr_art::LAMP); }

void Palette::tick()
{
    vfd.refresh();
    back.refresh();
    for (auto &c : ctrls) if (c->changed()) c->repaint();
    for (auto &sc : screens) sc->refresh();
}
