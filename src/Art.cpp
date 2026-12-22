/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (KIRRE) */
#include "Art.h"
#include <cmath>
#include <map>
#include <thread>

using juce::Colour;
using juce::Image;

namespace {
constexpr float PI = 3.14159265f;

inline juce::uint32 hash2(int x, int y, juce::uint32 seed)
{
    juce::uint32 h = (juce::uint32)x * 374761393u + (juce::uint32)y * 668265263u + seed * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}
inline float hf(juce::uint32 h) { return (float)(h & 0xffffff) / 16777216.0f; }
float vnoise(float x, float y, juce::uint32 seed)
{
    int xi = (int)std::floor(x), yi = (int)std::floor(y);
    float fx = x - (float)xi, fy = y - (float)yi;
    fx = fx * fx * (3.0f - 2.0f * fx); fy = fy * fy * (3.0f - 2.0f * fy);
    float a = hf(hash2(xi, yi, seed)), b = hf(hash2(xi + 1, yi, seed)), c = hf(hash2(xi, yi + 1, seed)), d = hf(hash2(xi + 1, yi + 1, seed));
    return a + (b - a) * fx + (c - a) * fy + (a - b - c + d) * fx * fy;
}
inline float smooth(float a, float b, float x) { float t = juce::jlimit(0.0f, 1.0f, (x - a) / (b - a)); return t * t * (3 - 2 * t); }
inline juce::uint8 c8(float v) { return (juce::uint8)juce::jlimit(0, 255, (int)std::lround(v)); }

struct Rng {
    juce::uint32 s;
    explicit Rng(juce::uint32 seed) : s(seed | 1u) {}
    float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float)(s >> 8) / 16777216.0f; }
    float bi() { return next() * 2.0f - 1.0f; }
};

std::map<juce::uint64, Image> &cache() { static std::map<juce::uint64, Image> c; return c; }
} // namespace

namespace kr_art {

static Colour kr_theme_fir(float shade)
{
    /* fir needles: deep green, some lighter, a few blue-ish */
    if (shade < 0.55f) return Colour(0xff1d4529).interpolatedWith(Colour(0xff13301c), shade);
    if (shade < 0.85f) return Colour(0xff2c6239);
    return Colour(0xff3d6e5a);
}

void releaseCaches() { cache().clear(); }

/* -------------------------------------------------------------------------------- the coat --- */
/* the lamp: over the panel's top right, a little in front of it; the eye: in front of the middle */
const Light LAMP = { 600.0f, -200.0f, 1300.0f, 1270.0f, 1300.0f, 2600.0f };   /* (a desk lamp up on the left, near: its reflection shows, in places) */

namespace {
struct V3 { float x, y, z; };
inline V3 norm3(V3 a) { float l = std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z); return { a.x / l, a.y / l, a.z / l }; }
inline float dot3(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

/* the coat's height at a point (units): orange peel in three sizes - the finest only shows close up */
inline float peel(float fx, float fy, juce::uint32 seed)
{
    return 0.55f * vnoise(fx * 1.3f, fy * 1.3f, seed) + 0.3f * vnoise(fx * 3.1f, fy * 3.1f, seed + 11)
         + 0.15f * vnoise(fx * 7.3f, fy * 7.3f, seed + 17);
}
}

Image paint(int w, int h, float scale, Colour base, juce::uint32 seed, Light L,
            const std::vector<juce::Rectangle<float>> &wear, const std::vector<Print> &prints, const std::atomic<bool> *abort,
            float grain, float flake, juce::Rectangle<float> part, const std::vector<Zone> *zones)
{
    /* (part: only that piece of the w x h coat, at this scale - the same grain, oil and dust as the whole has there) */
    const float px0 = part.isEmpty() ? 0.0f : part.getX(), py0 = part.isEmpty() ? 0.0f : part.getY();
    const int fullW = w, fullH = h;
    if (!part.isEmpty()) { w = (int)std::ceil(part.getWidth()); h = (int)std::ceil(part.getHeight()); }
    const int W = (int)std::lround((float)w * scale), H = (int)std::lround((float)h * scale);
    Image img(Image::RGB, W, H, false, juce::SoftwareImageType());
    const float br = base.getFloatRed() * 255, bg = base.getFloatGreen() * 255, bb = base.getFloatBlue() * 255;
    const V3 lampP = { L.lx, L.ly, L.lz }, eyeP = { L.vx, L.vy, L.vz };
    const float lampD0 = std::sqrt(L.lz * L.lz);
    /* the rows in bands, one band per core */
    int threads = juce::jlimit(1, 16, (int)std::thread::hardware_concurrency());
    std::vector<std::vector<juce::PixelRGB>> out((size_t)threads);
    auto band = [&](int t) {
        int y0 = H * t / threads, y1 = H * (t + 1) / threads;
        auto &px = out[(size_t)t];
        px.resize((size_t)W * (size_t)(y1 - y0));
        const float e = 0.5f / scale;                      /* (the step for the slope: half a pixel) */
        for (int y = y0; y < y1; y++) {
            if (abort && abort->load()) return;
            for (int x = 0; x < W; x++) {
                float fx = px0 + ((float)x + 0.5f) / scale, fy = py0 + ((float)y + 0.5f) / scale;
                /* how much hands polished it here (the grain flattened, a little gloss) */
                float pol = 0;
                for (auto &r : wear) {
                    if (fx < r.getX() - 40 || fx > r.getRight() + 40 || fy < r.getY() - 40 || fy > r.getBottom() + 40) continue;
                    float dx = std::max({ r.getX() - fx, 0.0f, fx - r.getRight() }), dy = std::max({ r.getY() - fy, 0.0f, fy - r.getBottom() });
                    pol = std::max(pol, 1.0f - smooth(0.0f, 40.0f, std::sqrt(dx * dx + dy * dy)));
                }
                if (pol > 0) pol *= 0.5f * vnoise(fx * 0.05f, fy * 0.05f, seed + 5) + 0.25f * vnoise(fx * 0.2f, fy * 0.2f, seed + 6);
                /* printed here? (a rounded box; its edge soft by half a pixel) */
                float zin = 0.0f; const Zone *zone = nullptr;
                if (zones)
                    for (auto &z : *zones) {
                        float hx2 = z.r.getWidth() * 0.5f - z.radius, hy2 = z.r.getHeight() * 0.5f - z.radius;
                        float qx = std::abs(fx - z.r.getCentreX()) - hx2, qy = std::abs(fy - z.r.getCentreY()) - hy2;
                        float ox = std::max(qx, 0.0f), oy = std::max(qy, 0.0f);
                        float dist = std::sqrt(ox * ox + oy * oy) + std::min(std::max(qx, qy), 0.0f) - z.radius;
                        if (dist < e) { zin = juce::jlimit(0.0f, 1.0f, 0.5f - dist / (2.0f * e)); zone = &z; break; }
                    }
                float amp = 0.055f * grain * (1.0f - 0.65f * pol);
                float h0 = peel(fx, fy, seed);
                float hx = (peel(fx + e, fy, seed) - h0) / e, hy = (peel(fx, fy + e, seed) - h0) / e;
                V3 n = norm3({ -hx * amp, -hy * amp, 1.0f });
                /* the coat's gloss: smoother in places (the lamp's reflection shows only there), oil where fingers were */
                /* (the noise turned against the grid, three sizes: no blocks, no edges - a coat is smoother here and there) */
                float gu = fx * 0.8f + fy * 0.6f, gv = -fx * 0.6f + fy * 0.8f;
                float gloss = 0.5f * vnoise(gu * 0.012f, gv * 0.017f, seed + 21) + 0.3f * vnoise(gu * 0.031f + 7.3f, gv * 0.029f, seed + 22)
                            + 0.2f * vnoise(gu * 0.083f, gv * 0.077f + 3.1f, seed + 23);
                gloss = 0.42f + 0.22f * smooth(0.25f, 0.8f, gloss) + 0.45f * pol;   /* (satin: even, a little smoother here and there) */
                /* (the ink is smooth and even: its sheen a soft, steady reflection - no clouds in it) */
                if (zone) gloss = (gloss + (0.5f - gloss) * 0.85f * zin) * (1.0f + (zone->gloss - 1.0f) * zin);
                float oil = 0, dark = 0;
                for (auto &pr : prints) {
                    float dx = fx - pr.at.x, dy = fy - pr.at.y;
                    if (dx * dx + dy * dy > pr.size * pr.size * 2.2f) continue;
                    float ca = std::cos(pr.angle), sa = std::sin(pr.angle);
                    float u = (dx * ca + dy * sa) / pr.size, v = (-dx * sa + dy * ca) / (pr.size * 1.3f);
                    float rr = u * u + v * v;
                    if (rr > 1.2f) continue;
                    float m = (1.0f - smooth(0.55f, 1.15f, rr)) * (0.6f + 0.4f * vnoise(fx * 0.4f, fy * 0.4f, pr.seed));
                    float rad = std::sqrt(u * u + v * v * 0.8f) * pr.size;
                    float ridge = 0.5f + 0.5f * std::sin(rad * 12.0f + 1.2f * vnoise(fx * 0.6f, fy * 0.6f, pr.seed + 1) + std::atan2(v, u) * 0.3f);
                    oil = std::max(oil, m * ridge);
                    dark = std::max(dark, m * 0.03f);
                }
                /* the light */
                V3 p = { fx, fy, 0 };
                V3 toL = { lampP.x - p.x, lampP.y - p.y, lampP.z };
                float dist = std::sqrt(dot3(toL, toL));
                V3 l = { toL.x / dist, toL.y / dist, toL.z / dist };
                V3 v = norm3({ eyeP.x - p.x, eyeP.y - p.y, eyeP.z });
                V3 hv = norm3({ l.x + v.x, l.y + v.y, l.z + v.z });
                float att = (lampD0 * lampD0) / (dist * dist) * 0.65f + 0.35f;    /* (and the room's light) */
                float diff = std::max(0.0f, dot3(n, l));
                float nh = std::max(0.0f, dot3(n, hv));
                float shin = 18.0f + 90.0f * gloss + 300.0f * oil;
                float spec = (0.04f + 0.2f * gloss * gloss + 0.5f * oil) * std::pow(nh, shin) * att + 0.05f * std::pow(nh, 7.0f) * att
                           + 0.16f * gloss * gloss * std::pow(nh, 40.0f) * att;   /* (the lamp's broad sheen: where the coat is smoother) */
                float slow = (vnoise(fx * 0.006f, fy * 0.006f, seed + 3) - 0.5f) * 0.05f;
                float k = (0.6f + 0.5f * diff * att) * (1.0f + slow - dark) + (h0 - 0.5f) * 0.04f;
                /* the metallic flake in the lacquer: each speck tilted its own way, a few catch the lamp */
                if (flake > 0.0f && zin < 0.99f) {
                    int cx = (int)std::floor(fx * 1.6f), cy = (int)std::floor(fy * 1.6f);
                    juce::uint32 hh = hash2(cx, cy, seed + 77);
                    float tx = (hf(hh) - 0.5f) * 0.9f, ty = (hf(hh * 2654435761u) - 0.5f) * 0.9f;
                    V3 nf = norm3({ n.x + tx, n.y + ty, n.z });
                    float fl = std::max(0.0f, dot3(nf, hv));
                    spec += (1.0f - zin) * flake * (0.25f + 0.75f * gloss) * std::pow(fl, 90.0f) * att * 0.9f;
                    k += (1.0f - zin) * flake * (hf(hh * 7u) - 0.5f) * 0.05f;
                }
                float s255 = spec * 255.0f;
                px[(size_t)(y - y0) * (size_t)W + (size_t)x] = juce::PixelRGB();
                auto &q = px[(size_t)(y - y0) * (size_t)W + (size_t)x];
                float cr = br, cg = bg, cb = bb;
                if (zone) {
                    float a = zin * zone->c.getFloatAlpha();
                    cr += (zone->c.getFloatRed() * 255 - cr) * a; cg += (zone->c.getFloatGreen() * 255 - cg) * a; cb += (zone->c.getFloatBlue() * 255 - cb) * a;
                }
                q.setARGB(255, c8(cr * k + s255), c8(cg * k + s255 * 0.96f), c8(cb * k + s255 * 0.88f));   /* (a warm lamp) */
            }
        }
    };
    std::vector<std::thread> pool;
    for (int t = 1; t < threads; t++) pool.emplace_back(band, t);
    band(0);
    for (auto &th : pool) th.join();
    if (abort && abort->load()) return {};
    {
        juce::Image::BitmapData bd(img, juce::Image::BitmapData::writeOnly);
        for (int t = 0; t < threads; t++) {
            int y0 = H * t / threads, y1 = H * (t + 1) / threads;
            for (int y = y0; y < y1; y++)
                for (int x = 0; x < W; x++) {
                    auto &q = out[(size_t)t][(size_t)(y - y0) * (size_t)W + (size_t)x];
                    bd.setPixelColour(x, y, Colour(q.getRed(), q.getGreen(), q.getBlue()));
                }
        }
    }
    /* dust: specks, lint, a hair or two; brighter where the lamp catches them; under the controls (drawn later) */
    {
        juce::Graphics g(img);
        g.addTransform(juce::AffineTransform::translation(-px0, -py0).scaled(scale));
        Rng r(seed * 31u + 7u);
        const float dustShow = juce::jlimit(0.3f, 1.0f, base.getPerceivedBrightness() * 1.1f);
        int n = fullW * fullH / 2400;
        for (int k = 0; k < n; k++) {
            float x = r.next() * (float)fullW, y = r.next() * (float)fullH, s = 0.2f + r.next() * r.next() * 1.0f;
            float d2 = (x - L.lx) * (x - L.lx) + (y - L.ly) * (y - L.ly);
            float lit = 0.5f + 0.5f * std::exp(-d2 / (900.0f * 900.0f));
            /* (on a dark coat the same dust shows more: less of it shows) */
            g.setColour(Colour::greyLevel(0.55f + 0.35f * r.next()).withAlpha(((0.14f + 0.32f * r.next()) * lit + 0.05f) * dustShow));
            g.fillEllipse(x, y, s, s * (0.7f + 0.5f * r.next()));
        }
        for (int k = 0; k < n / 40; k++) {
            float x = r.next() * (float)fullW, y = r.next() * (float)fullH, a = r.next() * 2 * PI, len = 3.0f + r.next() * 9.0f;
            juce::Path p;
            p.startNewSubPath(x, y);
            p.quadraticTo(x + std::cos(a) * len * 0.5f + r.bi() * 2, y + std::sin(a) * len * 0.5f + r.bi() * 2,
                          x + std::cos(a + r.bi() * 0.6f) * len, y + std::sin(a + r.bi() * 0.6f) * len);
            g.setColour(Colour::greyLevel(0.7f).withAlpha((0.14f + 0.14f * r.next()) * dustShow));
            g.strokePath(p, juce::PathStrokeType(0.18f + 0.15f * r.next()));
        }
    }
    return img;
}

void roomLight(juce::Graphics &g, juce::Rectangle<float> area, Light L)
{
    /* daylight from a window up and to the left: the face a touch brighter there, a touch darker at the far corner -
       no spot, no glow; the reflections are the coat's own */
    juce::ColourGradient fall(Colour(0x0cfffdf6), area.getX(), area.getY(), Colour(0x2a000000), area.getRight(), area.getBottom(), false);
    fall.addColour(0.45, Colour(0x00000000));
    g.setGradientFill(fall); g.fillRect(area);
    (void)L;
}

/* ----------------------------------------------------------------------- hardware details --- */
void screw(juce::Graphics &g, juce::Point<float> c, float r, juce::uint32 seed, bool black)
{
    Rng rn(seed);
    g.setColour(Colour(0x90000000)); g.fillEllipse(c.x - r - 0.6f, c.y - r + 0.9f, r * 2 + 1.2f, r * 2 + 1.2f);
    juce::ColourGradient body(Colour(black ? 0xff4a4b4e : 0xffc9cbcd), c.x + r * 0.5f, c.y - r * 0.6f,
                              Colour(black ? 0xff0c0c0d : 0xff4a4c50), c.x - r * 0.6f, c.y + r * 0.8f, true);
    g.setGradientFill(body); g.fillEllipse(c.x - r, c.y - r, r * 2, r * 2);
    g.setColour(Colour(0x60000000)); g.drawEllipse(c.x - r, c.y - r, r * 2, r * 2, 0.6f);
    float a = rn.next() * PI;
    for (int k = 0; k < 2; k++) {
        float aa = a + (float)k * PI * 0.5f, sx = std::cos(aa) * r * 0.62f, sy = std::sin(aa) * r * 0.62f;
        g.setColour(Colour(0xe0050506)); g.drawLine(c.x - sx, c.y - sy, c.x + sx, c.y + sy, r * 0.28f);
        g.setColour(Colour(black ? 0x30ffffff : 0x40ffffff)); g.drawLine(c.x - sx + 0.3f, c.y - sy + 0.4f, c.x + sx + 0.3f, c.y + sy + 0.4f, r * 0.08f);
    }
    /* the lamp on its dome, a little; a scratch now and then */
    g.setColour(Colour(0x38fff6e8)); g.fillEllipse(c.x + r * 0.1f, c.y - r * 0.75f, r * 0.6f, r * 0.35f);
    if (rn.next() > 0.5f) {
        g.setColour(Colour(0x30ffffff));
        float a2 = rn.next() * 2 * PI;
        g.drawLine(c.x + std::cos(a2) * r * 0.3f, c.y + std::sin(a2) * r * 0.3f, c.x + std::cos(a2) * r * 0.9f, c.y + std::sin(a2) * r * 0.9f, 0.3f);
    }
}

void recess(juce::Graphics &g, juce::Rectangle<float> r, float corner, float depth)
{
    for (int i = 0; i < 6; i++) {
        float t = (float)i / 5.0f;
        g.setColour(Colour::fromFloatRGBA(0, 0, 0, 0.16f * (1.0f - t)));
        g.drawRoundedRectangle(r.expanded(depth * t * 0.6f).translated(0, -depth * 0.25f * (1 - t)), corner + depth * t * 0.5f, 1.0f);
    }
    g.setColour(Colour(0x22ffffff));
    g.drawLine(r.getX() + corner, r.getBottom() + 0.8f, r.getRight() - corner, r.getBottom() + 0.8f, 0.8f);
}

void jack(juce::Graphics &g, juce::Point<float> c, float r)
{
    juce::ColourGradient nut(Colour(0xffe2e3e5), c.x + r * 0.4f, c.y - r * 0.6f, Colour(0xff55575b), c.x - r * 0.5f, c.y + r * 0.7f, true);
    g.setColour(Colour(0x80000000)); g.fillEllipse(c.x - r - 1.5f, c.y - r + 2.0f, r * 2 + 3, r * 2 + 3);
    juce::Path hex;
    for (int i = 0; i < 6; i++) {
        float a = PI / 6 + (float)i * PI / 3;
        juce::Point<float> p(c.x + std::cos(a) * r, c.y + std::sin(a) * r);
        if (i == 0) hex.startNewSubPath(p); else hex.lineTo(p);
    }
    hex.closeSubPath();
    g.setGradientFill(nut); g.fillPath(hex);
    g.setColour(Colour(0x60000000)); g.strokePath(hex, juce::PathStrokeType(0.6f));
    /* the chrome sleeve, the hole */
    float s = r * 0.72f;
    juce::ColourGradient sl(Colour(0xfff2f2f3), c.x + s * 0.5f, c.y - s * 0.5f, Colour(0xff6a6c70), c.x - s * 0.6f, c.y + s * 0.6f, true);
    g.setGradientFill(sl); g.fillEllipse(c.x - s, c.y - s, s * 2, s * 2);
    float h = r * 0.46f;
    g.setColour(Colour(0xff0b0b0c)); g.fillEllipse(c.x - h, c.y - h, h * 2, h * 2);
    g.setColour(Colour(0x30ffffff)); g.drawEllipse(c.x - h, c.y - h, h * 2, h * 2, 0.6f);
}

void led(juce::Graphics &g, juce::Point<float> c, float r, Colour col, float on)
{
    on = juce::jlimit(0.0f, 1.0f, on);
    if (on > 0.02f) {
        juce::ColourGradient glow(col.withAlpha(0.5f * on), c.x, c.y, col.withAlpha(0.0f), c.x + r * 2.9f, c.y, true);
        g.setGradientFill(glow); g.fillEllipse(c.x - r * 2.9f, c.y - r * 2.9f, r * 5.8f, r * 5.8f);
    }
    g.setColour(Colour(0xc0000000)); g.fillEllipse(c.x - r - 0.8f, c.y - r - 0.6f, r * 2 + 1.6f, r * 2 + 1.6f);
    Colour off = col.withMultipliedBrightness(0.28f).withMultipliedSaturation(0.7f);
    Colour lit = off.interpolatedWith(col.brighter(0.25f), on);
    juce::ColourGradient body(lit.brighter(0.3f), c.x + r * 0.3f, c.y - r * 0.4f, lit.darker(0.5f), c.x - r * 0.5f, c.y + r * 0.7f, true);
    g.setGradientFill(body); g.fillEllipse(c.x - r, c.y - r, r * 2, r * 2);
    g.setColour(Colour(0x90ffffff).withAlpha(0.35f + 0.4f * on));
    g.fillEllipse(c.x + r * 0.05f, c.y - r * 0.62f, r * 0.55f, r * 0.4f);
}

void scratch(juce::Graphics &g, juce::Point<float> a, float angle, float length, float bend, float deep, juce::uint32 seed)
{
    Rng rn(seed);
    /* the line: never quite straight - it skips where the tool lifted, it wavers */
    const int N = std::max(8, (int)(length / 1.5f));
    std::vector<juce::Point<float>> pts;
    float ca = std::cos(angle), sa = std::sin(angle);
    for (int i = 0; i <= N; i++) {
        float t = (float)i / (float)N;
        float off = bend * 4.0f * t * (1 - t) * length * 0.15f + 0.35f * vnoise(t * 9.0f, 0.5f, seed) - 0.17f;
        pts.push_back({ a.x + ca * t * length - sa * off, a.y + sa * t * length + ca * off });
    }
    for (int pass = 0; pass < 3; pass++)
        for (int i = 0; i < N; i++) {
            float t = (float)i / (float)N;
            /* deepest in its middle, fading at both ends; gaps where it skipped */
            float w = std::sin(t * PI);
            w = std::pow(w, 0.6f) * (0.35f + 0.65f * vnoise(t * 6.0f, 1.5f, seed + 7));
            if (vnoise(t * 14.0f, 3.0f, seed + 9) < 0.22f) continue;
            float d = deep * w;
            if (d < 0.03f) continue;
            if (pass == 0) { g.setColour(Colour::fromFloatRGBA(0, 0, 0, 0.35f * d)); g.drawLine(pts[(size_t)i].x - 0.4f, pts[(size_t)i].y + 0.6f, pts[(size_t)i + 1].x - 0.4f, pts[(size_t)i + 1].y + 0.6f, 0.4f + 1.1f * d); }
            else if (pass == 1) { g.setColour(Colour(0xff9da1a7).withAlpha(0.25f + 0.6f * d)); g.drawLine(juce::Line<float>(pts[(size_t)i], pts[(size_t)i + 1]), 0.25f + 0.7f * d); }
            else if (d > 0.4f && rn.next() > 0.35f) { g.setColour(Colour(0xfff4f2ee).withAlpha(0.25f * d)); g.drawLine(juce::Line<float>(pts[(size_t)i], pts[(size_t)i + 1]), 0.2f); }
        }
    /* a few hairlines beside it (the same knock) */
    for (int k = 0; k < 2; k++) {
        float t0 = 0.2f + 0.5f * rn.next(), off = (rn.next() > 0.5f ? 1.0f : -1.0f) * (1.5f + rn.next() * 2.0f);
        juce::Point<float> p0(a.x + ca * t0 * length - sa * off, a.y + sa * t0 * length + ca * off);
        float l2 = length * (0.1f + 0.2f * rn.next());
        g.setColour(Colour(0xff9da1a7).withAlpha(0.15f + 0.15f * deep));
        g.drawLine(p0.x, p0.y, p0.x + ca * l2, p0.y + sa * l2, 0.2f);
    }
}

void chip(juce::Graphics &g, juce::Rectangle<float> r, int corner, juce::uint32 seed)
{
    /* the outline: from the corner, a ragged edge (paint flakes off in bites) */
    float cx = corner & 1 ? r.getRight() : r.getX(), cy = corner & 2 ? r.getBottom() : r.getY();
    float sx = corner & 1 ? -1.0f : 1.0f, sy = corner & 2 ? -1.0f : 1.0f;
    juce::Path p;
    p.startNewSubPath(cx, cy);
    const int N = 48;
    for (int i = 0; i <= N; i++) {
        float a = (float)i / (float)N * PI * 0.5f;
        /* (big, soft bites, a little jagged only at their rims) */
        float rr = (0.6f + 0.4f * vnoise((float)i * 0.12f, 0.3f, seed)) * (0.93f + 0.07f * vnoise((float)i * 0.9f, 2.1f, seed + 3));
        p.lineTo(cx + sx * std::cos(a) * r.getWidth() * rr, cy + sy * std::sin(a) * r.getHeight() * rr);
    }
    p.closeSubPath();
    juce::Graphics::ScopedSaveState clipToPanel(g);
    g.reduceClipRegion(r.toNearestInt());
    /* the paint's broken edge: raised, light on the lamp side; under it the bare metal, brushed and dull */
    g.setColour(Colour(0x70000000)); g.strokePath(p, juce::PathStrokeType(1.6f));
    juce::Graphics::ScopedSaveState ss(g);
    g.reduceClipRegion(p);
    juce::ColourGradient al(Colour(0xffa9acb0), r.getRight(), r.getY(), Colour(0xff5d6064), r.getX(), r.getBottom(), false);
    g.setGradientFill(al); g.fillRect(r.expanded(2));
    Rng rn(seed);
    for (int k = 0; k < 60; k++) {
        float y = r.getY() + rn.next() * r.getHeight();
        g.setColour(rn.next() > 0.5f ? Colour(0x22ffffff) : Colour(0x20000000));
        g.drawLine(r.getX(), y, r.getRight(), y + rn.bi() * 0.8f, 0.3f);
    }
    /* grime worked into it, a little oxidised */
    for (int k = 0; k < 30; k++) {
        float x = r.getX() + rn.next() * r.getWidth(), y = r.getY() + rn.next() * r.getHeight(), s = 0.5f + rn.next() * 2.5f;
        g.setColour(Colour(0xff2b2a27).withAlpha(0.15f + 0.25f * rn.next())); g.fillEllipse(x, y, s, s * 0.7f);
    }
    g.setColour(Colour(0x60e8e6e0)); g.strokePath(p, juce::PathStrokeType(0.6f), juce::AffineTransform::translation(0.5f, -0.6f));
}

void glassScratch(juce::Graphics &g, juce::Point<float> a, juce::Point<float> b, float bend, juce::uint32 seed)
{
    const int N = 60;
    juce::Point<float> n(-(b.y - a.y), b.x - a.x);
    float len = n.getDistanceFromOrigin();
    n = n / len;
    for (int i = 0; i < N; i++) {
        float t0 = (float)i / N, t1 = (float)(i + 1) / N;
        auto at = [&](float t) { float o = bend * 4.0f * t * (1 - t) * len * 0.1f + 0.3f * (vnoise(t * 11.0f, 0.2f, seed) - 0.5f); return a + (b - a) * t + n * o; };
        /* glass shows a scratch only where it throws the light back: brighter in a stretch, all but gone elsewhere */
        float catchL = std::pow(std::max(0.0f, std::sin((t0 * 1.6f + 0.15f) * PI)), 3.0f) * (0.5f + 0.5f * vnoise(t0 * 8.0f, 1.0f, seed + 2));
        if (vnoise(t0 * 18.0f, 4.0f, seed + 5) < 0.18f) continue;
        g.setColour(Colour(0xffeef4ff).withAlpha(0.05f + 0.5f * catchL));
        g.drawLine(juce::Line<float>(at(t0), at(t1)), 0.35f + 0.25f * catchL);
        if (catchL > 0.5f) { g.setColour(Colour(0xffeef4ff).withAlpha(0.08f * catchL)); g.drawLine(juce::Line<float>(at(t0), at(t1)), 2.2f); }
    }
}

/* ------------------------------------------------------------------------------------- knobs --- */
Image knob(float d, juce::uint32 seed, float scale)
{
    juce::uint64 key = (6ull << 60) ^ ((juce::uint64)(int)(scale * 4) << 52) ^ ((juce::uint64)(int)(d * 10) << 32) ^ seed;
    auto it = cache().find(key);
    if (it != cache().end()) return it->second;
    Rng rn(seed);
    float size = d + 30.0f;
    Image img(Image::ARGB, (int)(size * scale), (int)(size * scale), true, juce::SoftwareImageType());
    juce::Graphics g(img);
    g.addTransform(juce::AffineTransform::scale(scale));
    float c = size * 0.5f, R = d * 0.5f;
    for (int i = 0; i < 8; i++) {
        float t = (float)i / 7.0f;
        g.setColour(Colour::fromFloatRGBA(0, 0, 0, 0.12f * (1 - t)));
        float rr = R + 2.0f + t * 10.0f;
        g.fillEllipse(c - rr - 3.0f, c - rr + 4.0f, rr * 2, rr * 2);
    }
    /* the skirt, knurled; the top: smooth black, a soft dome, the lamp in it in pieces */
    juce::ColourGradient side(Colour(0xff36373a), c + R * 0.6f, c - R * 0.7f, Colour(0xff070708), c - R * 0.6f, c + R * 0.8f, true);
    g.setGradientFill(side); g.fillEllipse(c - R, c - R, R * 2, R * 2);
    for (int k = 0; k < 60; k++) {
        float a = (float)k / 60.0f * 2 * PI;
        float lit = 0.5f + 0.5f * std::cos(a - 0.78f);
        g.setColour(Colour::greyLevel(0.1f + 0.35f * lit * lit).withAlpha(0.7f));
        g.drawLine(c + std::sin(a) * R * 0.86f, c - std::cos(a) * R * 0.86f, c + std::sin(a) * R * 0.99f, c - std::cos(a) * R * 0.99f, 0.8f);
    }
    float T = R * 0.8f;
    g.setColour(Colour(0xff030304)); g.fillEllipse(c - T - 1.0f, c - T, T * 2 + 2.0f, T * 2 + 2.0f);
    /* (no two the same: a shade lighter or darker, a little more worn shine) */
    float tone = 0.9f + 0.22f * rn.next();
    juce::ColourGradient top(Colour(0xff3c3e42).withMultipliedBrightness(tone), c + T * 0.5f, c - T * 0.65f, Colour(0xff0a0a0b), c - T * 0.55f, c + T * 0.75f, true);
    g.setGradientFill(top); g.fillEllipse(c - T, c - T, T * 2, T * 2);
    for (int k = 0; k < 7; k++) {
        float a0 = -0.2f + (float)k * 0.2f, a1 = a0 + 0.12f;
        if (rn.next() < 0.3f) continue;
        juce::Path arc;
        arc.addCentredArc(c, c, T * 0.97f, T * 0.97f, 0, a0, a1, true);
        g.setColour(Colour(0xfffff6e6).withAlpha(0.15f + 0.3f * rn.next()));
        g.strokePath(arc, juce::PathStrokeType(1.2f));
    }
    juce::ColourGradient sheen(Colour(0x30fff8ec), c + T * 0.35f, c - T * 0.45f, Colour(0x00fff8ec), c + T * 0.35f + T * 0.5f, c - T * 0.45f, true);
    g.setGradientFill(sheen); g.fillEllipse(c - T, c - T, T * 2, T * 2);
    cache()[key] = img;
    return img;
}

/* KIRRE's knobs, as the Kyra's: machined cylinders seen from above (a sliver of their side shows below the top, toward
   the eye), bead-blasted aluminium - or black for the few big ones (VALUE, VOLUME, CUTOFF). The top flat, its edge
   chamfered and catching the window's light up on the left; the long soft shadow down and to the right. Each one a
   little different: a shade lighter or warmer, the blasting finer or coarser, now and then a scuff or a fleck. The
   pointer (a black line, white on the black ones) is drawn as it turns. */
Image krKnob(float d, juce::uint32 seed, float scale, bool black, float wear)
{
    wear = juce::jlimit(0.0f, 1.0f, wear);
    juce::uint64 key = (7ull << 60) ^ ((juce::uint64)(int)(scale * 4) << 52) ^ ((juce::uint64)(int)(d * 10) << 32) ^ seed ^ (black ? 0x5u << 28 : 0u)
                     ^ ((juce::uint64)(int)(wear * 20.0f) << 40);
    auto it = cache().find(key);
    if (it != cache().end()) return it->second;
    Rng rn(seed);
    const float size = d + 30.0f;
    const int IW = (int)std::ceil(size * scale);
    Image img(Image::ARGB, IW, IW, true, juce::SoftwareImageType());
    const float c = size * 0.5f, R = d * 0.5f, side = d * 0.19f, ch = juce::jmax(2.2f, d * 0.075f);
    /* the shadow on the panel first (soft, long, away from the lamp: down and to the right) */
    {
        juce::Graphics g(img);
        g.addTransform(juce::AffineTransform::scale(scale));
        for (int i = 0; i < 12; i++) {
            float t = (float)i / 11.0f;
            g.setColour(Colour::fromFloatRGBA(0, 0, 0, 0.10f * (1 - t) * (1 - t)));
            float rr = R + 1.0f + t * 12.0f;
            g.fillEllipse(c - rr + 4.0f + t * 5.0f, c - rr + side + 3.0f + t * 6.0f, rr * 2, rr * 2);
        }
        g.setColour(Colour(0x90000000)); g.fillEllipse(c - R + 1.0f, c - R + side + 1.2f, R * 2, R * 2);
    }
    /* the metal, pixel by pixel, as on the Kyra: a bead-blasted, matt silver cylinder (black for the big ones) - the top
       flat with a softly rounded edge, the wall below it (the eye a little in front). Matt: the lamp gives a broad,
       soft brightness, no shine; the blasting a fine, even grain; each knob a hair lighter or darker */
    const V3 L = norm3({ -0.5f, -0.58f, 0.64f }), E = norm3({ 0.0f, 0.22f, 1.0f });
    const V3 H = norm3({ L.x + E.x, L.y + E.y, L.z + E.z });
    const float base = black ? 0.075f : 0.80f * (0.965f + 0.05f * rn.next());
    const float warm = rn.next() * 0.012f;
    const float edge = juce::jmax(2.2f, d * 0.075f);
    const juce::uint32 ns = seed * 13u + 7u;
    /* where the fingers take it: thumb and forefinger at opposite sides of the rim (each knob its own way) */
    const float grip = rn.next() * 2.0f * PI;
    const int SS = 3;
    juce::Image::BitmapData bd(img, juce::Image::BitmapData::readWrite);
    for (int yy = 0; yy < IW; yy++)
        for (int xx = 0; xx < IW; xx++) {
            float ar = 0, ag = 0, ab = 0, aa = 0;
            for (int sy = 0; sy < SS; sy++)
                for (int sx = 0; sx < SS; sx++) {
                    float x = ((float)xx + ((float)sx + 0.5f) / SS) / scale - c, y = ((float)yy + ((float)sy + 0.5f) / SS) / scale - c;
                    float r = std::sqrt(x * x + y * y);
                    V3 n; float albedo = base, polish = 0.0f;
                    if (wear > 0.0f && r <= R) {
                        /* touched: near the rim, at the fingers, the blasting worn smoother and a little darker (skin) */
                        float ang = std::atan2(y, x);
                        float f1 = std::cos(ang - grip), f2 = std::cos(ang - grip - PI);
                        float at = std::max(std::pow(std::max(0.0f, f1), 6.0f), std::pow(std::max(0.0f, f2), 6.0f));
                        float rimness = smooth(R * 0.45f, R * 0.95f, r);
                        polish = wear * (0.35f * rimness + 0.65f * rimness * at) * (0.7f + 0.3f * vnoise(x * 0.5f, y * 0.5f, ns + 9));
                        albedo *= 1.0f - 0.07f * polish;
                    }
                    if (r <= R) {
                        /* the top; its edge rolls over (a quarter round) */
                        float e = r - (R - edge);
                        if (e > 0) {
                            float t = juce::jlimit(0.0f, 1.0f, e / edge), ang = t * 1.35f;
                            n = norm3({ x / r * std::sin(ang), y / r * std::sin(ang), std::cos(ang) });
                        } else n = { 0, 0, 1 };
                    } else {
                        float yw = y - side, rw = std::sqrt(x * x + yw * yw);
                        if (y < 0 || rw > R || std::abs(x) > R) continue;
                        float nx = x / R;
                        n = norm3({ nx, std::sqrt(std::max(0.0f, 1.0f - nx * nx)), 0.12f });
                        albedo *= black ? 1.0f : 0.9f;
                    }
                    float diff = std::max(0.0f, dot3(n, L));
                    float nh = std::max(0.0f, dot3(n, H));
                    /* matt: a broad sheen only (black: a little more, it is smoother) */
                    float spec = black ? 0.16f * std::pow(nh, 24.0f) + 0.05f * std::pow(nh, 4.0f) : 0.09f * std::pow(nh, 10.0f) + 0.03f * std::pow(nh, 60.0f);
                    spec += polish * (black ? 0.35f : 0.28f) * std::pow(nh, 18.0f);      /* (worn smooth: it shines a little there) */
                    /* the blasting: fine grain, a few slightly darker specks */
                    float grain = (1.0f - 0.7f * polish) * (hf(hash2((int)std::floor(x * 3.0f * scale), (int)std::floor(y * 3.0f * scale), ns)) - 0.5f) * (black ? 0.025f : 0.045f)
                                + (vnoise(x * 0.35f, y * 0.35f, ns + 2) - 0.5f) * (black ? 0.008f : 0.012f);
                    float amb = black ? 0.55f : 0.42f;
                    /* (the lamp falls off across the top: a gentle gradient, no line) */
                    float fall = 1.0f + 0.07f * (-x - y) / R;
                    float v = albedo * (amb + 0.62f * diff) * fall + spec + grain;
                    v = v * (1.0f - 0.03f) + 0.015f;
                    ar += v * (0.985f + warm); ag += v * 0.995f; ab += v * (1.0f - warm * 0.6f + 0.022f); aa += 1.0f;
                }
            if (aa <= 0.0f) continue;
            const float n = (float)(SS * SS), cov = aa / n;
            auto px = bd.getPixelColour(xx, yy);
            float pr = px.getFloatRed(), pg = px.getFloatGreen(), pb = px.getFloatBlue(), pa = px.getFloatAlpha();
            float mr = juce::jlimit(0.0f, 1.0f, ar / aa), mg = juce::jlimit(0.0f, 1.0f, ag / aa), mb = juce::jlimit(0.0f, 1.0f, ab / aa);
            float oa = cov + pa * (1.0f - cov);
            auto mix = [&](float m, float p) { return oa > 0 ? (m * cov + p * pa * (1.0f - cov)) / oa : 0.0f; };
            bd.setPixelColour(xx, yy, Colour::fromFloatRGBA(mix(mr, pr), mix(mg, pg), mix(mb, pb), oa));
        }
    /* ten years: nicks in the rim where it was knocked, fine scuffs on the top, dust on the ones nobody turns (on the
       top and gathered round the foot), grime at the foot of the busy ones */
    {
        juce::Graphics g(img);
        g.addTransform(juce::AffineTransform::scale(scale));
        const float dust = (1.0f - wear) * (1.0f - wear);
        const int nicks = (int)(wear * 4.0f + rn.next() * 1.5f);
        for (int q = 0; q < nicks; q++) {
            float a = -2.6f + rn.next() * 3.2f, len = 0.15f + rn.next() * 0.25f;
            juce::Path arc; arc.addCentredArc(c, c, R - 0.8f, R - 0.8f, 0, a, a + len, true);
            g.setColour(black ? Colour(0x50ffffff) : Colour(0x70ffffff)); g.strokePath(arc, juce::PathStrokeType(0.9f));
            g.setColour(Colour(0x40000000)); g.strokePath(arc, juce::PathStrokeType(0.5f), juce::AffineTransform::translation(0.4f, 0.6f));
        }
        for (int q = 0; q < (int)(wear * 7.0f); q++) {
            float a = rn.next() * 2 * PI, dd = R * (0.2f + 0.6f * rn.next()), l = 1.5f + rn.next() * 4.0f, b = a + 1.4f + rn.bi() * 0.3f;
            g.setColour(black ? Colour(0x22ffffff) : Colour(0x1c000000));
            g.drawLine(c + std::cos(a) * dd, c + std::sin(a) * dd, c + std::cos(a) * dd + std::cos(b) * l, c + std::sin(a) * dd + std::sin(b) * l, 0.35f);
        }
        for (int q = 0; q < (int)(2.0f + dust * 46.0f); q++) {
            float rr = std::sqrt(rn.next()) * R * 0.92f, a = rn.next() * 2 * PI, sz = 0.35f + rn.next() * rn.next() * 1.1f;
            g.setColour(Colour::greyLevel(0.78f + 0.15f * rn.next()).withAlpha(0.35f + 0.4f * rn.next()));
            g.fillEllipse(c + std::cos(a) * rr, c + std::sin(a) * rr, sz, sz * 0.8f);
        }
        if (dust > 0.4f && rn.next() > 0.4f) {
            /* a fibre of lint across its top */
            float a = rn.next() * 2 * PI, dd = R * rn.next() * 0.5f;
            juce::Path p; float x0 = c + std::cos(a) * dd, y0 = c + std::sin(a) * dd;
            p.startNewSubPath(x0, y0); p.quadraticTo(x0 + 3 + rn.bi() * 2, y0 + rn.bi() * 3, x0 + 5 + rn.bi() * 3, y0 + rn.bi() * 4);
            g.setColour(Colour(0x60d8d4cc)); g.strokePath(p, juce::PathStrokeType(0.25f));
        }
        /* round its foot, on the panel: dust (still ones) or grime (busy ones) where it meets the surface */
        for (int q = 0; q < 40; q++) {
            float a = 0.3f + rn.next() * 2.6f, rr = R + 0.5f + rn.next() * 2.5f;
            float gx = c + std::cos(a) * rr, gy = c + side + std::sin(a) * rr;
            if (rn.next() < dust) { g.setColour(Colour::greyLevel(0.7f).withAlpha(0.25f + 0.3f * rn.next())); g.fillEllipse(gx, gy, 0.8f, 0.7f); }
            else if (rn.next() < wear) { g.setColour(Colour(0xff1e1a14).withAlpha(0.18f + 0.15f * rn.next())); g.fillEllipse(gx, gy, 1.1f, 0.8f); }
        }
        if (rn.next() > 0.55f) {
            float a = rn.next() * 2 * PI, dd = R * (0.3f + 0.45f * rn.next()), l = 2.5f + rn.next() * 5.0f;
            g.setColour(Colour(black ? 0x38ffffff : 0x40000000));
            g.drawLine(c + std::cos(a) * dd, c + std::sin(a) * dd, c + std::cos(a) * dd + l, c + std::sin(a) * dd + l * 0.4f, 0.45f);
        }
        if (rn.next() > 0.6f) {
            float a = rn.next() * 2 * PI, dd = rn.next() * R * 0.8f;
            g.setColour(Colour(0xa0e8e4dc)); g.fillEllipse(c + std::cos(a) * dd, c + std::sin(a) * dd, 0.9f, 0.7f);
        }
        g.setColour(Colour(0x30000000)); g.drawEllipse(c - R, c - R, R * 2, R * 2, 0.5f);
    }
    cache()[key] = img;
    return img;
}

/* ---------------------------------------------------------------------------------- the wood --- */
/* a walnut cheek, seen from above: its long grain down the length, a rounded outer edge, oiled (a soft sheen) */
void wood(juce::Graphics &g, juce::Rectangle<float> r, juce::uint32 seed, bool left)
{
    Rng rn(seed);
    juce::ColourGradient base(Colour(0xff4a2f1c), r.getX(), 0, Colour(0xff6b4428), r.getRight(), 0, false);
    if (!left) base = juce::ColourGradient(Colour(0xff6b4428), r.getX(), 0, Colour(0xff4a2f1c), r.getRight(), 0, false);
    base.addColour(0.5, Colour(0xff5d3b22));
    g.setGradientFill(base); g.fillRect(r);
    juce::Graphics::ScopedSaveState ss(g);
    g.reduceClipRegion(r.toNearestInt());
    /* the grain: lines that wander, some dark (late wood), some a little gold */
    for (int k = 0; k < 70; k++) {
        float x0 = r.getX() + rn.next() * r.getWidth();
        float amp = 1.0f + rn.next() * 5.0f, f = 0.002f + rn.next() * 0.006f, ph = rn.next() * 6.28f;
        bool darkLine = rn.next() < 0.7f;
        juce::Path p;
        for (float y = r.getY(); y <= r.getBottom(); y += 6.0f) {
            float x = x0 + std::sin(y * f + ph) * amp + vnoise(y * 0.01f, (float)k, seed) * 4.0f;
            if (y == r.getY()) p.startNewSubPath(x, y); else p.lineTo(x, y);
        }
        g.setColour(darkLine ? Colour(0xff1e120a).withAlpha(0.12f + 0.25f * rn.next()) : Colour(0xffc08a52).withAlpha(0.06f + 0.1f * rn.next()));
        g.strokePath(p, juce::PathStrokeType(0.5f + rn.next() * (darkLine ? 1.6f : 0.9f)));
    }
    /* a few longer figure streaks (the walnut's darker bands) */
    for (int k = 0; k < 5; k++) {
        float x = r.getX() + rn.next() * r.getWidth(), y = r.getY() + rn.next() * r.getHeight(), l = 120.0f + rn.next() * 360.0f;
        juce::ColourGradient band(Colour(0x00140b05), x, y, Colour(0x30140b05), x, y + l * 0.5f, false);
        band.addColour(1.0, Colour(0x00140b05));
        g.setGradientFill(band); g.fillRoundedRectangle(x - 3.0f - rn.next() * 4.0f, y, 6.0f + rn.next() * 8.0f, l, 4.0f);
    }
    /* pores */
    for (int k = 0; k < (int)(r.getWidth() * r.getHeight() / 90.0f); k++) {
        g.setColour(Colour(0xff120a05).withAlpha(0.15f + 0.25f * rn.next()));
        g.fillRect(r.getX() + rn.next() * r.getWidth(), r.getY() + rn.next() * r.getHeight(), 0.6f, 1.6f + rn.next() * 2.0f);
    }
    /* the oil's sheen (the window up left), the rounded outer edge dark, the joint to the panel */
    juce::ColourGradient sheen(Colour(0x22fff0dc), r.getX(), r.getY(), Colour(0x00fff0dc), r.getX(), r.getY() + r.getHeight() * 0.55f, false);
    g.setGradientFill(sheen); g.fillRect(r);
    float ox = left ? r.getX() : r.getRight() - 14.0f;
    juce::ColourGradient edge(Colour(left ? 0x70000000 : 0x00000000), ox, 0, Colour(left ? 0x00000000 : 0x70000000), ox + 14.0f, 0, false);
    g.setGradientFill(edge); g.fillRect(ox, r.getY(), 14.0f, r.getHeight());
    float jx = left ? r.getRight() - 1.0f : r.getX();
    g.setColour(Colour(0xc0000000)); g.drawLine(jx, r.getY(), jx, r.getBottom(), 2.0f);
    g.setColour(Colour(0x30ffe8d0)); g.drawLine(left ? r.getRight() - 4.0f : r.getX() + 3.0f, r.getY(), left ? r.getRight() - 4.0f : r.getX() + 3.0f, r.getBottom(), 0.8f);
}

/* -------------------------------------------------------------------------- the decoration --- */
/* a fir twig lying on the panel, from a to b: a woody stem, side shoots, needles in tufts (darker underneath, the
   window catching their tips), its soft shadow under it */
void firTwig(juce::Graphics &g, juce::Point<float> a, juce::Point<float> b, float size, juce::uint32 seed)
{
    struct Stroke { juce::Point<float> p0, p1; float w; Colour c; };
    std::vector<Stroke> strokes;
    Rng rn(seed);
    auto branch = [&](juce::Point<float> s0, juce::Point<float> s1, float needleLen, int depth, auto &&self) -> void {
        juce::Point<float> d = s1 - s0;
        float len = d.getDistanceFromOrigin();
        if (len < 4.0f) return;
        juce::Point<float> u = d / len, n(-u.y, u.x);
        /* the stem */
        const int segs = (int)(len / 6.0f) + 1;
        juce::Point<float> prev = s0;
        for (int i = 1; i <= segs; i++) {
            float t = (float)i / (float)segs;
            juce::Point<float> p = s0 + d * t + n * (std::sin(t * 3.1f + (float)depth) * len * 0.02f);
            strokes.push_back({ prev, p, (depth == 0 ? 3.4f : 2.0f) * (1.15f - 0.5f * t), Colour(0xff5a3a22) });
            prev = p;
        }
        /* the needles: both sides, pointing a little forward, shorter toward the tip */
        int count = (int)(len / 2.2f);
        for (int i = 0; i < count; i++) {
            float t = (float)i / (float)count;
            juce::Point<float> p = s0 + d * t + n * (std::sin(t * 3.1f + (float)depth) * len * 0.02f);
            float nl = needleLen * (0.55f + 0.45f * (1.0f - t * 0.7f)) * (0.8f + 0.4f * rn.next());
            for (int sd = -1; sd <= 1; sd += 2) {
                float ang = 0.95f + 0.35f * rn.bi();
                juce::Point<float> dir = u * std::cos(ang) + n * ((float)sd * std::sin(ang));
                float shade = rn.next();
                Colour col = kr_theme_fir(shade);
                strokes.push_back({ p, p + dir * nl, 1.5f + 0.5f * rn.next(), col });
            }
        }
        if (depth < 1) {
            /* side shoots */
            for (int k = 0; k < 4; k++) {
                float t = 0.18f + 0.18f * (float)k + rn.next() * 0.06f;
                float sd = (k & 1) ? 1.0f : -1.0f;
                juce::Point<float> p = s0 + d * t;
                juce::Point<float> dir = (u * 0.72f + n * (sd * 0.7f));
                self(p, p + dir * len * (0.38f - 0.05f * (float)k), needleLen * 0.85f, depth + 1, self);
            }
        }
    };
    branch(a, b, size, 0, branch);
    /* the shadow first (down and to the right of the window), then the twig */
    for (auto &s : strokes) { g.setColour(Colour(0x2a000000)); g.drawLine(s.p0.x + 6.0f, s.p0.y + 8.0f, s.p1.x + 6.0f, s.p1.y + 8.0f, s.w + 2.5f); }
    for (auto &s : strokes) { g.setColour(s.c); g.drawLine(juce::Line<float>(s.p0, s.p1), s.w); }
    /* (the tips that face the window: a little light on them) */
    Rng rl(seed + 3);
    for (auto &s : strokes)
        if (s.w < 2.2f && rl.next() > 0.6f) { g.setColour(Colour(0x40d8f0c8)); g.drawLine(s.p1.x - (s.p1.x - s.p0.x) * 0.35f, s.p1.y - (s.p1.y - s.p0.y) * 0.35f, s.p1.x, s.p1.y, 0.7f); }
}

/* a glass bauble, its gold cap and its thread up to t (where it hangs from) */
void bauble(juce::Graphics &g, juce::Point<float> c, float r, Colour col, juce::Point<float> from, juce::uint32 seed)
{
    Rng rn(seed);
    /* the thread */
    g.setColour(Colour(0xffd8b86a).withAlpha(0.9f));
    juce::Path th; th.startNewSubPath(from); th.quadraticTo((from.x + c.x) * 0.5f + 3.0f, (from.y + c.y - r) * 0.5f, c.x, c.y - r - 4.0f);
    g.setColour(Colour(0x30000000)); g.strokePath(th, juce::PathStrokeType(1.4f), juce::AffineTransform::translation(3.0f, 4.0f));
    g.setColour(Colour(0xffe4c47a)); g.strokePath(th, juce::PathStrokeType(1.0f));
    /* its shadow on the panel */
    for (int i = 0; i < 7; i++) {
        float t = (float)i / 6.0f;
        g.setColour(Colour::fromFloatRGBA(0, 0, 0, 0.12f * (1 - t)));
        float rr = r * (0.9f + 0.5f * t);
        g.fillEllipse(c.x - rr + r * 0.45f, c.y - rr * 0.8f + r * 0.6f, rr * 2, rr * 1.6f);
    }
    /* the glass: lacquered, deep in the colour, the room reflected in it */
    juce::ColourGradient body(col.brighter(0.35f), c.x - r * 0.35f, c.y - r * 0.4f, col.darker(0.75f), c.x + r * 0.8f, c.y + r * 0.9f, true);
    body.addColour(0.55, col);
    g.setGradientFill(body); g.fillEllipse(c.x - r, c.y - r, r * 2, r * 2);
    /* the window in it (a soft, bent rectangle) and the panel's red glow at its bottom */
    juce::Path win;
    win.addRoundedRectangle(c.x - r * 0.55f, c.y - r * 0.62f, r * 0.42f, r * 0.32f, r * 0.1f);
    g.setColour(Colour(0xb0ffffff)); g.fillPath(win, juce::AffineTransform::rotation(-0.35f, c.x - r * 0.35f, c.y - r * 0.45f));
    g.setColour(Colour(0x40ffffff)); g.fillEllipse(c.x - r * 0.62f, c.y - r * 0.7f, r * 0.85f, r * 0.62f);
    juce::ColourGradient glow(Colour(0x00ff3030), c.x, c.y + r * 0.3f, Colour(0x50ff6a50), c.x, c.y + r, false);
    g.setGradientFill(glow); g.fillEllipse(c.x - r * 0.8f, c.y + r * 0.2f, r * 1.6f, r * 0.78f);
    g.setColour(Colour(0x50000000)); g.drawEllipse(c.x - r, c.y - r, r * 2, r * 2, 0.8f);
    /* a fingerprint's dullness on one, a little glitter on another */
    if (rn.next() > 0.5f)
        for (int k = 0; k < 18; k++) {
            float a = rn.next() * 6.28f, dd = rn.next() * r * 0.85f;
            g.setColour(Colour(0xffffffff).withAlpha(0.2f + 0.5f * rn.next()));
            g.fillEllipse(c.x + std::cos(a) * dd, c.y + std::sin(a) * dd, 0.9f, 0.9f);
        }
    /* the cap: gold, ridged */
    juce::Rectangle<float> cap(c.x - r * 0.24f, c.y - r - 3.5f, r * 0.48f, 6.0f);
    juce::ColourGradient cg(Colour(0xfff6dc8a), cap.getX(), cap.getY(), Colour(0xff7a5a1c), cap.getRight(), cap.getBottom(), false);
    g.setGradientFill(cg); g.fillRoundedRectangle(cap, 1.2f);
    for (int k = 1; k < 5; k++) { g.setColour(Colour(0x50000000)); g.drawLine(cap.getX() + cap.getWidth() * (float)k / 5.0f, cap.getY() + 0.5f, cap.getX() + cap.getWidth() * (float)k / 5.0f, cap.getBottom() - 0.5f, 0.5f); }
}

/* a satin bow, gold: two loops, two tails, the knot */
void bow(juce::Graphics &g, juce::Point<float> c, float s, juce::uint32 seed)
{
    (void)seed;
    auto satin = [&](juce::Path p, float ax, float ay, float bx, float by) {
        g.setColour(Colour(0x30000000)); g.fillPath(p, juce::AffineTransform::translation(4.0f, 6.0f));
        juce::ColourGradient gg(Colour(0xfff3d78a), ax, ay, Colour(0xff8a641c), bx, by, false);
        gg.addColour(0.45, Colour(0xffd6a640)); gg.addColour(0.6, Colour(0xfff6e0a0)); gg.addColour(0.75, Colour(0xffb8892e));
        g.setGradientFill(gg); g.fillPath(p);
        g.setColour(Colour(0x50553a0c)); g.strokePath(p, juce::PathStrokeType(0.8f));
    };
    for (int sd = -1; sd <= 1; sd += 2) {
        float f = (float)sd;
        juce::Path tail;
        tail.startNewSubPath(c.x, c.y);
        tail.quadraticTo(c.x + f * s * 0.3f, c.y + s * 0.6f, c.x + f * s * 0.55f, c.y + s * 1.15f);
        tail.lineTo(c.x + f * s * 0.35f, c.y + s * 1.05f);
        tail.lineTo(c.x + f * s * 0.3f, c.y + s * 1.25f);
        tail.quadraticTo(c.x + f * s * 0.1f, c.y + s * 0.6f, c.x - f * s * 0.05f, c.y + s * 0.05f);
        tail.closeSubPath();
        satin(tail, c.x, c.y, c.x + f * s * 0.5f, c.y + s);
    }
    for (int sd = -1; sd <= 1; sd += 2) {
        float f = (float)sd;
        juce::Path loop;
        loop.startNewSubPath(c.x, c.y);
        loop.cubicTo(c.x + f * s * 0.35f, c.y - s * 0.75f, c.x + f * s * 1.05f, c.y - s * 0.55f, c.x + f * s * 0.95f, c.y - s * 0.05f);
        loop.cubicTo(c.x + f * s * 0.9f, c.y + s * 0.3f, c.x + f * s * 0.4f, c.y + s * 0.25f, c.x, c.y);
        loop.closeSubPath();
        satin(loop, c.x + f * s * 0.2f, c.y - s * 0.5f, c.x + f * s * 0.9f, c.y + s * 0.2f);
        /* the loop's inside, in shade */
        juce::Path in;
        in.addEllipse(c.x + f * s * 0.42f - s * 0.18f, c.y - s * 0.22f, s * 0.36f, s * 0.22f);
        g.setColour(Colour(0x40553a0c)); g.fillPath(in);
    }
    juce::Rectangle<float> knot(c.x - s * 0.16f, c.y - s * 0.16f, s * 0.32f, s * 0.3f);
    juce::ColourGradient kg(Colour(0xfff6e0a0), knot.getX(), knot.getY(), Colour(0xff8a641c), knot.getRight(), knot.getBottom(), false);
    g.setGradientFill(kg); g.fillRoundedRectangle(knot, s * 0.08f);
    g.setColour(Colour(0x60553a0c)); g.drawRoundedRectangle(knot, s * 0.08f, 0.8f);
}

/* the fairy lights' wire, hung from hooks along the top: its points, where the bulbs sit */
std::vector<juce::Point<float>> lightString(juce::Graphics *g, float x0, float x1, float y, float sag, int bulbs)
{
    std::vector<juce::Point<float>> at;
    const int hooks = 7;
    auto wireY = [&](float x) {
        float t = (x - x0) / (x1 - x0) * (float)(hooks - 1);
        float f = t - std::floor(t);
        return y + sag * 4.0f * f * (1.0f - f);
    };
    if (g) {
        juce::Path w;
        for (float x = x0; x <= x1; x += 4.0f) { if (x == x0) w.startNewSubPath(x, wireY(x)); else w.lineTo(x, wireY(x)); }
        g->setColour(Colour(0x40000000)); g->strokePath(w, juce::PathStrokeType(2.2f), juce::AffineTransform::translation(2.0f, 4.0f));
        g->setColour(Colour(0xff1c2a1e)); g->strokePath(w, juce::PathStrokeType(1.8f));
        g->setColour(Colour(0x30ffffff)); g->strokePath(w, juce::PathStrokeType(0.5f), juce::AffineTransform::translation(-0.4f, -0.6f));
        for (int k = 0; k < hooks; k++) {
            float hx = x0 + (x1 - x0) * (float)k / (float)(hooks - 1);
            screw(*g, { hx, y - 2.0f }, 4.0f, 0x400u + (juce::uint32)k, false);
        }
    }
    for (int k = 0; k < bulbs; k++) {
        float x = x0 + (x1 - x0) * ((float)k + 0.5f) / (float)bulbs;
        at.push_back({ x, wireY(x) });
    }
    return at;
}

/* one bulb: its little green socket on the wire, the glass, its glow (on: 0..1) */
void bulb(juce::Graphics &g, juce::Point<float> p, Colour col, float on, float angle)
{
    juce::Graphics::ScopedSaveState ss(g);
    g.addTransform(juce::AffineTransform::rotation(angle, p.x, p.y));
    if (on > 0.02f) {
        juce::ColourGradient glow(col.withAlpha(0.45f * on), p.x, p.y + 12.0f, col.withAlpha(0.0f), p.x + 34.0f, p.y + 12.0f, true);
        g.setGradientFill(glow); g.fillEllipse(p.x - 34.0f, p.y - 22.0f, 68.0f, 68.0f);
    }
    g.setColour(Colour(0xff1c2a1e)); g.fillRoundedRectangle(p.x - 3.5f, p.y - 1.0f, 7.0f, 8.0f, 1.5f);
    juce::Path glass; glass.addEllipse(p.x - 4.5f, p.y + 5.0f, 9.0f, 15.0f);
    Colour lit = col.withMultipliedBrightness(0.45f + 0.55f * on);
    juce::ColourGradient gg(lit.brighter(0.6f * on), p.x, p.y + 12.0f, lit.darker(0.3f), p.x + 6.0f, p.y + 18.0f, true);
    g.setGradientFill(gg); g.fillPath(glass);
    g.setColour(Colour(0x90ffffff)); g.fillEllipse(p.x - 2.6f, p.y + 7.0f, 2.2f, 5.0f);
}

/* a breath of snow: fine flakes and a few clumps over r (densest at the side `toward`) - on the panel, under the parts */
void snow(juce::Graphics &g, juce::Rectangle<float> r, juce::uint32 seed, int toward)
{
    Rng rn(seed);
    int n = (int)(r.getWidth() * r.getHeight() / 26.0f);
    for (int k = 0; k < n; k++) {
        float u = rn.next(), v = rn.next();
        /* (more of it at the edge it drifted against) */
        float w = toward == 0 ? 1.0f - v : toward == 1 ? v : toward == 2 ? 1.0f - u : u;
        if (rn.next() > w * w) continue;
        float x = r.getX() + u * r.getWidth(), y = r.getY() + v * r.getHeight(), s = 0.6f + rn.next() * rn.next() * 3.4f;
        g.setColour(Colour(0x30000000)); g.fillEllipse(x + 0.6f, y + 0.9f, s, s * 0.8f);
        g.setColour(Colour(0xfff6f8ff).withAlpha(0.45f + 0.5f * rn.next()));
        g.fillEllipse(x, y, s, s * 0.8f);
        if (s > 2.6f) { g.setColour(Colour(0xffffffff)); g.fillEllipse(x + s * 0.15f, y + s * 0.1f, s * 0.35f, s * 0.3f); }
    }
}

void powerButton(juce::Graphics &g, juce::Rectangle<float> r)
{
    recess(g, r.expanded(3.0f), 4.0f, 3.5f);
    g.setColour(Colour(0xff050506)); g.fillRoundedRectangle(r.expanded(3.0f), 4.0f);
    juce::ColourGradient body(Colour(0xff2a2b2e), r.getRight(), r.getY(), Colour(0xff0b0b0c), r.getX(), r.getBottom(), false);
    g.setGradientFill(body); g.fillRoundedRectangle(r, 3.0f);
    auto in = r.reduced(r.getWidth() * 0.12f);
    juce::ColourGradient dish(Colour(0xff0e0e0f), in.getX(), in.getY(), Colour(0xff222326), in.getX(), in.getBottom(), false);
    g.setGradientFill(dish); g.fillRoundedRectangle(in, 2.0f);
    g.setColour(Colour(0x30ffffff)); g.drawLine(r.getX() + 3, r.getY() + 1, r.getRight() - 3, r.getY() + 1, 0.8f);
}


/* the Supernova's buttons: a round rubber cap in a dark collar, a red lamp under it (lit, the whole cap glows) */
void rubberButton(juce::Graphics &g, juce::Point<float> c, float r, float lit, bool down, juce::uint32 seed)
{
    Rng rn(seed);
    lit = juce::jlimit(0.0f, 1.0f, lit);
    /* the glow on the panel round it */
    if (lit > 0.02f) {
        juce::ColourGradient halo(Colour(0xffff2a12).withAlpha(0.32f * lit), c.x, c.y, Colour(0x00ff2a12), c.x + r * 2.6f, c.y, true);
        g.setGradientFill(halo); g.fillEllipse(c.x - r * 2.6f, c.y - r * 2.6f, r * 5.2f, r * 5.2f);
    }
    /* the collar (a hole in the panel, its edge), the cap's shadow */
    g.setColour(Colour(0x50000000)); g.fillEllipse(c.x - r - 2.4f, c.y - r + 1.2f, r * 2 + 4.8f, r * 2 + 4.8f);
    g.setColour(Colour(0xff0c0c0d)); g.fillEllipse(c.x - r - 1.6f, c.y - r - 1.6f, r * 2 + 3.2f, r * 2 + 3.2f);
    g.setColour(Colour(0x28ffffff)); g.drawEllipse(c.x - r - 1.8f, c.y - r - 1.4f, r * 2 + 3.6f, r * 2 + 3.6f, 0.6f);
    float dr = down ? r * 0.93f : r;
    float cy = c.y + (down ? 0.6f : 0.0f);
    /* the rubber: dark grey, matte; lit, red light through it - brightest in the middle */
    float tone = 0.92f + 0.14f * rn.next();
    Colour off1 = Colour(0xff4b4d52).withMultipliedBrightness(tone), off2 = Colour(0xff17181a);
    Colour on1 = Colour(0xffff5a3a), on2 = Colour(0xffa3150c);
    Colour c1 = off1.interpolatedWith(on1, lit), c2 = off2.interpolatedWith(on2, lit);
    juce::ColourGradient body(c1, c.x + dr * 0.35f, cy - dr * 0.45f, c2, c.x - dr * 0.6f, cy + dr * 0.85f, true);
    g.setGradientFill(body); g.fillEllipse(c.x - dr, cy - dr, dr * 2, dr * 2);
    if (lit > 0.02f) {
        juce::ColourGradient core(Colour(0xffffd2b0).withAlpha(0.55f * lit), c.x, cy, Colour(0x00ff6040), c.x + dr * 0.75f, cy, true);
        g.setGradientFill(core); g.fillEllipse(c.x - dr * 0.75f, cy - dr * 0.75f, dr * 1.5f, dr * 1.5f);
    }
    /* the rim a little darker; the lamp in its top right, soft (rubber) */
    g.setColour(Colour(0x40000000)); g.drawEllipse(c.x - dr + 0.4f, cy - dr + 0.4f, dr * 2 - 0.8f, dr * 2 - 0.8f, 1.0f);
    g.setColour(Colour(0xfffff4e6).withAlpha(0.10f + 0.07f * rn.next() + 0.1f * lit));
    g.fillEllipse(c.x - dr * 0.05f, cy - dr * 0.78f, dr * 0.72f, dr * 0.42f);
    /* worn shine on some (the ones pressed most), a speck of dust on others */
    if (rn.next() > 0.6f) { g.setColour(Colour(0x18ffffff)); g.fillEllipse(c.x - dr * 0.4f, cy - dr * 0.3f, dr * 0.8f, dr * 0.6f); }
    if (rn.next() > 0.7f) {
        float a = rn.next() * 6.28f, d = rn.next() * dr * 0.7f;
        g.setColour(Colour(0x70d8d4cc)); g.fillEllipse(c.x + std::cos(a) * d, cy + std::sin(a) * d, 0.9f, 0.7f);
    }
}

/* the JP's keys: a rectangular rubber cap (its colours given), in a dark slot cut into the panel; each a shade different, the
   most pressed ones polished at the middle, a speck of dust on some; pressed, it sinks and its shadow goes */
void krKey(juce::Graphics &g, juce::Rectangle<float> r, bool down, juce::uint32 seed, Colour topC, Colour bottomC, float wear, bool held)
{
    /* as on the Kyra: a square, matt black key with crisp, slightly rounded edges, standing a little proud of the panel
       in a narrow gap; its top flat, the edge toward the lamp a hair lighter; pressed, it sinks and its shadow goes */
    Rng rn(seed);
    const float rad = 2.2f;
    juce::ignoreUnused(topC, bottomC);
    auto slot = r.expanded(2.2f);
    g.setColour(Colour(0xff060708)); g.fillRoundedRectangle(slot, rad + 1.5f);
    g.setColour(Colour(0x22ffffff)); g.drawLine(slot.getX() + 3, slot.getBottom() + 0.6f, slot.getRight() - 3, slot.getBottom() + 0.6f, 0.7f);
    if (held) down = true;      /* (latched: sunk deeper, in the slot's shade) */
    auto k = held ? r.reduced(1.6f).translated(0.0f, 1.9f) : down ? r.reduced(0.8f).translated(0.0f, 0.8f) : r;
    if (!down)
        for (int i = 0; i < 4; i++) { g.setColour(Colour::fromFloatRGBA(0, 0, 0, 0.18f - 0.04f * (float)i)); g.fillRoundedRectangle(k.translated(1.0f + (float)i, 1.6f + (float)i * 1.2f), rad + (float)i); }
    float tone = (0.97f + 0.06f * rn.next()) * (held ? 0.72f : 1.0f);
    /* the sides (seen a little from the front): darker below the top */
    g.setColour(Colour(0xff0d0e10).withMultipliedBrightness(tone)); g.fillRoundedRectangle(k, rad);
    auto top = k.withTrimmedBottom(3.2f);
    juce::ColourGradient tg(Colour(0xff2b2d30).withMultipliedBrightness(tone), top.getX(), top.getY(), Colour(0xff1a1b1d).withMultipliedBrightness(tone), top.getRight(), top.getBottom(), false);
    g.setGradientFill(tg); g.fillRoundedRectangle(top, rad);
    /* the matt surface: a fine grain */
    for (int q = 0; q < 40; q++) {
        g.setColour(rn.next() > 0.5f ? Colour(0x0cffffff) : Colour(0x14000000));
        g.fillRect(top.getX() + 1.0f + rn.next() * (top.getWidth() - 2.0f), top.getY() + 1.0f + rn.next() * (top.getHeight() - 2.0f), 0.6f, 0.6f);
    }
    /* its edges: the top-left one catches the lamp */
    g.setColour(Colour(0x40ffffff)); g.drawLine(top.getX() + rad, top.getY() + 0.5f, top.getRight() - rad, top.getY() + 0.5f, 0.8f);
    g.setColour(Colour(0x26ffffff)); g.drawLine(top.getX() + 0.5f, top.getY() + rad, top.getX() + 0.5f, top.getBottom() - rad, 0.7f);
    g.setColour(Colour(0x70000000)); g.drawRoundedRectangle(k, rad, 0.8f);
    /* ten years: the busy keys polished in the middle where the finger lands (a soft sheen), their edges rubbed; the
       still ones dusty, dust in their gap */
    if (wear > 0.05f) {
        auto pc = top.getCentre().translated(rn.bi() * 3.0f, rn.bi() * 2.0f);
        juce::ColourGradient pol(Colour(0xffffffff).withAlpha(0.11f * wear), pc.x, pc.y, Colour(0x00ffffff), pc.x + top.getWidth() * 0.4f, pc.y, true);
        g.setGradientFill(pol); g.fillEllipse(pc.x - top.getWidth() * 0.4f, pc.y - top.getHeight() * 0.38f, top.getWidth() * 0.8f, top.getHeight() * 0.76f);
        g.setColour(Colour(0xffffffff).withAlpha(0.12f * wear)); g.drawLine(top.getX() + rad, top.getY() + 1.0f, top.getRight() - rad, top.getY() + 1.0f, 0.6f);
    }
    const float dust = (1.0f - wear) * (1.0f - wear);
    for (int q = 0; q < (int)(1.0f + dust * 14.0f); q++) {
        g.setColour(Colour::greyLevel(0.75f + 0.15f * rn.next()).withAlpha(0.3f + 0.4f * rn.next()));
        g.fillEllipse(top.getX() + 3.0f + rn.next() * (top.getWidth() - 6.0f), top.getY() + 3.0f + rn.next() * (top.getHeight() - 6.0f), 0.7f + rn.next() * 0.5f, 0.6f);
    }
    for (int q = 0; q < (int)(dust * 18.0f); q++) {
        float t = rn.next();
        g.setColour(Colour::greyLevel(0.72f).withAlpha(0.3f + 0.3f * rn.next()));
        g.fillEllipse(slot.getX() + t * slot.getWidth(), slot.getBottom() - 1.8f + rn.next(), 0.8f, 0.6f);
    }
}

/* the VFD: its glass (smoked, a band of the room in it) */
void vfdGlass(juce::Graphics &g, juce::Rectangle<float> r)
{
    juce::Graphics::ScopedSaveState ss(g);
    g.reduceClipRegion(r.toNearestInt());
    juce::Path band;
    float x0 = r.getX() + r.getWidth() * 0.58f;
    band.startNewSubPath(x0, r.getY());
    band.lineTo(x0 + r.getWidth() * 0.22f, r.getY());
    band.lineTo(x0 + r.getWidth() * 0.02f, r.getBottom());
    band.lineTo(x0 - r.getWidth() * 0.2f, r.getBottom());
    band.closeSubPath();
    juce::ColourGradient fade(Colour(0x12ffffff), x0, r.getY(), Colour(0x00ffffff), x0 - r.getWidth() * 0.1f, r.getBottom(), false);
    g.setGradientFill(fade); g.fillPath(band);
    juce::ColourGradient top(Colour(0x14ffffff), r.getX(), r.getY(), Colour(0x00ffffff), r.getX(), r.getY() + r.getHeight() * 0.35f, false);
    g.setGradientFill(top); g.fillRect(r.withHeight(r.getHeight() * 0.35f));
    Rng rn(0x0F0Du);
    for (int k = 0; k < 40; k++) {
        float x = r.getX() + rn.next() * r.getWidth(), y = r.getY() + rn.next() * r.getHeight();
        g.setColour(Colour(0xffffffff).withAlpha(0.03f + 0.06f * rn.next()));
        g.fillEllipse(x, y, 0.5f + rn.next(), 0.5f + rn.next() * 0.6f);
    }
}

/* a rack ear's slot: through the panel (the dark behind it), its edge catching the light */
void rackSlot(juce::Graphics &g, juce::Rectangle<float> r)
{
    float rad = r.getHeight() * 0.5f;
    g.setColour(Colour(0x40ffffff)); g.drawRoundedRectangle(r.translated(0.6f, 1.0f), rad, 1.0f);
    g.setColour(Colour(0xff050506)); g.fillRoundedRectangle(r, rad);
    juce::ColourGradient in(Colour(0xff000000), r.getX(), r.getY(), Colour(0xff1a1b1d), r.getX(), r.getBottom(), false);
    g.setGradientFill(in); g.fillRoundedRectangle(r.reduced(1.5f), rad - 1.5f);
    g.setColour(Colour(0x90000000)); g.drawRoundedRectangle(r, rad, 1.2f);
}

/* a rack screw with its nylon washer, in a slot */
void rackScrew(juce::Graphics &g, juce::Point<float> c, float r, juce::uint32 seed)
{
    g.setColour(Colour(0x60000000)); g.fillEllipse(c.x - r * 1.35f - 1.0f, c.y - r * 1.35f + 2.0f, r * 2.7f + 2.0f, r * 2.7f + 2.0f);
    juce::ColourGradient w(Colour(0xffe9e6dc), c.x + r, c.y - r, Colour(0xff9c978a), c.x - r, c.y + r, false);
    g.setGradientFill(w); g.fillEllipse(c.x - r * 1.35f, c.y - r * 1.35f, r * 2.7f, r * 2.7f);
    screw(g, c, r, seed, false);
}

/* ------------------------------------------------------------------- the fader palette (as on SCHULTZ, JD-NEIN) --- */
Image cap(juce::uint32 seed, float scale, float px0, float py0)
{
    juce::uint64 key = (9ull << 60) ^ ((juce::uint64)(int)(scale * 4) << 48) ^ seed;
    auto &cc = cache();
    if (auto it = cc.find(key); it != cc.end()) return it->second;
    Rng rn(seed);
    const int IW = (int)std::ceil(CAP_W * scale), IH = (int)std::ceil(CAP_H * scale);
    Image img(Image::ARGB, IW, IH, true, juce::SoftwareImageType());
    /* the shadow on the panel: soft, away from the lamp */
    {
        juce::Graphics g(img);
        g.addTransform(juce::AffineTransform::scale(scale));
        for (int i = 0; i < 10; i++) {
            float t = (float)i / 9.0f;
            g.setColour(Colour::fromFloatRGBA(0, 0, 0, 0.085f * (1.0f - t)));
            g.fillRoundedRectangle(juce::Rectangle<float>(CAP_CX - 19.0f + 3.0f, CAP_CY - 10.0f + 5.0f, 38.0f, 25.0f).expanded(t * 5.0f), 3.0f + t * 4.0f);
        }
        g.setColour(Colour(0x90000000));
        g.fillRoundedRectangle(juce::Rectangle<float>(CAP_CX - 19.0f + 1.0f, CAP_CY - 10.5f + 2.2f, 38.0f, 25.0f), 3.0f);
    }
    /* the lamp seen from the cap's place, the eye (px0, py0: where it stands, in the panel's units) */
    const Light LAMP = kr_art::LAMP;
    V3 l = norm3({ LAMP.lx - px0, LAMP.ly - py0, LAMP.lz });
    V3 eye = norm3({ LAMP.vx - px0, LAMP.vy - py0, LAMP.vz });
    V3 hv = norm3({ l.x + eye.x, l.y + eye.y, l.z + eye.z });
    const float tilt = rn.bi() * 0.012f, ca = std::cos(tilt), sa = std::sin(tilt);
    const float tint = rn.bi() * 0.018f, wear = rn.next(), polish = 0.3f + 0.5f * rn.next();
    const float A = 19.0f, B = 10.5f, R = 3.0f, FRONT = 4.6f;    /* half width, half depth of the top, its corner; the front face */
    const juce::uint32 ns = seed * 7u + 3u;
    /* the rounded box's signed distance (negative inside) */
    auto sdBox = [](float x, float y, float a, float b, float r) {
        float qx = std::abs(x) - a + r, qy = std::abs(y) - b + r;
        float ox = std::max(qx, 0.0f), oy = std::max(qy, 0.0f);
        return std::sqrt(ox * ox + oy * oy) + std::min(std::max(qx, qy), 0.0f) - r;
    };
    auto height = [&](float x, float y) {
        float d = sdBox(x, y, A, B, R);
        float dy = y / B;
        float z = 4.0f + 0.85f * dy * dy;                                       /* the dish: lower in the middle */
        float ady = std::abs(dy);
        if (ady > 0.42f && ady < 0.93f) {                                       /* the grip: ridges across */
            float ph = (ady - 0.42f) / 0.51f * 3.0f;
            float r0 = std::sin(ph * PI);
            z += 0.16f * r0 * r0 * smooth(0.0f, 1.2f, -d);
        }
        if (-d < 1.6f) { float t = 1.6f - std::max(0.0f, -d); z -= t * t * 0.55f; }   /* the rounded edge */
        z += 0.015f * vnoise(x * 6.0f, y * 6.0f, ns);                          /* (moulded: never perfectly smooth) */
        return z;
    };
    juce::Image::BitmapData bd(img, juce::Image::BitmapData::readWrite);
    const int SS = 2;                                                           /* (2 x 2 samples a pixel) */
    for (int yy = 0; yy < IH; yy++)
        for (int xx = 0; xx < IW; xx++) {
            float cr = 0, cg = 0, cb = 0, ca2 = 0;
            for (int sy = 0; sy < SS; sy++)
                for (int sx = 0; sx < SS; sx++) {
                    float ux = ((float)xx + ((float)sx + 0.5f) / SS) / scale - CAP_CX, uy = ((float)yy + ((float)sy + 0.5f) / SS) / scale - CAP_CY;
                    float x = ux * ca + uy * sa, y = -ux * sa + uy * ca;       /* (how it sits: a hair askew) */
                    float r, g2, b2;
                    float dTop = sdBox(x, y, A, B, R);
                    if (dTop <= 0) {
                        const float e = 0.08f;
                        float h0 = height(x, y);
                        V3 n = norm3({ -(height(x + e, y) - h0) / e, -(height(x, y + e) - h0) / e, 1.0f });
                        float alb = 0.15f + tint;
                        bool line = std::abs(y) < 0.8f && std::abs(x) < A - 2.2f;
                        float gl = polish * (1.0f - smooth(0.0f, 0.8f, std::abs(y) / B));   /* (thumbs polish the middle) */
                        if (line) {
                            /* the paint: thinner in the middle where thumbs pass, here and there a little gone */
                            float thin = wear * (1.0f - smooth(2.0f, 9.0f, std::abs(x))) * smooth(0.55f, 0.85f, vnoise(x * 0.7f, 0.5f, ns + 9));
                            alb = (0.82f - 0.1f * vnoise(x * 3.0f, y * 3.0f, ns + 2)) * (1.0f - 0.6f * thin) + (0.15f + tint) * 0.6f * thin;
                        }
                        float diff = std::max(0.0f, dot3(n, l));
                        float nh = std::max(0.0f, dot3(n, hv));
                        float fres = std::pow(1.0f - std::max(0.0f, dot3(n, eye)), 4.0f);
                        float bevel = 1.0f - smooth(0.0f, 1.6f, -dTop);                 /* (the rounded edge: catches the lamp) */
                        float spec = (0.22f + 0.4f * gl) * std::pow(nh, 22.0f + 70.0f * gl) + 0.06f * std::pow(nh, 5.0f) + 0.12f * fres
                                   + 0.55f * bevel * std::pow(nh, 14.0f);
                        if (line) spec *= 0.5f;
                        float lv = alb * (0.38f + 0.85f * diff);
                        r = lv + spec; g2 = lv + spec * 0.97f; b2 = lv * 1.04f + spec * 0.9f;
                    } else if (std::abs(x) < A && y > 0 && y < B + FRONT && sdBox(x, y - FRONT * 0.5f, A, B + FRONT * 0.5f, 2.0f) <= 0) {
                        /* the front face: facing the eye and down - in its own shadow, a sheen along it */
                        V3 n = norm3({ 0.0f, 0.85f, 0.5f });
                        float t = (y - B) / FRONT;
                        float diff = std::max(0.0f, dot3(n, l));
                        float side = std::abs(x) > A - 2.0f ? (std::abs(x) - (A - 2.0f)) / 2.0f : 0.0f;
                        float lv = (0.12f + tint) * (0.32f + 0.6f * diff) * (1.0f - 0.35f * t) * (1.0f - 0.4f * side);
                        float spec = 0.05f * (1.0f - t) + 0.08f * std::pow(std::max(0.0f, dot3(n, hv)), 8.0f);
                        r = lv + spec; g2 = lv + spec; b2 = lv * 1.04f + spec * 0.92f;
                    } else continue;
                    cr += r; cg += g2; cb += b2; ca2 += 1.0f;
                }
            if (ca2 <= 0) continue;
            float a = ca2 / (float)(SS * SS);
            Colour c = Colour::fromFloatRGBA(juce::jlimit(0.0f, 1.0f, cr / ca2), juce::jlimit(0.0f, 1.0f, cg / ca2), juce::jlimit(0.0f, 1.0f, cb / ca2), 1.0f);
            Colour under = bd.getPixelColour(xx, yy);
            bd.setPixelColour(xx, yy, under.interpolatedWith(c, a).withAlpha(juce::jmax(under.getFloatAlpha(), a)));
        }
    /* a speck of dust on some caps */
    {
        juce::Graphics g(img);
        g.addTransform(juce::AffineTransform::scale(scale));
        if (rn.next() > 0.45f) {
            float x = CAP_CX + rn.bi() * 14.0f, y = CAP_CY + rn.bi() * 7.0f;
            g.setColour(Colour(0x70c8c8c4)); g.fillEllipse(x, y, 0.35f + rn.next() * 0.4f, 0.3f + rn.next() * 0.3f);
        }
    }
    cc[key] = img;
    return img;
}

void sliderSlot(juce::Graphics &g, juce::Rectangle<float> r)
{
    g.setColour(Colour(0xff050506)); g.fillRoundedRectangle(r, r.getWidth() * 0.5f);
    g.setColour(Colour(0x60000000)); g.drawRoundedRectangle(r.expanded(0.8f), r.getWidth() * 0.5f, 1.2f);
    g.setColour(Colour(0x1effffff)); g.drawLine(r.getRight() + 0.9f, r.getY() + 3, r.getRight() + 0.9f, r.getBottom() - 3, 0.6f);
}

void stripe(juce::Graphics &g, juce::Rectangle<float> r, Colour c, juce::uint32 seed)
{
    Rng rn(seed);
    g.setColour(c.withAlpha(0.92f)); g.fillRect(r);
    juce::ColourGradient sh(Colour(0x18ffffff), r.getX(), r.getY(), Colour(0x14000000), r.getX(), r.getBottom(), false);
    g.setGradientFill(sh); g.fillRect(r);
    /* the print worn: little gaps and scuffs where the coat shows through */
    for (int k = 0; k < (int)(r.getWidth() / 9.0f); k++) {
        float x = r.getX() + rn.next() * r.getWidth(), y = r.getY() + rn.next() * r.getHeight();
        g.setColour(Colour(0xff2b2c2f).withAlpha(0.25f + 0.4f * rn.next()));
        g.fillEllipse(x, y, 0.5f + rn.next() * 1.6f, 0.4f + rn.next() * 0.8f);
    }
}

} // namespace kr_art
