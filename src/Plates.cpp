/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (KIRRE) */
#include "Plates.h"
#include "PanelLayout.h"
#include "BinaryData.h"
#include <cmath>
#include <vector>

namespace {
struct Plate { juce::Image im; float perUnit = 1.0f; };
Plate *plates[2] = { nullptr, nullptr };

const Plate &plate(bool lit)
{
    auto &p = plates[lit ? 1 : 0];
    if (p == nullptr) {
        p = new Plate();
        juce::MemoryInputStream in(lit ? BinaryData::panelon_jpg : BinaryData::paneloff_jpg,
                                   (size_t)(lit ? BinaryData::panelon_jpgSize : BinaryData::paneloff_jpgSize), false);
        /* (in main memory: its pixels are read here) */
        p->im = juce::SoftwareImageType().convert(juce::JPEGImageFormat().decodeImage(in)).convertedToFormat(juce::Image::RGB);
        p->perUnit = (float)p->im.getWidth() / kr_layout::W;
    }
    return *p;
}

/* one direction of the resampling: for each target pixel the source pixels it takes, and how much of each (Catmull-Rom,
   widened when it is made smaller) */
struct Taps { int n = 0; std::vector<int> first; std::vector<float> w; };
Taps taps(int count, double from, double step, int limit)
{
    Taps t;
    const double wide = juce::jmax(1.0, step);
    t.n = (int)std::ceil(4.0 * wide) + 1;
    t.first.resize((size_t)count);
    t.w.assign((size_t)(count * t.n), 0.0f);
    for (int i = 0; i < count; i++) {
        const double c = from + ((double)i + 0.5) * step - 0.5;
        const int a = (int)std::ceil(c - 2.0 * wide);
        double sum = 0;
        std::vector<double> k((size_t)t.n, 0.0);
        for (int j = 0; j < t.n; j++) {
            const double x = std::abs(((double)(a + j) - c) / wide);
            k[(size_t)j] = x < 1.0 ? 1.0 + x * x * (1.5 * x - 2.5) : x < 2.0 ? 2.0 + x * (-4.0 + x * (2.5 - 0.5 * x)) : 0.0;
            sum += k[(size_t)j];
        }
        /* (at the picture's border: its last pixel again) */
        const int f = juce::jlimit(0, juce::jmax(0, limit - t.n), a);
        t.first[(size_t)i] = f;
        for (int j = 0; j < t.n; j++) {
            const int at = juce::jlimit(0, limit - 1, a + j) - f;
            t.w[(size_t)(i * t.n + juce::jlimit(0, t.n - 1, at))] += (float)(k[(size_t)j] / sum);
        }
    }
    return t;
}
}

void kr_plates::release()
{
    for (auto &p : plates) { delete p; p = nullptr; }
}

juce::Image kr_plates::cut(bool lit, juce::Rectangle<float> r, float density, float feather)
{
    const auto &src = plate(lit);
    const int w = juce::jmax(1, (int)std::lround(r.getWidth() * density)), h = juce::jmax(1, (int)std::lround(r.getHeight() * density));
    juce::Image out(feather > 0.0f ? juce::Image::ARGB : juce::Image::RGB, w, h, true, juce::SoftwareImageType());
    if (!src.im.isValid()) return out;
    const int sw = src.im.getWidth(), sh = src.im.getHeight();
    const auto tx = taps(w, (double)r.getX() * src.perUnit, (double)r.getWidth() * src.perUnit / w, sw);
    const auto ty = taps(h, (double)r.getY() * src.perUnit, (double)r.getHeight() * src.perUnit / h, sh);
    const juce::Image::BitmapData in(src.im, juce::Image::BitmapData::readOnly);
    /* across first, a row of the source once: only the rows in use are kept */
    std::vector<std::vector<float>> rows((size_t)ty.n);
    std::vector<int> holds((size_t)ty.n, -1);
    auto row = [&](int y) -> const float * {
        const auto slot = (size_t)(y % ty.n);
        auto &v = rows[slot];
        if (holds[slot] == y) return v.data();
        holds[slot] = y;
        v.resize((size_t)w * 3);
        const juce::uint8 *line = in.getLinePointer(y);
        for (int x = 0; x < w; x++) {
            float a = 0, b = 0, c = 0;
            const juce::uint8 *p = line + tx.first[(size_t)x] * in.pixelStride;
            const float *k = tx.w.data() + x * tx.n;
            for (int j = 0; j < tx.n; j++, p += in.pixelStride) { a += k[j] * p[0]; b += k[j] * p[1]; c += k[j] * p[2]; }
            v[(size_t)x * 3] = a; v[(size_t)x * 3 + 1] = b; v[(size_t)x * 3 + 2] = c;
        }
        return v.data();
    };
    juce::Image::BitmapData dst(out, juce::Image::BitmapData::writeOnly);
    std::vector<float> acc((size_t)w * 3);
    for (int y = 0; y < h; y++) {
        std::fill(acc.begin(), acc.end(), 0.0f);
        for (int j = 0; j < ty.n; j++) {
            const float k = ty.w[(size_t)(y * ty.n + j)];
            if (k == 0.0f) continue;
            const float *s = row(ty.first[(size_t)y] + j);
            for (size_t x = 0; x < acc.size(); x++) acc[x] += k * s[x];
        }
        juce::uint8 *d = dst.getLinePointer(y);
        const float fy = feather > 0.0f ? juce::jlimit(0.0f, 1.0f, (float)juce::jmin(y + 1, h - y) / (feather * density)) : 1.0f;
        for (int x = 0; x < w; x++, d += dst.pixelStride) {
            const float *v = acc.data() + x * 3;
            if (feather > 0.0f) {
                const float fx = juce::jlimit(0.0f, 1.0f, (float)juce::jmin(x + 1, w - x) / (feather * density)), a = fx * fy;
                auto part = [a](float c) { return (juce::uint8)juce::jlimit(0.0f, 255.0f * a, c * a + 0.5f); };
                /* (the order of a pixel's bytes is not the same for the two kinds of image on every system) */
                reinterpret_cast<juce::PixelARGB *>(d)->setARGB((juce::uint8)(a * 255.0f + 0.5f), part(v[juce::PixelRGB::indexR]),
                                                                part(v[juce::PixelRGB::indexG]), part(v[juce::PixelRGB::indexB]));
            } else
                for (int c = 0; c < 3; c++) d[c] = (juce::uint8)juce::jlimit(0.0f, 255.0f, v[c] + 0.5f);
        }
    }
    return out;
}
