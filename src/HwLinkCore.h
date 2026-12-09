/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz */
#pragma once
/* HW LINK (live), the part without JUCE: which MIDI message turns one of the plugin's parameters on the hardware, and
 * the bytes for it. The table itself is the synth's own (src/HwLinkTable.h, from the hardware's manual); the window
 * and the MIDI output are in src/HwLink.h. The tests (tests/hwlink_test.cpp) check every entry against the plugin's
 * parameters.
 *
 * A value goes out as the hardware takes it:
 *   CC7    one CC, 0..127
 *   CC14   a CC pair: the first the top seven bits, the second (32 higher, by MIDI's rule) the lowest seven
 *   NRPN7  CC 99 / 98 the number, CC 6 the value 0..127
 *   NRPN14 the same, CC 6 the top seven bits and CC 38 the lowest seven
 * A knob's 0..1 (a bipolar knob's too: its middle is the hardware's) goes to the whole range; a choice or a switch
 * goes through its list (the value the hardware wants for each of the plugin's choices). */
#include <cmath>
#include <cstdint>
#include <vector>

namespace hw
{
enum Kind { CC7, CC14, NRPN7, NRPN14 };
struct Entry
{
    Kind kind;
    int a, b;                   /* CC7: a. CC14: a and b (the LSB CC). NRPN: a the number's MSB, b its LSB */
    int prm;                    /* the plugin's parameter */
    std::vector<int> list;      /* empty: a knob, 0..1 to the whole range. Else the value for each choice */
    int gate = -1;              /* >= 0: a switch parameter; off sends 0 (a mixer channel switched off) */
    float lo = 0.0f, hi = 1.0f; /* the plugin's range for a knob (most are 0..1) */
};

inline int top(Kind k) { return k == CC14 || k == NRPN14 ? 16383 : 127; }

/* the hardware value for the plugin's value v (a knob: lo..hi; a choice: its index) and the gate's (1: on) */
inline int encode(const Entry &e, float v, float gate = 1.0f)
{
    if (e.gate >= 0 && gate < 0.5f)
        return 0;
    const int t = top(e.kind);
    if (!e.list.empty()) {
        int i = (int)std::lround(v);
        i = i < 0 ? 0 : i >= (int)e.list.size() ? (int)e.list.size() - 1 : i;
        const int x = e.list[(size_t)i];
        return x < 0 ? 0 : x > t ? t : x;
    }
    float u = e.hi > e.lo ? (v - e.lo) / (e.hi - e.lo) : 0.0f;
    u = u < 0.0f ? 0.0f : u > 1.0f ? 1.0f : u;
    return (int)std::lround(u * (float)t);
}

/* the MIDI bytes, three per message */
inline std::vector<uint8_t> message(const Entry &e, int v, int channel)
{
    const uint8_t st = (uint8_t)(0xB0 | ((channel - 1) & 15));
    const int t = top(e.kind);
    v = v < 0 ? 0 : v > t ? t : v;
    const uint8_t hi7 = (uint8_t)(v >> 7), lo7 = (uint8_t)(v & 127);
    switch (e.kind) {
    case CC7: return {st, (uint8_t)e.a, (uint8_t)v};
    case CC14: return {st, (uint8_t)e.a, hi7, st, (uint8_t)e.b, lo7};
    case NRPN7: return {st, 99, (uint8_t)e.a, st, 98, (uint8_t)e.b, st, 6, (uint8_t)v};
    default: return {st, 99, (uint8_t)e.a, st, 98, (uint8_t)e.b, st, 6, hi7, st, 38, lo7};
    }
}
} // namespace hw
