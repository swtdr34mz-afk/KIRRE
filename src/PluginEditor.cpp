/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (KIRRE) */
/* What the panel's parts do: the fonts, the controls (knobs, the VALUE dial, keys, LED lists), the LCD and what it
 * shows, the patches (the list, stepping, WRITE, COMPARE), the window (its size kept). */
#include "PluginEditor.h"
#include "SwtdGesture.h"
#include "SwtdMidiLearn.h"
#include "SwtdPresets.h"
#include "BinaryData.h"
#include "Art.h"
#include "Theme.h"
#include "PatchFolderIO.h"
#include <cmath>

using namespace kr_ui;
using juce::Colour;

namespace {
constexpr float PI = 3.14159265f;
/* the VFD's font: 5 x 7 dots, ASCII 32 .. 126, a column a byte, the top dot the lowest bit */
const uint8_t F57[95][5] = {
    { 0x00, 0x00, 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x5F, 0x00, 0x00 }, { 0x00, 0x07, 0x00, 0x07, 0x00 }, { 0x14, 0x7F, 0x14, 0x7F, 0x14 },
    { 0x24, 0x2A, 0x7F, 0x2A, 0x12 }, { 0x23, 0x13, 0x08, 0x64, 0x62 }, { 0x36, 0x49, 0x56, 0x20, 0x50 }, { 0x00, 0x08, 0x07, 0x03, 0x00 },
    { 0x00, 0x1C, 0x22, 0x41, 0x00 }, { 0x00, 0x41, 0x22, 0x1C, 0x00 }, { 0x2A, 0x1C, 0x7F, 0x1C, 0x2A }, { 0x08, 0x08, 0x3E, 0x08, 0x08 },
    { 0x00, 0x80, 0x70, 0x30, 0x00 }, { 0x08, 0x08, 0x08, 0x08, 0x08 }, { 0x00, 0x00, 0x60, 0x60, 0x00 }, { 0x20, 0x10, 0x08, 0x04, 0x02 },
    { 0x3E, 0x51, 0x49, 0x45, 0x3E }, { 0x00, 0x42, 0x7F, 0x40, 0x00 }, { 0x72, 0x49, 0x49, 0x49, 0x46 }, { 0x21, 0x41, 0x49, 0x4D, 0x33 },
    { 0x18, 0x14, 0x12, 0x7F, 0x10 }, { 0x27, 0x45, 0x45, 0x45, 0x39 }, { 0x3C, 0x4A, 0x49, 0x49, 0x31 }, { 0x41, 0x21, 0x11, 0x09, 0x07 },
    { 0x36, 0x49, 0x49, 0x49, 0x36 }, { 0x46, 0x49, 0x49, 0x29, 0x1E }, { 0x00, 0x00, 0x14, 0x00, 0x00 }, { 0x00, 0x40, 0x34, 0x00, 0x00 },
    { 0x00, 0x08, 0x14, 0x22, 0x41 }, { 0x14, 0x14, 0x14, 0x14, 0x14 }, { 0x00, 0x41, 0x22, 0x14, 0x08 }, { 0x02, 0x01, 0x59, 0x09, 0x06 },
    { 0x3E, 0x41, 0x5D, 0x59, 0x4E }, { 0x7C, 0x12, 0x11, 0x12, 0x7C }, { 0x7F, 0x49, 0x49, 0x49, 0x36 }, { 0x3E, 0x41, 0x41, 0x41, 0x22 },
    { 0x7F, 0x41, 0x41, 0x41, 0x3E }, { 0x7F, 0x49, 0x49, 0x49, 0x41 }, { 0x7F, 0x09, 0x09, 0x09, 0x01 }, { 0x3E, 0x41, 0x41, 0x51, 0x73 },
    { 0x7F, 0x08, 0x08, 0x08, 0x7F }, { 0x00, 0x41, 0x7F, 0x41, 0x00 }, { 0x20, 0x40, 0x41, 0x3F, 0x01 }, { 0x7F, 0x08, 0x14, 0x22, 0x41 },
    { 0x7F, 0x40, 0x40, 0x40, 0x40 }, { 0x7F, 0x02, 0x1C, 0x02, 0x7F }, { 0x7F, 0x04, 0x08, 0x10, 0x7F }, { 0x3E, 0x41, 0x41, 0x41, 0x3E },
    { 0x7F, 0x09, 0x09, 0x09, 0x06 }, { 0x3E, 0x41, 0x51, 0x21, 0x5E }, { 0x7F, 0x09, 0x19, 0x29, 0x46 }, { 0x26, 0x49, 0x49, 0x49, 0x32 },
    { 0x03, 0x01, 0x7F, 0x01, 0x03 }, { 0x3F, 0x40, 0x40, 0x40, 0x3F }, { 0x1F, 0x20, 0x40, 0x20, 0x1F }, { 0x3F, 0x40, 0x38, 0x40, 0x3F },
    { 0x63, 0x14, 0x08, 0x14, 0x63 }, { 0x03, 0x04, 0x78, 0x04, 0x03 }, { 0x61, 0x59, 0x49, 0x4D, 0x43 }, { 0x00, 0x7F, 0x41, 0x41, 0x41 },
    { 0x02, 0x04, 0x08, 0x10, 0x20 }, { 0x00, 0x41, 0x41, 0x41, 0x7F }, { 0x04, 0x02, 0x01, 0x02, 0x04 }, { 0x40, 0x40, 0x40, 0x40, 0x40 },
    { 0x00, 0x03, 0x07, 0x08, 0x00 }, { 0x20, 0x54, 0x54, 0x78, 0x40 }, { 0x7F, 0x28, 0x44, 0x44, 0x38 }, { 0x38, 0x44, 0x44, 0x44, 0x28 },
    { 0x38, 0x44, 0x44, 0x28, 0x7F }, { 0x38, 0x54, 0x54, 0x54, 0x18 }, { 0x00, 0x08, 0x7E, 0x09, 0x02 }, { 0x18, 0xA4, 0xA4, 0x9C, 0x78 },
    { 0x7F, 0x08, 0x04, 0x04, 0x78 }, { 0x00, 0x44, 0x7D, 0x40, 0x00 }, { 0x20, 0x40, 0x40, 0x3D, 0x00 }, { 0x7F, 0x10, 0x28, 0x44, 0x00 },
    { 0x00, 0x41, 0x7F, 0x40, 0x00 }, { 0x7C, 0x04, 0x78, 0x04, 0x78 }, { 0x7C, 0x08, 0x04, 0x04, 0x78 }, { 0x38, 0x44, 0x44, 0x44, 0x38 },
    { 0xFC, 0x18, 0x24, 0x24, 0x18 }, { 0x18, 0x24, 0x24, 0x18, 0xFC }, { 0x7C, 0x08, 0x04, 0x04, 0x08 }, { 0x48, 0x54, 0x54, 0x54, 0x24 },
    { 0x04, 0x04, 0x3F, 0x44, 0x24 }, { 0x3C, 0x40, 0x40, 0x20, 0x7C }, { 0x1C, 0x20, 0x40, 0x20, 0x1C }, { 0x3C, 0x40, 0x30, 0x40, 0x3C },
    { 0x44, 0x28, 0x10, 0x28, 0x44 }, { 0x4C, 0x90, 0x90, 0x90, 0x7C }, { 0x44, 0x64, 0x54, 0x4C, 0x44 }, { 0x00, 0x08, 0x36, 0x41, 0x00 },
    { 0x00, 0x00, 0x77, 0x00, 0x00 }, { 0x00, 0x41, 0x36, 0x08, 0x00 }, { 0x02, 0x01, 0x02, 0x04, 0x02 },
};
float physScale(juce::Graphics &g) { return juce::jlimit(1.0f, 3.0f, std::ceil(g.getInternalContext().getPhysicalPixelScaleFactor() * 2.0f) / 2.0f); }
} // namespace

/* ------------------------------------------------------------------------------------ fonts --- */
static Fonts *fonts = nullptr;
Fonts &Fonts::get()
{
    if (fonts == nullptr) {
        fonts = new Fonts();
        fonts->label = juce::Typeface::createSystemTypefaceFor(BinaryData::PoppinsMedium_ttf, BinaryData::PoppinsMedium_ttfSize);
        fonts->title = juce::Typeface::createSystemTypefaceFor(BinaryData::PoppinsBold_ttf, BinaryData::PoppinsBold_ttfSize);
        fonts->ui = juce::Typeface::createSystemTypefaceFor(BinaryData::BarlowCondensedSemiBold_ttf, BinaryData::BarlowCondensedSemiBold_ttfSize);
        fonts->mono = juce::Typeface::createSystemTypefaceFor(BinaryData::AnonymousProBold_ttf, BinaryData::AnonymousProBold_ttfSize);
    }
    return *fonts;
}
void Fonts::release() { delete fonts; fonts = nullptr; }
UiResources::~UiResources() { Fonts::release(); kr_art::releaseCaches(); releasePanelImages(); }
/* (large, clear print from the start - the Prophet-5 plugin's readability as the measure) */
juce::Font Fonts::print(float h) const { return juce::Font(juce::FontOptions(label).withHeight(h * 1.15f)).withExtraKerningFactor(0.02f); }
juce::Font Fonts::heading(float h) const { return juce::Font(juce::FontOptions(title).withHeight(h)).withExtraKerningFactor(0.04f); }
juce::Font Fonts::text(float h) const { return juce::Font(juce::FontOptions(ui).withHeight(h)).withExtraKerningFactor(0.03f); }

/* ---------------------------------------------------------------------------------- control --- */
Control::Control(Shell &s, std::function<int()> t, juce::String l) : label(std::move(l)), target(std::move(t)), shell(s) {}

float Control::value() const { int i = index(); return i >= 0 ? shell.proc.value(i) : 0.5f; }
float Control::norm() const
{
    int i = index();
    if (i < 0) return 0.5f;
    float m = kr_param_max(i);
    return m > 0 ? value() / m : 0.0f;
}
void Control::setValue(float v)
{
    int i = index();
    if (i < 0) return;
    shell.proc.setValue(i, v);
    shell.touched(i);
}
void Control::setNorm(float f)
{
    int i = index();
    if (i < 0) return;
    f = juce::jlimit(0.0f, 1.0f, f);
    float m = kr_param_max(i);
    auto k = kr_param_info(i)->kind;
    setValue(k == PK_CHOICE || k == PK_SWITCH ? std::round(f * m) : f * m);
}
bool Control::hostMenu(const juce::MouseEvent &e)
{
    menuClick = e.mods.isPopupMenu();
    if (!menuClick) return false;
    shell.showHostMenu(index());
    return true;
}
void Control::begin() { int i = index(); if (i >= 0) { swtd::gestureBegin(shell.proc.param(i)); shell.touched(i); } }
void Control::end() { int i = index(); if (i >= 0) swtd::gestureEnd(shell.proc.param(i)); }
bool Control::changed()
{
    float v = value();
    int i = index();
    if (v == drawn && i == drawnIndex) return false;
    drawn = v; drawnIndex = i;
    return true;
}
void Control::resetToDefault()
{
    int i = index();
    if (i < 0) return;
    auto *p = shell.proc.param(i);
    begin();
    setValue(p->convertFrom0to1(p->getDefaultValue()));
    end();
}

/* ------------------------------------------------------------------------------------- knob --- */
Knob::Knob(Shell &s, std::function<int()> t, juce::String l, float d)
    : Control(s, std::move(t), std::move(l)), diameter(d), seed((juce::uint32)label.hashCode() * 2654435761u) {}

void Knob::paint(juce::Graphics &g)
{
    float sc = physScale(g);
    const bool off = index() < 0;
    if (dynLabel) {
        /* (a shared knob: its name over it, printed as the panel's print is) */
        auto f = Fonts::get().print(21.0f);
        g.setFont(f);
        auto r = juce::Rectangle<float>(0, 0, (float)getWidth(), LABEL_H);
        g.setColour(juce::Colour(0x50000000)); g.drawText(shownLabel, r.translated(0.6f, 0.8f), juce::Justification::centredBottom, false);
        g.setColour(kr_theme::PRINT.withAlpha(off ? 0.4f : 1.0f)); g.drawText(shownLabel, r, juce::Justification::centredBottom, false);
    }
    auto img = kr_art::krKnob(diameter, seed, sc, black, wear);
    float size = diameter + 30.0f;
    auto cc = knobCentre();
    if (off) g.beginTransparencyLayer(0.45f);
    g.setOpacity(1.0f);   /* (an image takes the last colour's alpha: the part must not be see-through) */
    g.drawImage(img, juce::Rectangle<float>(cc.x - size * 0.5f, cc.y - size * 0.5f, size, size));
    /* the pointer, as on the Kyra: a black line printed on the top from the rim inwards, and on down the wall where it
       turns toward the eye (white on the black knobs) */
    if (!off) {
        float R = diameter * 0.5f;
        float a = (-0.75f + 1.5f * norm()) * PI;
        float sx = std::sin(a), syy = -std::cos(a);
        const float w = juce::jmax(2.0f, diameter * 0.032f);
        /* (the line on the busy ones rubbed thin by ten years of fingers, worn through in places) */
        Colour ink = black ? Colour(0xffe9e6df).withAlpha(0.95f - 0.3f * wear) : Colour(0xff121314).withAlpha(0.93f - 0.3f * wear);
        g.setColour(ink);
        g.drawLine(cc.x + sx * R * 0.5f, cc.y + syy * R * 0.5f, cc.x + sx * R * 0.96f, cc.y + syy * R * 0.96f, w);
        if (wear > 0.5f) {
            /* (rubbed thinnest at the rim, where the finger slides over it) */
            g.setColour((black ? Colour(0xff151618) : Colour(0xffc4c6c8)).withAlpha(0.35f * (wear - 0.5f) * 2.0f));
            g.drawLine(cc.x + sx * R * 0.8f, cc.y + syy * R * 0.8f, cc.x + sx * R * 0.96f, cc.y + syy * R * 0.96f, w * 0.6f);
        }
        if (syy > 0.15f) {
            /* (on the wall: straight down from the rim, as far as the wall shows there) */
            float px = cc.x + sx * R * 0.985f, py = cc.y + syy * R * 0.985f;
            float wall = diameter * 0.19f * juce::jlimit(0.0f, 1.0f, (syy - 0.15f) / 0.5f);
            g.setColour(ink.withMultipliedAlpha(0.85f));
            g.drawLine(px, py, px, py + wall, w * 0.9f);
        }
    }
    if (off) g.endTransparencyLayer();
}
bool Knob::labelChanged()
{
    if (!dynLabel) return false;
    auto l = dynLabel();
    if (l == shownLabel) return false;
    shownLabel = l;
    return true;
}
void Knob::mouseDown(const juce::MouseEvent &e)
{
    if (index() < 0) return;
    if (hostMenu(e)) return;
    startV = norm(); begin();
}
void Knob::mouseDrag(const juce::MouseEvent &e)
{
    if (index() < 0 || menuClick) return;
    auto k = kr_param_info(index())->kind;
    float range = e.mods.isShiftDown() ? 1400.0f : (k == PK_CHOICE ? 220.0f : 300.0f);
    setNorm(startV + (float)(e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY()) / range);
}
void Knob::mouseUp(const juce::MouseEvent &) { if (index() >= 0 && !menuClick) end(); menuClick = false; }
void Knob::mouseDoubleClick(const juce::MouseEvent &e) { if (!e.mods.isPopupMenu()) resetToDefault(); }
void Knob::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w)
{
    int i = index();
    if (i < 0 || w.deltaY == 0.0f) return;
    float m = kr_param_max(i);
    auto k = kr_param_info(i)->kind;
    float step = (k == PK_CHOICE || k == PK_SWITCH) ? 1.0f / juce::jmax(1.0f, m) : 1.0f / 127.0f;
    begin(); setNorm(norm() + ((swtd::wheelSteps(this, w) * step)) * ((k != PK_CHOICE && std::abs(w.deltaY) > 0.3f) ? 3.0f : 1.0f)); end();
}

/* ---------------------------------------------------------------------------- the VALUE dial --- */
void DataKnob::paint(juce::Graphics &g)
{
    float sc = physScale(g);
    auto img = kr_art::krKnob(diameter, 0xDA7Au, sc, true, wear);
    float size = diameter + 30.0f;
    float ox = ((float)getWidth() - size) * 0.5f, oy = ((float)getHeight() - size) * 0.5f;
    g.drawImage(img, juce::Rectangle<float>(ox, oy, size, size));
    float c = (float)getWidth() * 0.5f, cy = (float)getHeight() * 0.5f, R = diameter * 0.5f;
    /* (an encoder: a finger dimple in the cap, not a pointer) */
    float dx = std::sin(angle) * R * 0.38f, dy = -std::cos(angle) * R * 0.38f;
    g.setColour(Colour(0xa0000000)); g.fillEllipse(c + dx - 6.0f, cy + dy - 6.0f, 12.0f, 12.0f);
    g.setColour(Colour(0x40ffffff)); g.drawEllipse(c + dx - 6.0f, cy + dy - 5.2f, 12.0f, 12.0f, 0.8f);
}
void DataKnob::step(int d, bool fine)
{
    angle += (float)d * 0.22f;
    repaint();
    shell.valueStep(d, fine);
}
void DataKnob::mouseDown(const juce::MouseEvent &e) { acc = 0; lastY = (float)(e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY()); }
void DataKnob::mouseDrag(const juce::MouseEvent &e)
{
    float y = (float)(e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY());
    acc += y - lastY; lastY = y;
    const float det = e.mods.isShiftDown() ? 30.0f : 10.0f;
    while (acc >= det) { acc -= det; step(1, e.mods.isShiftDown()); }
    while (acc <= -det) { acc += det; step(-1, e.mods.isShiftDown()); }
}
void DataKnob::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w) { if (w.deltaY != 0) step(swtd::wheelSteps(this, w), false); }

/* ----------------------------------------------------------------------------------- button --- */
void Button::paint(juce::Graphics &g)
{
    auto c = getLocalBounds().toFloat().getCentre();
    /* (what is drawn: the state refresh() last saw, never a newer one - a paint for a neighbour's corner used to
       note the LED as off while its middle stayed lit on screen, and it stayed lit) */
    float l = shown < 0.0f ? (lit ? lit() : 0.0f) : shown;
    kr_art::krKey(g, { c.x - KW * 0.5f, c.y + KEY_DY - KH * 0.5f, KW, KH }, down, seed, kr_theme::KEY_TOP, kr_theme::KEY_BOTTOM, wear, shownLatch);
    kr_art::led(g, { c.x, c.y + LED_DY }, 5.5f, kr_theme::LED, l);
}
bool Button::refresh()
{
    if (down && !juce::ModifierKeys::currentModifiers.isAnyMouseButtonDown()) {   /* (a release that went elsewhere: never stuck down) */
        down = false;
        repaint();
    }
    float l = lit ? lit() : 0.0f;
    bool la = latched && latched();
    if (std::abs(l - shown) < 0.01f && la == shownLatch) return false;
    shown = l; shownLatch = la;
    repaint();   /* (the whole key: LED and glow) */
    return true;
}
void Button::mouseDown(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu()) {
        if (param) if (auto *sh = findParentComponentOfClass<Shell>()) sh->showHostMenu(param());
        return;
    }
    down = true; repaint();
    if (onPress) onPress();
}
void Button::mouseUp(const juce::MouseEvent &) { down = false; repaint(); }

/* ---------------------------------------------------------------------------------- LED list --- */
void LedList::paint(juce::Graphics &g)
{
    int sel = (int)std::lround(value());
    auto f = Fonts::get().print(20.5f);
    g.setFont(f);
    for (int i = 0; i < names.size(); i++) {
        float y = PAD + rowH * 0.5f + rowH * (float)i;
        /* (the LED well inside: its glow is never cut off at the list's edge) */
        kr_art::led(g, { 18.0f, y }, 5.0f, kr_theme::LED, i == sel ? 1.0f : 0.0f);
        auto r = juce::Rectangle<float>(34.0f, y - rowH * 0.5f, (float)getWidth() - 34.0f, rowH);
        g.setColour(Colour(0x30000000)); g.drawText(names[i], r.translated(0.6f, 0.8f), juce::Justification::centredLeft, false);
        g.setColour(kr_theme::PRINT.withAlpha(i == sel ? 1.0f : 0.82f)); g.drawText(names[i], r, juce::Justification::centredLeft, false);
    }
}
void LedList::mouseDown(const juce::MouseEvent &e)
{
    if (hostMenu(e)) return;
    int i = juce::jlimit(0, names.size() - 1, (int)((e.position.y - PAD) / rowH));
    begin(); setValue((float)i); end();
    repaint();
}

/* ---------------------------------------------------------------------------------- screens --- */
void Screen::paint(juce::Graphics &g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour(kr_theme::VFD_BG); g.fillRect(r);
    /* (the OLED's pixel grid, faintly) */
    g.setColour(Colour(0x05ffffff));
    for (float y = r.getY() + 2.0f; y < r.getBottom(); y += 3.0f) g.drawLine(r.getX(), y, r.getRight(), y, 0.5f);
    if (draw) draw(g, r);
    kr_art::vfdGlass(g, r);
}
bool Screen::refresh()
{
    auto k = key ? key() : juce::String();
    if (k == shownKey) return false;
    shownKey = k;
    repaint();
    return true;
}

/* -------------------------------------------------------------------------------------- LCD --- */
static juce::String fit(juce::String a, juce::String b)
{
    /* a left, b right, twenty characters */
    a = a.substring(0, Vfd::COLS);
    int room = Vfd::COLS - a.length();
    if (b.length() >= room) b = b.substring(0, juce::jmax(0, room - 1));
    return a + juce::String::repeatedString(" ", juce::jmax(0, room - b.length())) + b;
}

bool Vfd::refresh()
{
    auto &sh = shell;
    auto &P = sh.proc;
    juce::uint32 now = juce::Time::getMillisecondCounter();
    juce::String a, b;
    if (sh.message.isNotEmpty() && now - sh.messageAt < 1900) { a = sh.message; b = sh.message2; }
    else if (sh.lastTouched >= 0 && now - sh.touchedAt < 2600) {
        int p = sh.lastTouched;
        a = fit(kr_param_info(p)->display, "");
        b = fit(sh.context(p), krValueText(p, P.value(p)));
    } else {
        int prog = P.currentPatch();
        juce::String name = P.patchName(prog).substring(0, 16);
        if (P.edited()) name += "*";
        a = fit(sh.programNumber(prog), name);
        juce::String cat = prog < KR_NPRESETS ? juce::String(KR_PRESETS[prog].category) : "USER";
        juce::String right = P.comparing ? "COMPARE" : P.arpStep.load() >= 0 ? "ARP " + juce::String(P.arpStep.load() + 1) : juce::String();
        b = fit(cat, right);
    }
    lines[0] = a.paddedRight(' ', COLS).substring(0, COLS);
    lines[1] = b.paddedRight(' ', COLS).substring(0, COLS);
    if (lines[0] == shownLines[0] && lines[1] == shownLines[1]) return false;
    shownLines[0] = lines[0]; shownLines[1] = lines[1];
    repaint();
    return true;
}

void Vfd::paint(juce::Graphics &g)
{
    auto r = getLocalBounds().toFloat();
    /* behind the smoked glass: dark; the dots glow */
    g.setColour(kr_theme::VFD_BG); g.fillRect(r);
    const float padX = r.getWidth() * 0.035f, padY = r.getHeight() * 0.13f;
    const float cw = (r.getWidth() - 2 * padX) / (float)COLS;          /* a character: 5 dots and a gap */
    const float dw = cw / 6.0f, lh = (r.getHeight() - 2 * padY) / 2.0f, dh = lh / 9.0f;
    for (int row = 0; row < 2; row++)
        for (int col = 0; col < COLS; col++) {
            juce::juce_wchar ch = col < shownLines[row].length() ? shownLines[row][col] : (juce::juce_wchar)' ';
            if (ch < 32 || ch > 126) ch = '?';
            const uint8_t *bits = F57[ch - 32];
            float x0 = r.getX() + padX + (float)col * cw, y0 = r.getY() + padY + (float)row * lh + dh * 0.5f;
            for (int cx = 0; cx < 5; cx++)
                for (int cy = 0; cy < 8; cy++) {
                    bool lit = (bits[cx] >> cy) & 1;
                    float x = x0 + (float)cx * dw, y = y0 + (float)cy * dh;
                    if (!lit) { if (cy < 7) { g.setColour(kr_theme::VFD_OFF); g.fillRect(x + dw * 0.15f, y + dh * 0.15f, dw * 0.7f, dh * 0.7f); } continue; }
                    g.setColour(kr_theme::VFD_GLOW); g.fillEllipse(x - dw * 0.35f, y - dh * 0.35f, dw * 1.7f, dh * 1.7f);
                    g.setColour(kr_theme::VFD_ON); g.fillRoundedRectangle(x + dw * 0.1f, y + dh * 0.1f, dw * 0.8f, dh * 0.8f, dw * 0.2f);
                }
        }
    kr_art::vfdGlass(g, r);
    kr_art::glassScratch(g, { r.getX() + r.getWidth() * 0.12f, r.getBottom() - 5 }, { r.getX() + r.getWidth() * 0.27f, r.getY() + 9 }, 0.4f, 0x5A11u);
}

void Vfd::mouseDown(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu()) return;
    shell.choosePatch(this);
}
void Vfd::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w)
{
    if (w.deltaY == 0) return;
    shell.stepPatch((-swtd::wheelSteps(this, w)));
}

/* ------------------------------------------------------------------------------------ shell --- */
Shell::Shell(KrProcessor &p)
    : proc(p), palette(*this), panel(*this),
      zoom(*this, panel, PanelView::W, PanelView::H, kr_theme::TITLE, kr_theme::TITLE, &panel.sharp)
{
    addChildComponent(palette);
    addAndMakeVisible(panel);
    addAndMakeVisible(kofi);
    palette.layout(panel.width(), panel.height());
    palette.setVisible(paletteOpen());
    panel.setVisible(!paletteOpen());
    zoom.setPanelSize(panel.width(), panel.height());
    zoom.setSections(panel.zoomSections());
    setSize(layoutW(), layoutH());
    zoom.resized();
    startTimerHz(30);
}

void Shell::setPalette(bool open)
{
    zoom.zoomTo(-1);
    proc.uiPalette.store(open ? 1 : 0);
    palette.setVisible(open);
    panel.setVisible(!open);
    kofi.setVisible(!open);
    resized();
    if (onLayout) onLayout();
}

void Shell::resized()
{
    panel.setBounds(0, 0, (int)panel.width(), (int)panel.height());
    palette.setBounds(0, 0, (int)panel.width(), (int)panel.height());
    /* Ko-fi: left of the plaque (116 wide + its 3 px recess), 12 apart, same centre height */
    kofi.setBounds(juce::Rectangle<int>(22, 22).withCentre(juce::Point<int>((int)panel.plaquePos().x - 84, (int)panel.plaquePos().y)));
    kofi.setVisible(!paletteOpen());
    zoom.resized();
}
Shell::~Shell() { stopTimer(); }

void Shell::touched(int i)
{
    lastTouched = i; touchedAt = juce::Time::getMillisecondCounter();
    message.clear();
}

/* the shared knobs: what they set, with the select keys as they are */
int Shell::subP(int k) const { return (subSel ? P_S2_SHAPE : P_S1_SHAPE) + k; }
int Shell::filterP(int k) const { return (fSel ? P_F2_TYPE : P_F1_TYPE) + k; }
int Shell::egP(int k) const { return P_E1_A + 5 * egSel + k; }
int Shell::lfoP(int k) const
{
    static const int L[3][5] = { { P_L1_SHAPE, P_L1_RATE, P_L1_SYNC, P_L1_MODE, P_L1_DELAY },
                                 { P_L2_SHAPE, P_L2_RATE, P_L2_SYNC, P_L2_MODE, P_L2_DELAY },
                                 { P_L3_SHAPE, P_L3_RATE, P_L3_SYNC, P_L3_MODE, -1 } };
    return L[juce::jlimit(0, 2, lfoSel)][juce::jlimit(0, 4, k)];
}
int Shell::slotP(int k) const { return P_M1_SRC + 3 * slotSel + k; }
namespace {
const int FXP[8][5] = { { P_EQ_LOWF, P_EQ_LOW, P_EQ_MIDF, P_EQ_MIDQ, P_EQ_MID },
                        { P_EQ_MID2F, P_EQ_MID2Q, P_EQ_MID2, P_EQ_HIGHF, P_EQ_HIGH },
                        { P_FMT_TUNE, P_FMT_GAIN, P_FMT_RATE, P_FMT_DEPTH, -1 },
                        { P_DST_TYPE, P_DST_DRIVE, P_DST_TONE, P_DST_MIX, P_DST_LEVEL },
                        { P_PH_RATE, P_PH_DEPTH, P_PH_FB, P_PH_MIX, -1 },
                        { P_CH_MODE, P_CH_RATE, P_CH_DEPTH, P_CH_FB, P_CH_MIX },
                        { P_DL_TIME, P_DL_SYNC, P_DL_FB, P_DL_PING, P_DL_MIX },
                        { P_RV_SIZE, P_RV_PRE, P_RV_DARK, P_RV_DAMP, P_RV_MIX } };
const char *const FXL[8][5] = { { "low freq", "low", "freq 1", "Q 1", "mid 1" },
                                { "freq 2", "Q 2", "mid 2", "high freq", "high" },
                                { "tune", "gain", "lfo rate", "lfo depth", "" },
                                { "type", "drive", "rolloff", "mix", "level" },
                                { "rate", "depth", "feedback", "mix", "" },
                                { "mode", "rate", "depth", "feedback", "mix" },
                                { "time", "clock", "feedback", "mode", "mix" },
                                { "time", "pre-delay", "darkness", "damping", "mix" } };
}
int Shell::fxP(int k) const { return FXP[juce::jlimit(0, 7, fxSel)][juce::jlimit(0, 4, k)]; }
juce::String Shell::fxLabel(int k) const { return FXL[juce::jlimit(0, 7, fxSel)][juce::jlimit(0, 4, k)]; }
bool Shell::fxInUse(int fx) const
{
    switch (fx) {
    case 0: return kr_u127(proc.value(P_EQ_LOW)) != 64 || kr_u127(proc.value(P_EQ_MID)) != 64;
    case 1: return kr_u127(proc.value(P_EQ_MID2)) != 64 || kr_u127(proc.value(P_EQ_HIGH)) != 64;
    case 2: return proc.value(P_FMT_GAIN) > 0.001f;
    case 3: return proc.value(P_DST_MIX) > 0.001f;
    case 4: return proc.value(P_PH_MIX) > 0.001f;
    case 5: return proc.value(P_CH_MIX) > 0.001f;
    case 6: return proc.value(P_DL_MIX) > 0.001f;
    default: return proc.value(P_RV_MIX) > 0.001f;
    }
}

/* the second line: where the parameter belongs (and when it is not what sets the sound now, why) */
juce::String Shell::context(int i) const
{
    auto on = [this](int p) { return proc.value(p) > 0.5f; };
    if (i == P_ARP_TEMPO && on(P_ARP_SYNC) && proc.hostBpm > 0) return "host " + juce::String((int)std::lround(proc.hostBpm));
    if (i == P_DL_TIME && proc.value(P_DL_SYNC) > 0.5f) return "synced";
    if ((i == P_L1_RATE && proc.value(P_L1_SYNC) > 0.5f) || (i == P_L2_RATE && proc.value(P_L2_SYNC) > 0.5f) || (i == P_L3_RATE && proc.value(P_L3_SYNC) > 0.5f)) return "synced";
    if ((i == P_HS_INT || i == P_HS_SPREAD || i == P_HS_SUB) && !on(P_MODE)) return "hypersaw off";
    if ((i >= P_F2_TYPE && i <= P_F2_KEY) && (int)std::lround(proc.value(P_F_ROUTE)) == FR_SINGLE) return "routing single";
    if (i <= P_NOISE_HP) return "voice";
    if (i <= P_O1_LFO2) return "osc 1";
    if (i <= P_O2_LFO2) return "osc 2";
    if (i <= P_S1_DETUNE) return "sub 1";
    if (i <= P_S2_DETUNE) return "sub 2";
    if (i <= P_HS_SUB) return "hypersaw";
    if (i <= P_F1_KEY) return "filter 1";
    if (i <= P_F2_KEY) return "filter 2";
    if (i <= P_F_VEL) return "filters";
    if (i <= P_E1_SLOPE) return "amp eg";
    if (i <= P_E2_SLOPE) return "filter eg";
    if (i <= P_E3_SLOPE) return "aux eg";
    if (i <= P_PAN_LFO2) return "amp";
    if (i <= P_L1_DELAY) return "lfo 1";
    if (i <= P_L2_DELAY) return "lfo 2";
    if (i <= P_L3_MODE) return "lfo 3";
    if (i <= P_M6_AMT) return "matrix " + juce::String((i - P_M1_SRC) / 3 + 1);
    if (i <= P_ARP_SYNC) return "arp";
    if (i <= P_EQ_HIGHF) return "eq";
    if (i <= P_FMT_DEPTH) return "formant";
    if (i <= P_DST_LEVEL) return "distortion";
    if (i <= P_PH_MIX) return "phaser";
    if (i <= P_CH_MIX) return "chorus";
    if (i <= P_DL_MONO) return "delay";
    if (i <= P_RV_MIX) return "reverb";
    return "system";
}

void Shell::showHostMenu(int i)
{
    if (i < 0) return;
    swtd::MidiLearn::showMenuFor(*this, proc.param(i));   /* MIDI Learn / Forget MIDI, then the host's menu */
}

juce::String Shell::programNumber(int prog) const
{
    if (prog < KR_NPRESETS) return "P" + juce::String(prog).paddedLeft('0', 2);
    return "U" + juce::String(prog - KR_NPRESETS + 1).paddedLeft('0', 2);
}

void Shell::choosePatch(juce::Component *near)
{
    juce::PopupMenu m;
    juce::StringArray cats;
    for (int i = 0; i < KR_NPRESETS; i++) cats.addIfNotAlreadyThere(KR_PRESETS[i].category);
    int cur = proc.currentPatch();
    for (auto &c : cats) {
        juce::PopupMenu sub;
        for (int i = 0; i < KR_NPRESETS; i++)
            if (c == KR_PRESETS[i].category) sub.addItem(i + 1, programNumber(i) + "  " + KR_PRESETS[i].name, true, i == cur);
        m.addSubMenu(c, sub, true, nullptr, cur < KR_NPRESETS && c == KR_PRESETS[cur].category);
    }
    if (!proc.userPresets.empty()) {
        juce::PopupMenu sub;
        swtd::presets::addGrouped(sub, proc.userCategories, cur - KR_NPRESETS, [&](juce::PopupMenu &t, int i) {
            t.addItem(KR_NPRESETS + i + 1, programNumber(KR_NPRESETS + i) + "  " + proc.userPresets[(size_t)i].name, true, KR_NPRESETS + i == cur);
        });
        m.addSubMenu("USER", sub, true, nullptr, cur >= KR_NPRESETS);
    }
    /* the user's own patches' folder: open it, or take patches into it (files, or a zip of them) */
    m.addSeparator();
    m.addItem(100001, "Open patch folder");
    m.addItem(100002, "Import patches...");
    juce::Component::SafePointer<Shell> self(this);
    {   /* VCM: each voice its own small, fixed character, as on an instrument built from voice cards */
        juce::PopupMenu vm;
        const float vcur = proc.apvts.getRawParameterValue("vcm")->load();
        for (int k = 0; k <= 4; k++)
            vm.addItem(900100 + k, k == 0 ? juce::String("OFF") : juce::String(k * 25) + " %", true, std::abs(vcur - (float)(k * 25)) < 12.5f);
        m.addSubMenu("VCM (each voice its own character)", vm);
    }
    m.setLookAndFeel(&near->getLookAndFeel());   /* (the editor's MenuLook: the menu sits on the desktop, not in the panel) */
    m.showMenuAsync(menuAt(*near), [self](int r) {
        if (self == nullptr || r <= 0) return;
        if (r >= 900100 && r <= 900104) {
            if (auto *vp = self->proc.apvts.getParameter("vcm")) vp->setValueNotifyingHost(vp->convertTo0to1((float)((r - 900100) * 25)));
            return;
        }
        if (r == 100001) { pfio::open(KrProcessor::presetFolder()); return; }
        if (r == 100002) {
            pfio::choose(*self, KrProcessor::presetFolder(), ".kirre", "patch", [self] { if (self) self->proc.loadUserPresets(); });
            return;
        }
        self->proc.loadPatch(r - 1);
        self->lastTouched = -1;
    });
}

void Shell::stepPatch(int d)
{
    int n = proc.numPatches();
    proc.loadPatch(((proc.currentPatch() + d) % n + n) % n);
    lastTouched = -1;
    message.clear();
}

void Shell::startWrite()
{
    if (!nameEntry) {
        nameEntry = std::make_unique<juce::TextEditor>();
        nameEntry->setFont(Fonts::get().text(44.0f));
        nameEntry->setColour(juce::TextEditor::backgroundColourId, Colour(0xf00d141c));
        nameEntry->setColour(juce::TextEditor::outlineColourId, Colour(0xff3a4a5f));
        nameEntry->setColour(juce::TextEditor::focusedOutlineColourId, kr_theme::VFD_ON);
        nameEntry->setColour(juce::TextEditor::textColourId, Colour(0xffeef2f6));
        nameEntry->setInputRestrictions(16);
        nameEntry->setTextToShowWhenEmpty("patch name  (enter: write)", Colour(0xff7d8a9c));
        nameEntry->setJustification(juce::Justification::centredLeft);
        addChildComponent(*nameEntry);
        nameEntry->onReturnKey = [this] {
            auto name = nameEntry->getText();
            nameEntry->setVisible(false);
            int r = proc.savePreset(name);
            say(r >= 0 ? fit("Patch written", "") : fit("Not written", ""), r >= 0 ? fit(name.trim(), programNumber(r)) : juce::String());
        };
        nameEntry->onEscapeKey = [this] { nameEntry->setVisible(false); };
        nameEntry->onFocusLost = [this] { nameEntry->setVisible(false); };
    }
    juce::Component &disp = paletteOpen() ? (juce::Component &)palette.vfd : (juce::Component &)panel.vfd;
    auto b = getLocalArea(&disp, disp.getLocalBounds());
    nameEntry->setBounds(juce::Rectangle<int>(b.getX(), b.getBottom() + 14, juce::jmax(b.getWidth(), 520), 76).constrainedWithin(getLocalBounds()));
    juce::String nm = proc.patchName(proc.currentPatch());
    nameEntry->setText(nm == "Init Patch" ? "" : nm, false);
    nameEntry->setVisible(true);
    nameEntry->toFront(true);
    nameEntry->grabKeyboardFocus();
    nameEntry->selectAll();
}

/* the VALUE dial: the parameter touched last (while the LCD shows it), else the patch */
void Shell::valueStep(int d, bool fine)
{
    juce::uint32 now = juce::Time::getMillisecondCounter();
    int p = lastTouched;
    if (p < 0 || now - touchedAt > 6000) { stepPatch(d); return; }
    auto k = kr_param_info(p)->kind;
    float v = proc.value(p);
    if (k == PK_CHOICE || k == PK_SWITCH) v += (float)d;
    else v += (float)d / 127.0f * (fine ? 0.25f : 1.0f);
    auto *par = proc.param(p);
    swtd::gestureBegin(par);
    proc.setValue(p, v);
    swtd::gestureEnd(par);
    touched(p);
}

void Shell::timerCallback() { if (int p = watch.poll(proc); p >= 0 && p < KR_NPARAM) touched(p); if (palette.isVisible()) palette.tick(); else panel.tick(); }

/* ----------------------------------------------------------------------------------- editor --- */
MenuLook::MenuLook()
{
    setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xff15171a));
    setColour(juce::PopupMenu::textColourId, juce::Colour(0xffe2e6ea));
    setColour(juce::PopupMenu::headerTextColourId, juce::Colour(0xffe8964a));
    setColour(juce::PopupMenu::highlightedBackgroundColourId, juce::Colour(0xff8a4a1c));
    setColour(juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
}
juce::Font MenuLook::getPopupMenuFont() { return kr_ui::Fonts::get().text(17.0f); }

KrEditor::KrEditor(KrProcessor &p) : AudioProcessorEditor(&p), proc(p), shell(p)
{
    setLookAndFeel(&menuLook);
    tips.setFinder([this](juce::Component &c, juce::Point<int>) -> swtd::Found {
        swtd::Found f;
        if (auto *k = dynamic_cast<kr_ui::Control *>(&c)) { int i = k->index(); if (i >= 0 && i < (int)proc.getParameters().size()) f.param = proc.param(i); f.label = k->label; }
        return f;
    });
    addAndMakeVisible(shell);
    setResizable(true, true);
    shell.onLayout = [this] { fitLayout(); };
    fitLayout();
    if (welcome::pending("KIRRE")) {
        welcome::Card::Info wi;
        wi.plugin = "KIRRE";
        wi.title = "KIRRE";
        wi.glow = juce::Colour(0xff2fe3ff);
        for (int i = 1; i < KR_NPRESETS && i <= 3; i++)
            { juce::String n(KR_PRESETS[i].name); wi.signature.add(n.startsWith("SIG ") ? n.substring(4) : n); }
        welcomeCard = std::make_unique<welcome::Card>(wi);
        welcomeCard->onClose = [sp = juce::Component::SafePointer<KrEditor>(this)] {
            if (sp != nullptr)
                sp->welcomeCard.reset();
        };
        addAndMakeVisible(*welcomeCard);
        welcomeCard->setBounds(getLocalBounds());
    }
    swtd::fitToScreen(*this);   /* never larger than the screen it opens on, HiDPI included */
}

/* the window at the scale kept for it (never larger than the screen) */
void KrEditor::fitLayout()
{
    const float W = (float)shell.layoutW(), H = (float)shell.layoutH();
    const bool first = proc.uiScale.load() <= 0.0f;      /* (never set: 100 % and 70 % of the screen at most) */
    float s = first ? 1.0f : juce::jlimit(0.25f, 1.2f, proc.uiScale.load());
    if (auto *d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
        s = juce::jmin(s, (float)d->userArea.getHeight() * (first ? 0.7f : 0.9f) / H, (float)d->userArea.getWidth() * (first ? 0.7f : 0.95f) / W);
    s = juce::jmax(0.25f, s);
    ready = false;
    getConstrainer()->setFixedAspectRatio((double)W / H);
    setResizeLimits((int)(W * 0.25f), (int)(H * 0.25f), (int)(W * 1.2f), (int)(H * 1.2f));
    ready = true;
    setSize((int)std::lround(W * s), (int)std::lround(H * s));
    resized();
}

KrEditor::~KrEditor() { setLookAndFeel(nullptr); KrProcessor::rememberUi(proc.uiScale.load(), proc.uiPalette.load()); }

void KrEditor::resized()
{
    if (welcomeCard != nullptr)
        welcomeCard->setBounds(getLocalBounds());
    float s = (float)getWidth() / (float)shell.layoutW();
    shell.setTransform(juce::AffineTransform::scale(s));
    if (ready) proc.uiScale.store(s);
}
