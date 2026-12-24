/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (KIRRE) */
/* KIRRE's face: a desktop synthesizer's top (2200 x 1384 units, scaled to the window), rendered in 3D (tools/panel; the
 * pictures in res/, drawn by Plates.h) - what moves is drawn over it: the knobs' pointers, the lit keys, the LEDs, the
 * screens. Everything stands on one grid, mirrored about the middle (PanelLayout.h, written by tools/panel/panel.py).
 * As on the Kyra, some knobs have a second name in blue: a click on it, and the knob sets that. The FILTERS' 1 and 2, the
 * envelopes' Amp and Aux, the LFOs' 1 to 3, the matrix's slots and the effects' rows pick what their knobs set.
 *
 * Faders swaps the panel for the fader page (as on JD-NEIN, SCHULTZ, SUPERLOVA): every parameter on a fader, an LED
 * list or a small window, at the same size. A section's name: click it (a magnifier shows under the mouse), it comes
 * up as large as the window allows, sharp and playable; the X, ESC, a click beside it or on its name again: back.
 *
 * Every knob: drag (Shift: fine), double-click (its default), the wheel; right-click: the host's own menu for it
 * (MIDI learn, automation). The VALUE dial steps the parameter touched last (or the patch). */
#pragma once
#include "PluginProcessor.h"
#include "SwtdHelp.h"
#include "TipsText.h"
#include "SectionZoom.h"
#include "SwtdWelcome.h"
#include "Art.h"
#include "PanelLayout.h"
#include <memory>
#include <vector>
#include <functional>

juce::String krValueText(int i, float v);

namespace kr_ui {

struct Fonts {
    juce::Typeface::Ptr label, title, ui, mono;
    static Fonts &get();
    static void release();
    juce::Font print(float h) const;       /* the panel's print */
    juce::Font heading(float h) const;     /* the sections' names */
    juce::Font text(float h) const;        /* the popups */
};

struct UiResources { UiResources() = default; ~UiResources(); };
/* the panel's big pictures: only while a window is open (the rest stays as long as the plugin) */
struct PlateHold { PlateHold() = default; ~PlateHold(); };

class Shell;

/* a control: the parameter it moves is asked for when it is used (LFO 2's DEPTH: the destination chosen) */
class Control : public juce::Component
{
public:
    Control(Shell &s, std::function<int()> target, juce::String label);
    int index() const { return target(); }
    float value() const;
    float norm() const;
    void setValue(float v);
    void setNorm(float f);
    void begin();
    void end();
    bool changed();
    void resetToDefault();
    juce::String label;
    std::function<int()> target;
protected:
    bool hostMenu(const juce::MouseEvent &e);
    bool menuClick = false;
    Shell &shell;
    float drawn = -100.0f;
    int drawnIndex = -2;
};

/* a part of the panel's picture as a component keeps it: cut again when the size changes, on the panel's own pixel grid */
struct Cut
{
    void draw(juce::Graphics &, juce::Component &c, juce::Rectangle<float> onPanel, bool lit, float feather, float opacity, bool keep);
    juce::Image im;
private:
    float made = 0;
    bool wasLit = false;
    juce::Rectangle<float> at;
};

/* a knob: its body is in the panel's picture, here only its pointer turns. Some have a second name in blue: with that one
   taken (a click on it), the knob sets the second parameter (a choice: it clicks from one to the next) */
class Knob : public Control
{
public:
    Knob(Shell &s, std::function<int()> t, juce::String label, float r, bool blk);
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    bool hitTest(int x, int y) override { return juce::Point<float>((float)getWidth() * 0.5f, (float)getHeight() * 0.5f - 3.0f).getDistanceFrom({ (float)x, (float)y }) < radius + 7.0f; }
    static constexpr float MARGIN = 16.0f;
    float radius;
    bool black;
    juce::Point<float> at;                   /* (its middle on the panel) */
private:
    float startV = 0;
};

/* a two-way knob's names under it: a click on one takes it */
class Names : public juce::Component
{
public:
    Names(class PanelView &p) : panel(p) {}
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void set(bool second);
    bool second = false;
    Knob *knob = nullptr;
    juce::String name[2];                    /* (for the tooltips) */
    int param[2] = { -1, -1 };
    int under(float y) const { return y > (float)getHeight() * 0.5f ? 1 : 0; }
private:
    class PanelView &panel;
    Cut cut;
};

/* the VALUE dial: endless, it steps */
class DataKnob : public juce::Component
{
public:
    DataKnob(Shell &s, float r) : shell(s), radius(r) {}
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    bool hitTest(int x, int y) override { return getLocalBounds().getCentre().getDistanceFrom({ x, y }) < (int)radius + 5; }
    float angle = 0.4f;
private:
    Shell &shell;
    float radius, acc = 0, lastY = 0;
    void step(int d, bool fine);
};

/* a key of the panel: dark in the picture; lit, the lit state's key laid over it and its light on the panel round it */
class Key : public juce::Component
{
public:
    Key(class PanelView &p, juce::String n, juce::Rectangle<float> on) : name(std::move(n)), key(on), panel(p) {}
    std::function<void()> onPress;
    std::function<float()> lit;              /* 0..1 */
    std::function<int()> param;              /* for the host's menu on a right-click (none: no menu) */
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    bool hitTest(int x, int y) override { return key.expanded(1.5f).contains((float)(x + getX()), (float)(y + getY())); }
    bool refresh();
    juce::String name;
    juce::Rectangle<float> key;              /* (on the panel) */
    static constexpr float MARGIN = 20.0f;
private:
    class PanelView &panel;
    bool down = false;
    float shown = 0;
    Cut cut, pressed;
};

/* a row of LEDs, their names beside them: a choice */
class LedRow : public Control
{
public:
    LedRow(class PanelView &p, Shell &s, std::function<int()> t, juce::String l, std::vector<juce::Rectangle<float>> each);
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    bool hitTest(int x, int y) override { return which((float)x, (float)y) >= 0; }
    std::vector<juce::Rectangle<float>> parts;   /* an LED's middle (x, centre y) and its name's reach (width), on the panel */
private:
    int which(float x, float y) const;
    class PanelView &panel;
    std::vector<Cut> cuts;
};

/* the effects' table: a row for each, its knobs' names in the columns under the knobs; a click takes the row */
class FxTable : public juce::Component
{
public:
    FxTable(class PanelView &p, Shell &s) : panel(p), shell(s) {}
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    bool refresh();
private:
    class PanelView &panel;
    Shell &shell;
    int shown = -1, shownUse = -1;
    Cut cuts[8];
};

/* the fader page's key: rubber, an LED above it */
class Button : public juce::Component
{
public:
    explicit Button(juce::String name) : name(std::move(name)), seed((juce::uint32)this->name.hashCode()) {}
    std::function<void()> onPress;
    std::function<float()> lit;              /* 0..1 */
    std::function<bool()> latched;           /* drawn held down (a selected key), if set */
    std::function<int()> param;              /* for the host's menu on a right-click (-1: none) */
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    bool hitTest(int x, int y) override { return std::abs(x - getWidth() / 2) < (int)(KW * 0.5f) + 2 && y > getHeight() / 2 - 34 && y < getHeight() / 2 + 26; }   /* (the key itself: the mod matrix keys stand 60 apart) */
    bool refresh();
    juce::String name;
    bool down = false;
    float shown = -1;
    bool shownLatch = false;
    juce::uint32 seed;
    float wear = 0.3f;
    static constexpr float KW = 54.0f, KH = 30.0f, LED_DY = -27.0f, KEY_DY = 6.0f;
};

/* the fader page's display: two lines of twenty characters */
class Vfd : public juce::Component
{
public:
    explicit Vfd(Shell &s) : shell(s) {}
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    bool refresh();
    static constexpr int COLS = 20;
private:
    Shell &shell;
    juce::String lines[2], shownLines[2];
};

/* a screen: what draw paints; key(): when it changes, it is drawn again. On the panel its glass is in the picture */
class Screen : public juce::Component
{
public:
    std::function<void(juce::Graphics &, juce::Rectangle<float>)> draw;
    std::function<juce::String()> key;
    std::function<void()> onClick;           /* (the wavetable screens: the list of all wavetables) */
    std::function<void(juce::Point<float>)> onClickAt;   /* (or where it was clicked, 0..1 across and down) */
    std::function<void(int)> onWheel;
    bool glass = true;
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &e) override
    {
        if (e.mods.isPopupMenu()) return;
        if (onClick) onClick();
        if (onClickAt) onClickAt({ e.position.x / (float)getWidth(), e.position.y / (float)getHeight() });
    }
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w) override
    {
        if (!onWheel || w.deltaY == 0.0f) return;
        if (int d = swtd::wheelSteps(this, w)) onWheel(d);
    }
    bool refresh();
private:
    juce::String shownKey;
};

class PanelView : public juce::Component
{
public:
    explicit PanelView(Shell &s);
    void paint(juce::Graphics &) override;
    float width() const { return W; }
    float height() const { return H; }
    std::vector<szoom::Section> zoomSections() const;
    juce::Rectangle<float> sectionArea(const juce::String &name) const;
    void tick();
    void flip(const juce::String &knob, bool second);        /* (a two-way knob's name) */
    std::vector<Control *> controls;
    std::vector<Key *> keys;
    std::vector<Names *> names;
    std::vector<Screen *> screens;
    Screen *oled = nullptr;
    FxTable *fx = nullptr;
    szoom::Sharp sharp;
    static constexpr float W = kr_layout::W, H = kr_layout::H;
private:
    Shell &shell;
    std::vector<std::unique_ptr<juce::Component>> owned;
    juce::Image face;
    float faceDensity = 0, wanted = 0;
    juce::uint32 wantedAt = 0;
    template <class T> T *own(T *c) { owned.emplace_back(c); addAndMakeVisible(c); return c; }
    void place(juce::Component *c, juce::Rectangle<float> r) { c->setBounds(r.getSmallestIntegerContainer()); }
    /* a part by its name in the layout: a knob (and its second parameter, if it has two names), a key, a screen */
    Knob *knob(const juce::String &id, std::function<int()> t, const juce::String &tip, int second = -1, const juce::String &tip2 = {});
    Key *key(const juce::String &id, std::function<void()> press, std::function<float()> lit = {}, int param = -1);
    Screen *screen(const juce::String &id, std::function<void(juce::Graphics &, juce::Rectangle<float>)> draw, std::function<juce::String()> key);
    void build();
    void buildScreens();
};

/* ---------------------------------------------------------------- the fader page (as on JD-NEIN and SCHULTZ) --- */
class PFader : public Control
{
public:
    PFader(Shell &s, std::function<int()> t, juce::String l) : Control(s, std::move(t), std::move(l)) {}
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    juce::Rectangle<float> track() const { return { (float)getWidth() * 0.5f - 2.5f, 16.0f, 5.0f, (float)getHeight() - 32.0f }; }
    bool bare = false;                       /* (its cap lost long ago: the bare metal stem) */
    float capScale = 1.0f;                   /* (the panel's faders: the JP's big caps) */
private:
    float startV = 0;
};

class PLeds : public Control
{
public:
    PLeds(Shell &s, int p, juce::String l, juce::StringArray n) : Control(s, [p] { return p; }, std::move(l)), names(std::move(n)) {}
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    juce::StringArray names;
    static constexpr float ROW = 21.0f, PAD = 4.0f;   /* (PAD: room for the first and last LED's glow) */
};

class PSelect : public Control
{
public:
    PSelect(Shell &s, std::function<int()> t, juce::String l) : Control(s, std::move(t), std::move(l)) {}
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
};

/* all 128 wavetables as a menu (a submenu per family), the current one ticked; picking one sets parameter p */
void wavetableMenu(Shell &, int p, juce::Component &near);
/* a wavetable's one cycle on an OLED screen, its name over it (the panel's and the fader page's) */
void drawWave(juce::Graphics &, juce::Rectangle<float> r, int wave, const juce::String &title);

class Palette : public juce::Component
{
public:
    explicit Palette(Shell &s);
    static constexpr float W = 2540.0f;      /* (its own units: shown as wide as the panel) */
    void layout(float width, float height);
    void paint(juce::Graphics &) override;
    void paintOverChildren(juce::Graphics &) override;
    void tick();
    Vfd vfd;                                 /* (the same display as the panel's) */
    Button back;                             /* PANEL: the panel again */
private:
    Shell &shell;
    float w = 0, h = 0;
    juce::Rectangle<float> head;
    std::vector<std::unique_ptr<Control>> ctrls;
    std::vector<std::unique_ptr<Screen>> screens;   /* (the oscillators' wavetables, as on the panel) */
    struct Band { juce::Rectangle<float> r; juce::String title; };
    std::vector<Band> bands;
    struct Label { juce::Point<float> at; juce::String s; };
    std::vector<Label> labels;
    std::vector<juce::Rectangle<float>> slots;
    juce::Image bg;
    float bgScale = 0;
};

/* the whole window */
class Shell : public juce::Component, private juce::Timer
{
public:
    explicit Shell(KrProcessor &p);
    ~Shell() override;
    KrProcessor &proc;
    int layoutW() const { return (int)panel.width(); }
    int layoutH() const { return (int)panel.height(); }
    bool paletteOpen() const { return proc.uiPalette.load() == 1; }
    void setPalette(bool open);
    std::function<void()> onLayout;

    /* what the shared knobs set (the select keys): FILTER 1 / 2, the amp / aux EG, LFO 1 / 2 / 3, the matrix
       slot, the effect */
    int fSel = 0, egSel = 0, lfoSel = 0, slotSel = 0, fxSel = 7;
    int filterP(int k) const;                /* 0 type, 1 cutoff, 2 resonance, 3 EG 2, 4 key */
    int egP(int k) const;                    /* 0 A, 1 D, 2 S, 3 R, 4 slope */
    int lfoP(int k) const;                   /* 0 shape, 1 rate, 2 clock, 3 mode, 4 delay (-1: none) */
    int slotP(int k) const;                  /* 0 source, 1 destination, 2 amount */
    int fxP(int k) const;                    /* the effect's knob k (0..4; -1: none) */
    juce::String fxLabel(int k) const;
    bool fxInUse(int fx) const;

    /* the display */
    int lastTouched = -1;
    juce::uint32 touchedAt = 0;
    juce::String message, message2;
    juce::uint32 messageAt = 0;
    void say(const juce::String &m, const juce::String &m2 = {}) { message = m; message2 = m2; messageAt = juce::Time::getMillisecondCounter(); }
    void touched(int index);
    swtd::ParamWatch watch;  /* (controller and automation moves show in the display too) */
    juce::String context(int index) const;
    void showHostMenu(int param);
    void placeHelp();
    void choosePatch(juce::Component *near);
    void stepPatch(int d);
    void startWrite();
    void valueStep(int d, bool fine);
    juce::String programNumber(int prog) const;

    void resized() override;

    Palette palette;
    PanelView panel;
    swtd::HelpButton help { "kirre" };   /* "?", the Ko-fi button beside it: the pair in the middle of the lip */
    szoom::Driver zoom;
    std::unique_ptr<juce::TextEditor> nameEntry;
private:
    void timerCallback() override;
    int helpAt = 0;
};

} // namespace kr_ui

/* the popups (the patch browser, the wavetable list, the fader page's lists): KIRRE's dark look, print as large as
   the other synths' browsers */
struct MenuLook : juce::LookAndFeel_V4 {
    MenuLook();
    juce::Font getPopupMenuFont() override;
};
/* a popup at a control: placed on the screen at the control, but at the desktop's own size - the panel is drawn
   scaled, and a popup tied to it came out as small as the panel (the patch browser's print far too small) */
inline juce::PopupMenu::Options menuAt(juce::Component &c) { return juce::PopupMenu::Options().withTargetScreenArea(c.getScreenBounds()); }

class KrEditor : public juce::AudioProcessorEditor
{
public:
    explicit KrEditor(KrProcessor &);
    ~KrEditor() override;
    void resized() override;
    void paint(juce::Graphics &g) override { g.fillAll(juce::Colour(0xff0b0b0c)); }
    kr_ui::Shell &getShell() { return shell; }
    void fitLayout();
private:
    KrProcessor &proc;
    juce::SharedResourcePointer<kr_ui::UiResources> resources;
    juce::SharedResourcePointer<kr_ui::PlateHold> plates;
    MenuLook menuLook;
    kr_ui::Shell shell;
    bool ready = false;
    /* tooltips (the control under the mouse: its name and a short line) and Cmd/Ctrl-click a control: type its value */
    swtd::Tips tips { this, "kirre", kTips };
    swtd::ValueEntry values { this, tips };
    std::unique_ptr<welcome::Card> welcomeCard;   /* the first start of a new player (SwtdWelcome.h) */
    swtd::SoftWindow softWindow{*this};          /* Windows: drawn in software (SwtdPicture.h) */
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KrEditor)
};
