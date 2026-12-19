/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (KIRRE) */
/* KIRRE's face: a desktop synthesizer's top (2400 x 1370 units, scaled to the window) - the sections as charcoal
 * fields printed into the petrol lacquer, in the colours of src/Theme.h. Four rows: the name, VOICE, the PATCH section
 * (the OLED, VALUE, the patch keys), MASTER; OSC 1, OSC 2 (each with a little screen showing its wave), SUBS,
 * HYPERSAW, COMMON; FILTERS, ENVELOPES (on faders), LFO, AMP; MOD MATRIX, ARPEGGIATOR, EFFECTS.
 * As on the Kyra, a few sections share their knobs: select keys pick which SUB, FILTER, ENVELOPE, LFO, matrix slot or
 * effect they set (its LED lit; one that is in use glows dimly). Everything is straight to hand on the fader page.
 *
 * FADERS swaps the panel for the fader page (as on JD-NEIN, SCHULTZ, SUPERLOVA): every parameter on a fader, an LED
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
#include <thread>
#include <atomic>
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

void releasePanelImages();
struct UiResources { UiResources() = default; ~UiResources(); };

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

/* a knob (a choice: it clicks from one to the next) */
class Knob : public Control
{
public:
    Knob(Shell &s, std::function<int()> t, juce::String label, float d);
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    bool hitTest(int x, int y) override { return knobCentre().getDistanceFrom({ (float)x, (float)y }) < diameter * 0.5f + 8.0f; }
    juce::Point<float> knobCentre() const { return { (float)getWidth() * 0.5f, (float)getHeight() - (diameter + 30.0f) * 0.5f }; }
    float diameter;
    bool black = false;                      /* (VALUE, VOLUME, CUTOFF: black) */
    float wear = 0.3f;                       /* ten years of use: 1 the busiest knob, 0 never touched */
    void reseed(juce::uint32 s) { seed = s; }
    std::function<juce::String()> dynLabel;  /* (a shared knob: its name printed as it changes, above it) */
    static constexpr float LABEL_H = 34.0f;
private:
    float startV = 0;
    juce::uint32 seed;
    juce::String shownLabel;
public:
    bool labelChanged();
};

/* the VALUE dial: endless, it steps */
class DataKnob : public juce::Component
{
public:
    DataKnob(Shell &s, float d) : shell(s), diameter(d) {}
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    bool hitTest(int x, int y) override { return getLocalBounds().getCentre().getDistanceFrom({ x, y }) < (int)(diameter * 0.5f) + 8; }
    float angle = 0.4f;
    float wear = 1.0f;
private:
    Shell &shell;
    float diameter, acc = 0, lastY = 0;
    void step(int d, bool fine);
};

/* a rubber key with its red LED above it */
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

/* a column of LEDs with their names printed beside them: a choice (click a name; the key above steps) */
class LedList : public Control
{
public:
    LedList(Shell &s, std::function<int()> t, juce::StringArray n, float row) : Control(s, std::move(t), {}), names(std::move(n)), rowH(row) {}
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    juce::StringArray names;
    float rowH;
    static constexpr float PAD = 14.0f;      /* (room round the rows for the LEDs' glow) */
};

/* the display: two lines of twenty characters, a VFD */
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

/* a little OLED: what draw paints, behind dark glass; key(): when it changes, it is drawn again */
class Screen : public juce::Component
{
public:
    std::function<void(juce::Graphics &, juce::Rectangle<float>)> draw;
    std::function<juce::String()> key;
    std::function<void()> onClick;           /* (the wavetable screens: the list of all wavetables) */
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override { if (onClick) onClick(); }
    bool refresh();
private:
    juce::String shownKey;
};

class PanelView : public juce::Component
{
public:
    explicit PanelView(Shell &s);
    ~PanelView() override;
    void paint(juce::Graphics &) override;
    void paintOverChildren(juce::Graphics &) override;
    std::vector<kr_art::Zone> zones() const;
    void renderFaceNow(float scale);
    float width() const { return W; }
    juce::Point<float> plaquePos() const { return plaque; }   /* (the Ko-fi button sits beside it) */
    float height() const { return H; }
    std::vector<szoom::Section> zoomSections() const;
    juce::Rectangle<float> sectionArea(const juce::String &name) const;
    void tick();
    /* the panel's print and parts as rectangles, for the overlap check (tools/render/ui_test) */
    struct Box { juce::Rectangle<float> r; juce::String what; int kind; };     /* kind 0: print, 1: a part, 2: a frame */
    std::vector<Box> boxes() const;
    Vfd vfd;
    std::vector<Control *> controls;
    std::vector<Button *> buttons;
    szoom::Sharp sharp;
    static constexpr float W = 2540.0f, H = 1420.0f;
private:
    Shell &shell;
    std::vector<std::unique_ptr<juce::Component>> owned;
    struct Text { juce::Point<float> at; juce::String s; float size; int just; juce::Colour c; bool bold; float kern; };
    std::vector<Text> texts;
    struct Frame { juce::Rectangle<float> r; int kind; };    /* 0: a section's box, 2: the display's window */
    std::vector<Frame> frames;
    struct Dots { juce::Point<float> c; float r; int steps; bool centre; };
    std::vector<Dots> dots;
    struct Line { juce::Line<float> l; float w; juce::Colour c; };
    std::vector<Line> lines;
    struct Section { juce::Rectangle<float> r, title; juce::String name; };
    std::vector<Section> sections;
    juce::Point<float> plaque;
    juce::Image face, tag;
    float faceScale = 0;
    std::thread upgrader;
    std::atomic<bool> abortUpgrade{ false };
    std::atomic<juce::Image *> upgraded{ nullptr };
    float upgradedScale = 0;
    void takeUpgrade();
    bool upgrading = false;
    void place(juce::Component *c, juce::Rectangle<int> r) { c->setBounds(r); }
    Knob *knob(std::function<int()> t, const juce::String &label, float x, float y, float d, bool centreDot = false, int steps = 0,
               std::function<juce::String()> dyn = {});
    Screen *screen(juce::Rectangle<float> r, std::function<void(juce::Graphics &, juce::Rectangle<float>)> draw, std::function<juce::String()> key);
    std::vector<Screen *> screens;
    struct WearAt { juce::Point<float> c; float w, r; };
    std::vector<WearAt> wearAt;
public:
    bool lightsStill = false;            /* (the pictures for the README: the lights as they are, not twinkling) */
private:
    int twinkle = 0;
    Button *button(const juce::String &name, float x, float y, const juce::String &label, std::function<void()> press,
                   std::function<float()> lit, float labelSize = 23.0f);
    LedList *leds(std::function<int()> p, juce::StringArray names, float x, float y, float w, float row);
    class PFader *fader(int p, const juce::String &label, float x, float y, float h);
    class PFader *fader(std::function<int()> t, const juce::String &label, float x, float y, float h);
    void group(const juce::String &name, float x0, float x1, float y);
    std::vector<juce::Rectangle<float>> slots;
    void text(float x, float y, juce::String s, float size, juce::Colour c, int just = 1, bool bold = false, float kern = 0.02f)
    { texts.push_back({ { x, y }, std::move(s), size, just, c, bold, kern }); }
    void section(juce::Rectangle<float> r, const juce::String &name);
    void build();
    void composeFace(float s);
    void startUpgrade(float s);
    void paintFace(juce::Graphics &, const juce::Image &coat, juce::Rectangle<float> coatArea);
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
    static constexpr float ROW = 21.0f;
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

    /* what the shared knobs set (the select keys): SUB 1 / 2, FILTER 1 / 2, EG 1 / 2 / 3, LFO 1 / 2 / 3, the matrix
       slot, the effect */
    int subSel = 0, fSel = 0, egSel = 0, lfoSel = 0, slotSel = 0, fxSel = 7;
    int subP(int k) const;                   /* k: 0 shape, 1 level, 2 octave, 3 detune */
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
    void choosePatch(juce::Component *near);
    void stepPatch(int d);
    void startWrite();
    void valueStep(int d, bool fine);
    juce::String programNumber(int prog) const;

    void resized() override;

    Palette palette;
    PanelView panel;
    swtd::KofiButton kofi;   /* left of the maker's plaque, on its height */
    szoom::Driver zoom;
    std::unique_ptr<juce::TextEditor> nameEntry;
private:
    void timerCallback() override;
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
    MenuLook menuLook;
    kr_ui::Shell shell;
    bool ready = false;
    /* tooltips (the control under the mouse: its name and a short line) and Cmd/Ctrl-click a control: type its value */
    swtd::Tips tips { this, "kirre", kTips };
    swtd::ValueEntry values { this, tips };
    std::unique_ptr<welcome::Card> welcomeCard;   /* the first start of a new player (SwtdWelcome.h) */
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KrEditor)
};
