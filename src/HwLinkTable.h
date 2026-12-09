/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (KIRRE) */
#pragma once
/* HW LINK's table for a Waldorf Kyra: which CC turns each of KIRRE's parameters. The Kyra's MIDI implementation
 * chart (user manual) takes only these as CCs: both filters' cutoff and resonance (CC 85..88), the part's level
 * (CC 7) and pan (CC 10). Everything else on a Kyra moves by its own SysEx automation, which Waldorf has not
 * published; so HW LINK on a Kyra is the filters, the level and the pan, for live sweeps. The part HW LINK talks to
 * is the one on the chosen channel. Values: the host's 0..1 travel over 0..127 (pan: 64 the middle). */
#include "HwLinkCore.h"
#include "../dsp/kr.h"

namespace hw
{
inline const char *const DEVICE = "Kyra";

inline std::vector<Entry> table()
{
    std::vector<Entry> t;
    auto cc = [&](int c, int p) { t.push_back({CC7, c, 0, p, {}}); };
    cc(85, P_F1_CUT);
    cc(86, P_F2_CUT);
    cc(87, P_F1_RES);
    cc(88, P_F2_RES);
    cc(7, P_LEVEL);
    cc(10, P_PAN);
    return t;
}
} // namespace hw
