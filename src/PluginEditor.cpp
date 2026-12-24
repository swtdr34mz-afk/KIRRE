/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (KIRRE) */
/* What the panel's parts do: the fonts, the controls (knobs, their second names, the VALUE dial, keys, LEDs), the screens and what the fader page's LCD
 * shows, the patches (the list, stepping, WRITE, COMPARE), the window (its size kept). */
#include "PluginEditor.h"
#include "SwtdGesture.h"
#include "SwtdMidiLearn.h"
#include "SwtdPresets.h"
#include "BinaryData.h"
#include "Art.h"
#include "Plates.h"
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
        fonts->label = juce::Typeface::createSystemTypefaceFor(BinaryData::BarlowCondensedSemiBold_ttf, BinaryData::BarlowCondensedSemiBold_ttfSize);
        fonts->title = juce::Typeface::createSystemTypefaceFor(BinaryData::BarlowCondensedSemiBold_ttf, BinaryData::BarlowCondensedSemiBold_ttfSize);
        fonts->ui = juce::Typeface::createSystemTypefaceFor(BinaryData::BarlowCondensedSemiBold_ttf, BinaryData::BarlowCondensedSemiBold_ttfSize);
        fonts->mono = juce::Typeface::createSystemTypefaceFor(BinaryData::ShareTechMonoRegular_ttf, BinaryData::ShareTechMonoRegular_ttfSize);
    }
    return *fonts;
}
void Fonts::release() { delete fonts; fonts = nullptr; }
UiResources::~UiResources() { Fonts::release(); kr_art::releaseCaches(); kr_plates::release(); }
PlateHold::~PlateHold() { kr_plates::release(); }
/* (large, clear print from the start - the Prophet-5 plugin's readability as the measure) */
juce::Font Fonts::print(float h) const { return juce::Font(juce::FontOptions(label).withHeight(h * 1.32f)).withExtraKerningFactor(0.02f); }
juce::Font Fonts::heading(float h) const { return juce::Font(juce::FontOptions(title).withHeight(h * 1.15f)).withExtraKerningFactor(0.04f); }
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

/* ----------------------------------------------------------------------- the panel's picture, in parts --- */
void Cut::draw(juce::Graphics &g, juce::Component &c, juce::Rectangle<float> r, bool lit, float feather, float opacity, bool keep)
{
    const float d = g.getInternalContext().getPhysicalPixelScaleFactor();
    if (!im.isValid() || lit != wasLit || (!keep && std::abs(d - made) > 0.001f)) {
        /* (on the panel's own pixels, so that it lies on the picture without being moved between them) */
        const float x0 = std::floor(r.getX() * d) / d, y0 = std::floor(r.getY() * d) / d;
        at = { x0, y0, std::ceil((r.getRight() - x0) * d) / d, std::ceil((r.getBottom() - y0) * d) / d };
        im = kr_plates::cut(lit, at, d, feather);
        made = d; wasLit = lit;
    }
    g.setOpacity(opacity);
    g.drawImage(im, at.translated((float)-c.getX(), (float)-c.getY()), juce::RectanglePlacement::stretchToFit);
}

/* ------------------------------------------------------------------------------------- knob --- */
Knob::Knob(Shell &s, std::function<int()> t, juce::String l, float r, bool blk)
    : Control(s, std::move(t), std::move(l)), radius(r), black(blk) {}

/* the pointer, as on the Kyra: a line printed on the cap's top from the middle's edge to the rim, over it and down the
   side - on the cylinder the picture was rendered from, seen from where its camera stood */
void Knob::paint(juce::Graphics &g)
{
    const float R = radius, H = R * (black ? 0.95f : 1.22f), e = R * 0.045f + 0.5f, w = juce::jmax(1.5f, R * 0.052f);
    const float cx = (float)getWidth() * 0.5f, cy = (float)getHeight() * 0.5f;
    const float a = (-140.0f + 280.0f * norm()) * PI / 180.0f, sx = std::sin(a), sy = -std::cos(a);
    /* (a knob without a job in this row or for this LFO: its line only faint, at its rest) */
    const float ink = index() < 0 ? 0.22f : 1.0f;
    auto at = [&](float r, float side, float z) {
        return juce::Point<float>(cx + sx * r - sy * side, cy + sy * r + sx * side - z * kr_layout::TILT);
    };
    auto quad = [&](float r0, float z0, float r1, float z1, Colour c) {
        juce::Path p;
        p.startNewSubPath(at(r0, -w, z0)); p.lineTo(at(r1, -w, z1)); p.lineTo(at(r1, w, z1)); p.lineTo(at(r0, w, z0));
        p.closeSubPath();
        g.setColour(c); g.fillPath(p);
    };
    const Colour c = (black ? Colour(0xffdcdfe1) : Colour(0xff141517)).withMultipliedAlpha(ink);
    const float rim = R - e * 0.9f, zr = H - e * 0.95f;
    /* (the lamp stands upper left: the line's far end a little in the shade when it points away from it) */
    const float shade = juce::jlimit(0.0f, 0.35f, 0.18f * (sx + sy));
    if (sy * (R * 0.018f) + (zr - H * 0.66f) * kr_layout::TILT > 0.0f && sy > 0.0f)
        quad(R, zr, R * 1.018f, H * 0.66f, black ? c.darker(0.5f + shade) : c.brighter(0.04f));
    quad(rim, H, R, zr, c);
    quad(R * (black ? 0.52f : 0.44f), H, rim + 0.3f, H, black ? c.darker(shade * 0.5f) : c);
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
    const int d = swtd::wheelSteps(this, w);
    if (d == 0) return;
    swtd::gestureTouch(this, shell.proc.param(i));   /* (one gesture for a whole turn of the wheel) */
    setNorm(norm() + (float)d * step * ((k != PK_CHOICE && std::abs(w.deltaY) > 0.3f) ? 3.0f : 1.0f));
}

/* ---------------------------------------------------------------------------- the VALUE dial --- */
void DataKnob::paint(juce::Graphics &g)
{
    /* (an encoder: a finger's dimple in the cap, not a pointer) */
    const float x = (float)getWidth() * 0.5f + std::sin(angle) * radius * 0.5f;
    const float y = (float)getHeight() * 0.5f - radius * 0.95f * kr_layout::TILT - std::cos(angle) * radius * 0.5f, r = radius * 0.2f;
    juce::ColourGradient d(Colour(0xe0000000), x - r * 0.5f, y - r * 0.7f, Colour(0xff3a3d41), x + r * 0.6f, y + r, false);
    g.setGradientFill(d); g.fillEllipse(x - r, y - r, r * 2, r * 2);
    g.setColour(Colour(0x38ffffff)); g.drawEllipse(x - r, y - r + 0.4f, r * 2, r * 2, 0.7f);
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

/* -------------------------------------------------------------------------------- the panel's keys --- */
void Key::paint(juce::Graphics &g)
{
    const bool keep = panel.sharp.moving;
    auto k = key.translated((float)-getX(), (float)-getY()).translated(0.0f, -1.3f);
    if (shown > 0.0f) {
        /* its light on the panel round it (gone before the component's edge) */
        for (int i = 9; i >= 1; i--) {
            const float out = MARGIN * 0.9f * (float)i / 9.0f;
            g.setColour(kr_theme::LED.withAlpha(0.022f * shown * (float)(10 - i) * 0.45f));
            g.fillRoundedRectangle(k.expanded(out), 3.0f + out);
        }
        cut.draw(g, *this, key.expanded(6.0f), true, 4.0f, shown, keep);
    }
    if (down) {
        /* pushed in: the key itself a little lower and smaller, in its own shade */
        juce::Path shape;
        shape.addRoundedRectangle(k, 3.2f);
        juce::Graphics::ScopedSaveState ss(g);
        g.setColour(Colour(0xff050607)); g.fillPath(shape);
        g.reduceClipRegion(shape);
        g.addTransform(juce::AffineTransform::translation(-k.getCentreX(), -k.getCentreY()).scaled(0.968f).translated(k.getCentreX(), k.getCentreY() + 1.5f));
        pressed.draw(g, *this, key.translated(0.0f, -1.3f), shown > 0.5f, 0.6f, 1.0f, keep);
        g.setColour(Colour(0x30000000)); g.fillPath(shape);
    }
}
bool Key::refresh()
{
    if (down && !juce::ModifierKeys::currentModifiers.isAnyMouseButtonDown()) {   /* (a release that went elsewhere: never stuck down) */
        down = false;
        repaint();
    }
    const float l = lit ? lit() : 0.0f;
    if (std::abs(l - shown) < 0.01f) return false;
    shown = l;
    repaint();   /* (the whole key: its face and its glow) */
    return true;
}
void Key::mouseDown(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu()) {
        if (param) if (auto *sh = findParentComponentOfClass<Shell>()) sh->showHostMenu(param());
        return;
    }
    down = true; repaint();
    if (onPress) onPress();
}
void Key::mouseUp(const juce::MouseEvent &) { if (down) { down = false; repaint(); } }

/* ------------------------------------------------------------------------- a two-way knob's names --- */
void Names::paint(juce::Graphics &g) { if (second) cut.draw(g, *this, getBounds().toFloat(), true, 1.5f, 1.0f, panel.sharp.moving); }
void Names::set(bool s)
{
    if (s == second) return;
    second = s;
    repaint();
    if (knob != nullptr) knob->repaint();
}
void Names::mouseDown(const juce::MouseEvent &e)
{
    const int k = under(e.position.y);
    auto *sh = findParentComponentOfClass<Shell>();
    if (e.mods.isPopupMenu()) { if (sh) sh->showHostMenu(param[k]); return; }
    set(k == 1);
    if (sh) sh->touched(param[k]);           /* (the display: what the knob sets now, and where it stands) */
}

/* -------------------------------------------------------------------------------------------- LEDs --- */
static void ledOn(juce::Graphics &g, float x, float y)
{
    y -= 0.6f;
    juce::ColourGradient halo(kr_theme::LED.withAlpha(0.42f), x, y, kr_theme::LED.withAlpha(0.0f), x + 15.0f, y, true);
    halo.addColour(0.45, kr_theme::LED.withAlpha(0.13f));
    g.setGradientFill(halo); g.fillEllipse(x - 15.0f, y - 15.0f, 30.0f, 30.0f);
    juce::ColourGradient core(Colour(0xfff4fbff), x - 0.7f, y - 0.9f, kr_theme::LED, x + 4.4f, y + 1.0f, true);
    core.addColour(0.5, Colour(0xffbfe2ff));
    g.setGradientFill(core); g.fillEllipse(x - 4.3f, y - 4.3f, 8.6f, 8.6f);
}

LedRow::LedRow(PanelView &p, Shell &s, std::function<int()> t, juce::String l, std::vector<juce::Rectangle<float>> each)
    : Control(s, std::move(t), std::move(l)), parts(std::move(each)), panel(p), cuts(parts.size()) {}
void LedRow::paint(juce::Graphics &g)
{
    const int sel = juce::jlimit(0, (int)parts.size() - 1, (int)std::lround(value()));
    auto p = parts[(size_t)sel];
    /* (its name bright: from the lit picture) */
    cuts[(size_t)sel].draw(g, *this, { p.getX() + 8.0f, p.getY() - 12.0f, p.getWidth() - 8.0f, 24.0f }, true, 1.0f, 1.0f, panel.sharp.moving);
    ledOn(g, p.getX() - (float)getX(), p.getY() - (float)getY());
}
int LedRow::which(float x, float y) const
{
    x += (float)getX(); y += (float)getY();
    for (size_t i = 0; i < parts.size(); i++)
        if (x > parts[i].getX() - 9.0f && x < parts[i].getX() + parts[i].getWidth() && std::abs(y - parts[i].getY()) < 13.0f) return (int)i;
    return -1;
}
void LedRow::mouseDown(const juce::MouseEvent &e)
{
    if (hostMenu(e)) { menuClick = false; return; }
    const int i = which(e.position.x, e.position.y);
    if (i < 0) return;
    begin(); setValue((float)i); end();
    repaint();
}

/* ------------------------------------------------------------------------------ the effects' table --- */
void FxTable::paint(juce::Graphics &g)
{
    using namespace kr_layout;
    const int s = juce::jlimit(0, 7, shell.fxSel);
    const float y = FX_Y + FX_ROW * (float)s;
    cuts[s].draw(g, *this, { FX_X0, y - 11.4f, FX_X1 - FX_X0, 23.8f }, true, 0.5f, 1.0f, panel.sharp.moving);
    for (int k = 0; k < 8; k++)
        if (shell.fxInUse(k)) ledOn(g, FX_LED - (float)getX(), FX_Y + FX_ROW * (float)k - (float)getY());
}
bool FxTable::refresh()
{
    int use = 0;
    for (int k = 0; k < 8; k++) use |= shell.fxInUse(k) ? 1 << k : 0;
    if (shown == shell.fxSel && shownUse == use) return false;
    shown = shell.fxSel; shownUse = use;
    repaint();
    return true;
}
void FxTable::mouseDown(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu()) return;
    shell.fxSel = juce::jlimit(0, 7, (int)std::lround((e.position.y + (float)getY() - kr_layout::FX_Y) / kr_layout::FX_ROW));
    refresh();
}
void FxTable::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w)
{
    if (w.deltaY == 0.0f) return;
    shell.fxSel = juce::jlimit(0, 7, shell.fxSel - swtd::wheelSteps(this, w));
    refresh();
}

/* ----------------------------------------------------------------------- the fader page's key --- */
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

/* ---------------------------------------------------------------------------------- screens --- */
void Screen::paint(juce::Graphics &g)
{
    auto r = getLocalBounds().toFloat();
    if (!glass) { if (draw) draw(g, r); return; }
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
        juce::String name = P.patchName(prog), star = P.edited() ? "*" : "";
        juce::String cat = prog < KR_NPRESETS ? juce::String(KR_PRESETS[prog].category) : "USER";
        /* (a long name takes the upper line for itself, the number goes down to the category) */
        if ((name + star).length() < COLS - 3) a = fit(sh.programNumber(prog), name + star);
        else { a = name.substring(0, COLS - star.length()) + star; cat = sh.programNumber(prog) + " " + cat; }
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
      zoom(*this, panel, PanelView::W, PanelView::H, kr_theme::LED, kr_theme::LED, &panel.sharp)
{
    addChildComponent(palette);
    addAndMakeVisible(panel);
    addAndMakeVisible(help);
    help.kofiNear(44.0f / kr_layout::HELP_D, 0.0f);   /* (beside each other, the pair in the middle) */
    palette.layout(Palette::W, std::round(Palette::W * panel.height() / panel.width()));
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
    resized();
    if (onLayout) onLayout();
}

void Shell::resized()
{
    panel.setBounds(0, 0, (int)panel.width(), (int)panel.height());
    palette.setTopLeftPosition(0, 0);
    palette.setTransform(juce::AffineTransform::scale(panel.width() / Palette::W));   /* (it has more on it: laid out wider) */
    helpAt = 0;
    placeHelp();
    zoom.resized();
}
Shell::~Shell() { stopTimer(); }

void Shell::touched(int i)
{
    lastTouched = i; touchedAt = juce::Time::getMillisecondCounter();
    message.clear();
}

/* the shared knobs: what they set, with the select keys as they are */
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
    proc.mpeSlide.addTo(m, 900200, true);
    m.setLookAndFeel(&near->getLookAndFeel());   /* (the editor's MenuLook: the menu sits on the desktop, not in the panel) */
    m.showMenuAsync(menuAt(*near), [self](int r) {
        if (self == nullptr || r <= 0) return;
        if (self->proc.mpeSlide.handle(r, 900200)) return;
        if (r >= 900100 && r <= 900104) {
            if (auto *vp = self->proc.apvts.getParameter("vcm")) { swtd::gestureBegin(vp); vp->setValueNotifyingHost(vp->convertTo0to1((float)((r - 900100) * 25))); swtd::gestureEnd(vp); }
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
    juce::Component &disp = paletteOpen() ? (juce::Component &)palette.vfd : (juce::Component &)*panel.oled;
    auto b = getLocalArea(&disp, disp.getLocalBounds());
    nameEntry->setBounds(juce::Rectangle<int>(b.getX(), b.getBottom() + 14, juce::jmin(b.getWidth(), 664), 76).constrainedWithin(getLocalBounds()));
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

/* ("?" and Ko-fi belong to the whole panel: gone while a section is up close) */
void Shell::placeHelp()
{
    const bool v = !paletteOpen() && zoom.zoomedSection() < 0;
    if (v == help.isVisible() && helpAt == getWidth()) return;
    helpAt = getWidth();
    help.setVisible(v);
    help.place(kr_layout::HELP_X / (float)getWidth(), kr_layout::HELP_Y / (float)getHeight(), kr_layout::HELP_D / (float)getWidth());
}

void Shell::timerCallback() { placeHelp(); if (int p = watch.poll(proc); p >= 0 && p < KR_NPARAM) touched(p); if (palette.isVisible()) palette.tick(); else panel.tick(); }

/* ----------------------------------------------------------------------------------- editor --- */
MenuLook::MenuLook()
{
    setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xff15171a));
    setColour(juce::PopupMenu::textColourId, juce::Colour(0xffe2e6ea));
    setColour(juce::PopupMenu::headerTextColourId, juce::Colour(0xff8cc4f5));
    setColour(juce::PopupMenu::highlightedBackgroundColourId, juce::Colour(0xff2f6fb4));
    setColour(juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
}
juce::Font MenuLook::getPopupMenuFont() { return kr_ui::Fonts::get().text(17.0f); }

KrEditor::KrEditor(KrProcessor &p) : AudioProcessorEditor(&p), proc(p), shell(p)
{
    setLookAndFeel(&menuLook);
    tips.setFinder([this](juce::Component &c, juce::Point<int> at) -> swtd::Found {
        swtd::Found f;
        if (auto *k = dynamic_cast<kr_ui::Control *>(&c)) { int i = k->index(); if (i >= 0 && i < (int)proc.getParameters().size()) f.param = proc.param(i); f.label = k->label; }
        else if (auto *n = dynamic_cast<kr_ui::Names *>(&c)) { const int w = n->under((float)at.y); f.param = proc.param(n->param[w]); f.label = n->name[w]; }
        else if (auto *q = dynamic_cast<kr_ui::Key *>(&c)) { if (q->param) f.param = proc.param(q->param()); f.label = q->name; }
        else if (dynamic_cast<kr_ui::DataKnob *>(&c)) f.label = "value";
        else if (dynamic_cast<kr_ui::FxTable *>(&c)) f.label = "effects";
        else if (&c == shell.panel.oled) f.label = "the display";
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
        wi.glow = juce::Colour(0xff6fc0ff);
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
