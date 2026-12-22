/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (KIRRE) */
/* The colours of KIRRE's fader page and of everything that is lit or shown on a screen (the panel's own colours are in its
 * picture: tools/panel). Two skins:
 *   0  NIGHT      dark grey lacquer, slate sections, white print, light blue second names and light
 *   1  CHRISTMAS  (kept for a seasonal edition; not offered in the plugin)
 *                  cranberry red, wine-red sections, gold titles, cream print, warm white LEDs - and the decoration:
 *                 a fir twig with baubles and a gold bow, a string of lights along the top, a breath of snow
 * Both: black keys, walnut cheeks, an ice-white OLED. */
#pragma once
#include <juce_graphics/juce_graphics.h>

namespace kr_theme {
using juce::Colour;
inline int skin = 0;
inline bool xmas = false;
/* the body: the lacquer the sections sit in; the sections: a print in the coat */
inline Colour BODY(0xff1b1d20), BOX(0xff2b2f34), BOX_EDGE(0x60808890);
/* the print: the sections' titles, the labels, the group names and their lines, the scales */
inline Colour TITLE(0xffeef1f3), PRINT(0xffeef1f3), SUB(0xff8cc4f5), GROUP(0xffc3c8cd), SCALE(0xffd5dadf);
/* the brand on the body */
inline Colour BRAND(0xffeef1f3), BRAND2(0xff8cc4f5);
/* the keys (black rubber) and their LEDs */
inline Colour KEY_TOP(0xff2e2f32), KEY_BOTTOM(0xff0b0b0c), LED(0xff6fc0ff);
/* the display: an ice-white OLED behind dark glass */
inline Colour VFD_BG(0xff040506), VFD_ON(0xffe2f1ff), VFD_GLOW(0x387fc4ff), VFD_OFF(0x07d6ecff), WIN_TEXT(0xffe2f1ff);
/* the decoration */
inline Colour BAUBLE_RED(0xffc0141f), BAUBLE_GOLD(0xffd9a737);

inline void apply(int s)
{
    skin = s;
    xmas = s == 1;
    if (xmas) {
        BODY = Colour(0xff8a1620); BOX = Colour(0xff4a0b11);
        TITLE = Colour(0xffe6bd62); PRINT = Colour(0xfff5ead2); SUB = Colour(0xffe8c9a4); GROUP = Colour(0xffecdcbc); SCALE = Colour(0xfff0e4c8);
        BRAND = Colour(0xfff7eedb); BRAND2 = Colour(0xffe6bd62);
        LED = Colour(0xfffff0c8);
    } else {
        BODY = Colour(0xff1b1d20); BOX = Colour(0xff2b2f34);
        TITLE = Colour(0xffeef1f3); PRINT = Colour(0xffeef1f3); SUB = Colour(0xff8cc4f5); GROUP = Colour(0xffc3c8cd); SCALE = Colour(0xffd5dadf);
        BRAND = Colour(0xffeef1f3); BRAND2 = Colour(0xff8cc4f5);
        LED = Colour(0xff6fc0ff);
    }
}
}
