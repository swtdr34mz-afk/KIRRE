/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (KIRRE) */
/* The panel's workings without a DAW: the window's size kept (closed and opened again, with the project); the section
 * zoom; the fader page; the select keys; the VALUE dial; COMPARE; a new patch keeps the
 * instrument's settings - and the panel checked for parts in each other's way (print on print, print on a knob or a key,
 * a part out of its section).        kr_ui_test                                                                       */
#include "../../src/PluginEditor.h"
#include <cstdio>

static int fails = 0;
static void check(bool ok, const char *what) { std::printf("  [%s] %s\n", ok ? " ok " : "FAIL", what); if (!ok) fails++; }

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    const int W = (int)kr_ui::PanelView::W, H = (int)kr_ui::PanelView::H;
    juce::MemoryBlock state;
    {
        KrProcessor proc;
        proc.uiPalette.store(0);
        { KrEditor ed(proc); ed.setSize(W * 6 / 10, H * 6 / 10); }
        { KrEditor ed(proc); check(std::abs(ed.getWidth() - W * 6 / 10) <= 2, "opened again: the size it was left at (60 %)"); }
        { KrEditor ed(proc); ed.setSize(W / 2, H / 2); }
        check(std::abs(KrProcessor::lastScale() - 0.5f) < 0.01f, "closed: the size remembered for the next instance");
        proc.getStateInformation(state);
    }
    {
        KrProcessor proc;
        proc.setStateInformation(state.getData(), (int)state.getSize());
        KrEditor ed(proc);
        check(std::abs(ed.getWidth() - W / 2) <= 2, "a project loaded: its size (50 %)");
        auto &sh = ed.getShell();
        auto secs = sh.panel.zoomSections();
        check(secs.size() == 15, "fifteen sections can be zoomed");
        sh.zoom.zoomTo(0);
        check(sh.zoom.zoomedSection() == 0, "a section zoomed");
        sh.zoom.zoomTo(0);
        check(sh.zoom.zoomedSection() == -1, "its name again: back");
        int h0 = sh.layoutH();
        sh.setPalette(true);
        check(sh.layoutH() == h0 && sh.palette.isVisible() && !sh.panel.isVisible(), "FADERS: the fader page in the panel's place, the same size");
        proc.setValue(P_F1_CUT, 0.3f);
        check(std::abs(proc.value(P_F1_CUT) - 0.3f) < 0.01f, "the fader page and the panel: one value");
        sh.setPalette(false);
        check(sh.layoutH() == h0 && sh.panel.isVisible() && !sh.palette.isVisible(), "PANEL: the panel again");
    }
    {
        KrProcessor proc;
        KrEditor ed(proc);
        auto &sh = ed.getShell();
        sh.fSel = 1;
        check(sh.filterP(1) == P_F2_CUT, "FILTER 2 selected: the shared knobs set filter 2");
        sh.egSel = 2; sh.lfoSel = 2; sh.slotSel = 5; sh.fxSel = 7; sh.subSel = 1;
        check(sh.egP(4) == P_E3_SLOPE && sh.lfoP(4) == -1 && sh.slotP(2) == P_M6_AMT && sh.fxP(4) == P_RV_MIX && (sh.fxSel = 1, sh.fxP(4) == P_EQ_HIGH) && sh.subP(3) == P_S2_DETUNE,
              "the select keys: EG 3, LFO 3 (no delay), slot 6, the reverb, SUB 2");
        sh.touched(P_F1_RES);
        float r0 = proc.value(P_F1_RES);
        sh.valueStep(3, false);
        check(std::abs(proc.value(P_F1_RES) - (r0 + 3.0f / 127.0f)) < 0.002f, "VALUE: three steps of the parameter touched last");
        sh.touched(P_O1_WAVE);
        float t0 = proc.value(P_O1_WAVE);
        sh.valueStep(1, false);
        check((int)proc.value(P_O1_WAVE) == (int)t0 + 1, "VALUE on a choice: the next one");
        float lv = proc.value(P_O1_PW);
        proc.setValue(P_O1_PW, 0.1f);
        check(proc.edited(), "an edit: the patch is marked");
        proc.toggleCompare();
        check(std::abs(proc.value(P_O1_PW) - lv) < 0.01f, "COMPARE: the patch as stored");
        proc.toggleCompare();
        check(std::abs(proc.value(P_O1_PW) - 0.1f) < 0.01f, "COMPARE again: the edit back");
        proc.setValue(P_VOICES, 2);
        int before = proc.getCurrentProgram();
        sh.stepPatch(1);
        check(proc.getCurrentProgram() == before + 1, "the next patch");
        check((int)proc.value(P_VOICES) == 2, "a new patch keeps the polyphony");
        proc.setValue(P_F_ROUTE, 0);
        check(sh.context(P_F2_CUT) == "routing single", "the LCD says when filter 2 is not in the path");

        /* the overlap check: nothing printed or placed in another's way, everything inside the panel */
        auto bx = sh.panel.boxes();
        int clashes = 0;
        for (size_t i = 0; i < bx.size(); i++) {
            auto &a = bx[i];
            if (a.kind == 2) continue;
            if (!juce::Rectangle<float>(0, 0, (float)W, (float)H).contains(a.r)) { std::printf("    out of the panel: %s\n", a.what.toRawUTF8()); clashes++; }
            for (size_t j = i + 1; j < bx.size(); j++) {
                auto &b = bx[j];
                if (b.kind == 2) {
                    /* a frame's line through a part or a print */
                    auto f = b.r;
                    for (auto edge : { f.withHeight(2.2f), f.withY(f.getBottom() - 2.2f).withHeight(2.2f), f.withWidth(2.2f), f.withX(f.getRight() - 2.2f).withWidth(2.2f) })
                        if (a.r.intersects(edge)) { std::printf("    %s crosses a frame (%.0f %.0f %.0f %.0f)\n", a.what.toRawUTF8(), f.getX(), f.getY(), f.getWidth(), f.getHeight()); clashes++; break; }
                    continue;
                }
                /* (a knob is round: a print in the corner of its square is beside it, not on it) */
                auto roundHit = [](const kr_ui::PanelView::Box &k, const kr_ui::PanelView::Box &o) {
                    auto c = k.r.getCentre(); float rad = k.r.getWidth() * 0.5f;
                    float nx = juce::jlimit(o.r.getX(), o.r.getRight(), c.x), ny = juce::jlimit(o.r.getY(), o.r.getBottom(), c.y);
                    return (nx - c.x) * (nx - c.x) + (ny - c.y) * (ny - c.y) < rad * rad;
                };
                bool ak = a.what.startsWith("knob "), bk = b.what.startsWith("knob ");
                if ((ak && !bk) || (bk && !ak)) { if (!(ak ? roundHit(a, b) : roundHit(b, a))) continue; }
                if (a.r.intersects(b.r)) {
                    auto in = a.r.getIntersection(b.r);
                    if (in.getWidth() < 0.5f || in.getHeight() < 0.5f) continue;
                    std::printf("    %s  x  %s  (%.0f x %.0f)\n", a.what.toRawUTF8(), b.what.toRawUTF8(), in.getWidth(), in.getHeight());
                    clashes++;
                }
            }
        }
        check(clashes == 0, "the panel: no print or part in another's way");
    }
    std::printf(fails ? "%d FAILED\n" : "all ok\n", fails);
    return fails ? 1 : 0;
}
