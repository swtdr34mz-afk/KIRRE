/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz */
/* HW LINK's table against the plugin's parameters: each entry's parameter exists and is the kind its entry expects
 * (a knob: no list; a choice: one value per choice; a gate: a switch), no CC or NRPN is used twice, none of MIDI's
 * reserved CCs is used (bank select, data entry, the NRPN/RPN numbers, the channel-mode messages 120..127), every value is in range, and the bytes come out as the hardware takes them. */
#include <cstdio>
#include <set>
#include "../src/HwLinkTable.h"
#include "hwlink_params.h"     /* nparams(), isChoice(p), choices(p), isSwitch(p) for this plugin */

static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { fails++; std::printf("FAIL: " __VA_ARGS__); std::printf("\n"); } } while (0)

int main()
{
    const auto t = hw::table();
    std::set<int> used;
    for (size_t i = 0; i < t.size(); i++) {
        const hw::Entry &e = t[i];
        CHECK(e.prm >= 0 && e.prm < nparams(), "entry %zu: parameter %d", i, e.prm);
        if (e.prm < 0 || e.prm >= nparams())
            continue;
        if (isChoice(e.prm) || isSwitch(e.prm))
            CHECK((int)e.list.size() == choices(e.prm), "entry %zu (param %d): %zu values for %d choices", i, e.prm,
                  e.list.size(), choices(e.prm));
        else
            CHECK(e.list.empty(), "entry %zu (param %d): a knob with a list", i, e.prm);
        if (e.gate >= 0)
            CHECK(e.gate < nparams() && isSwitch(e.gate), "entry %zu: gate %d is not a switch", i, e.gate);
        for (int v : e.list)
            CHECK(v >= 0 && v <= hw::top(e.kind), "entry %zu: value %d out of range", i, v);
        /* the numbers it uses: CCs as themselves, NRPNs as 1000 + their 14-bit number */
        std::vector<int> nums;
        if (e.kind == hw::CC7)
            nums = {e.a};
        else if (e.kind == hw::CC14) {
            nums = {e.a, e.b};
            CHECK(e.b == e.a + 32 && e.a < 32, "entry %zu: CC pair %d/%d", i, e.a, e.b);
        } else
            nums = {1000 + e.a * 128 + e.b};
        for (int n : nums) {
            CHECK(used.insert(n).second, "entry %zu: number %d used twice", i, n);
            if (n < 1000)
                CHECK(n != 0 && n != 6 && n != 32 && n != 38 && !(n >= 98 && n <= 101) && n < 120,
                      "entry %zu: reserved CC %d", i, n);
        }
        /* the ends and the bytes */
        if (e.list.empty()) {
            CHECK(hw::encode(e, e.lo) == 0 && hw::encode(e, e.hi) == hw::top(e.kind), "entry %zu: ends", i);
            CHECK(hw::encode(e, (e.lo + e.hi) / 2) == (hw::top(e.kind) + 1) / 2, "entry %zu: middle %d", i,
                  hw::encode(e, (e.lo + e.hi) / 2));
        }
        const size_t want = e.kind == hw::CC7 ? 3 : e.kind == hw::CC14 ? 6 : e.kind == hw::NRPN7 ? 9 : 12;
        const auto m = hw::message(e, hw::top(e.kind), 5);
        CHECK(m.size() == want && m[0] == 0xB4, "entry %zu: message", i);
        for (size_t k = 0; k < m.size(); k++)
            CHECK(k % 3 == 0 || m[k] < 128, "entry %zu: data byte %d", i, m[k]);
        if (e.gate >= 0)
            CHECK(hw::encode(e, e.hi, 0.0f) == 0, "entry %zu: gate off", i);
    }
    std::printf("HW LINK: %zu entries, %d failed\n", t.size(), fails);
    return fails != 0;
}
