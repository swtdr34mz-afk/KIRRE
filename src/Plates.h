/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (KIRRE) */
#pragma once
/* The panel's picture: rendered in 3D from tools/panel (one lamp, every knob, key and screw modelled), in two states -
 * panel-off.jpg with everything dark, and panel-on.jpg with every key lit, every second name taken and every effect's row
 * selected (black where the two are the same). The panel is the first; a lit key, a taken name is that part of the second
 * laid over it. Everything is cut out at the exact size it is shown at, all on one grid, so a part never shows an edge. */
#include <juce_graphics/juce_graphics.h>

namespace kr_plates {
/* a part of the picture (r in the panel's units) at density pixels per unit; lit: from the lit state, its edge fading out
   over feather units */
juce::Image cut(bool lit, juce::Rectangle<float> r, float density, float feather = 0.0f);
void release();                              /* (with the last window) */
}
