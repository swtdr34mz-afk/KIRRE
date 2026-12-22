/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (KIRRE) */
/* The panel's workings without a DAW: the window's size kept (closed and opened again, with the project); the section
 * zoom; the fader page; the select keys; the VALUE dial; COMPARE; a new patch keeps the
 * instrument's settings; the knobs' second names; every parameter has a place; every part is hit where it is seen. (That
 * nothing printed or placed stands in another's way is checked where the panel is made: tools/panel/panel.py.)
 *                                    kr_ui_test                                                                       */
#include "../../src/PluginEditor.h"
#include <cstdio>
#include <set>
#include <typeinfo>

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
        check(secs.size() == 11, "eleven sections can be zoomed");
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
        sh.egSel = 2; sh.lfoSel = 2; sh.slotSel = 5; sh.fxSel = 7;
        check(sh.egP(4) == P_E3_SLOPE && sh.lfoP(4) == -1 && sh.slotP(2) == P_M6_AMT && sh.fxP(4) == P_RV_MIX && (sh.fxSel = 1, sh.fxP(4) == P_EQ_HIGH),
              "the select keys: EG 3, LFO 3 (no delay), slot 6, the reverb");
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

        /* the second names: the same knob, the other parameter - and back */
        kr_ui::Knob *vol = nullptr;
        for (auto *c : sh.panel.controls) if (c->getTitle() == "Volume") vol = dynamic_cast<kr_ui::Knob *>(c);
        check(vol != nullptr && vol->index() == P_VOLUME, "the Volume knob sets the volume");
        sh.panel.flip("Volume", true);
        check(vol != nullptr && vol->index() == P_TUNE, "Tune taken: it sets the tuning");
        sh.panel.flip("Volume", false);
        check(vol != nullptr && vol->index() == P_VOLUME, "Volume again");
        check(sh.panel.names.size() == 15, "fifteen knobs have a second name");

        /* every parameter of a sound is somewhere on the panel (the delay's right time and mono, and MPE's range, on the
           fader page) */
        std::set<int> have;
        for (sh.fSel = 0; sh.fSel < 2; sh.fSel++) for (int eg : { 0, 2 }) for (sh.lfoSel = 0; sh.lfoSel < 3; sh.lfoSel++)
            for (sh.slotSel = 0; sh.slotSel < KR_NSLOT; sh.slotSel++) for (sh.fxSel = 0; sh.fxSel < 8; sh.fxSel++) {
                sh.egSel = eg;
                for (auto *c : sh.panel.controls) have.insert(c->index());
                for (auto *k : sh.panel.keys) if (k->param) have.insert(k->param());
            }
        for (auto *n : sh.panel.names) for (int p : n->param) have.insert(p);
        sh.fSel = sh.egSel = sh.lfoSel = sh.slotSel = 0; sh.fxSel = 7;
        int missing = 0;
        for (int i = 0; i < KR_NPARAM; i++)
            if (!have.count(i) && i != P_DL_RTIME && i != P_DL_MONO && i != P_MPE_RANGE) { std::printf("    not on the panel: %s\n", kr_param_info(i)->name); missing++; }
        check(missing == 0, "every parameter has its place on the panel");

        /* where a click lands: 2 px inside each edge of a key, all round a knob, on each name - that part and no other */
        int wrong = 0;
        auto hit = [&](juce::Point<float> p, juce::Component *want, const juce::String &what) {
            if (auto *got = sh.panel.getComponentAt(p.toInt()); got != want) {
                std::printf("    a click on %s at %.0f %.0f lands on %s\n", what.toRawUTF8(), p.x, p.y, got ? (got->getTitle() + " " + typeid(*got).name()).toRawUTF8() : "nothing");
                wrong++;
            }
        };
        for (auto *k : sh.panel.keys) {
            auto r = k->key.reduced(2.0f);
            for (auto p : { r.getTopLeft(), r.getTopRight(), r.getBottomLeft(), r.getBottomRight(), r.getCentre() }) hit(p, k, "the key " + k->name);
        }
        for (auto *c : sh.panel.controls)
            if (auto *k = dynamic_cast<kr_ui::Knob *>(c))
                for (int a = 0; a < 16; a++) hit(k->at + juce::Point<float>(0, -3).translated(std::sin((float)a * 0.3927f) * (k->radius - 2.0f), std::cos((float)a * 0.3927f) * (k->radius - 2.0f)), k, "the knob " + k->getTitle());
        for (auto *n : sh.panel.names) {
            auto r = n->getBounds().toFloat().reduced(3.0f);
            for (auto p : { r.getTopLeft(), r.getTopRight(), r.getBottomLeft(), r.getBottomRight() }) hit(p, n, "the names of " + n->getTitle());
        }
        for (auto *c : sh.panel.getChildren()) if (!sh.panel.getLocalBounds().contains(c->getBounds())) { std::printf("    out of the panel: %s\n", c->getTitle().toRawUTF8()); wrong++; }
        check(wrong == 0, "every part is hit where it is seen, right up to its edge");
    }
    std::printf(fails ? "%d FAILED\n" : "all ok\n", fails);
    return fails ? 1 : 0;
}
