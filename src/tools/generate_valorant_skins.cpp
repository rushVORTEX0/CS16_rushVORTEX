// Fast C++17 Valorant Skin Pack Generator for Xash3D / CS 1.6 (by rushVORTEX)
// Generates 12 iconic Valorant skinlines across:
//   - All 18 standard CS 1.6 weapons (cstrike/models/skins/<weapon>/valorant_*.mdl)
//   - All 6 sculpted 3D CS2 knives  (cstrike/models/skins/knife_<type>/valorant_*.mdl)
// Total: 288 brand-new validated StudioMDL v10 .mdl files + 4x3 visual preview sheet.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <direct.h>

static constexpr float PI = 3.14159265358979323846f;

struct RGB { float r, g, b; };

static inline float clampf(float v, float lo = 0.0f, float hi = 1.0f) {
    return v < lo ? lo : (v > hi ? hi : v);
}
static inline uint8_t to255(float v) {
    int iv = (int)std::lround(clampf(v) * 255.0f);
    return (uint8_t)(iv < 0 ? 0 : (iv > 255 ? 255 : iv));
}
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline RGB lerpRGB(RGB a, RGB b, float t) {
    t = clampf(t);
    return { lerpf(a.r, b.r, t), lerpf(a.g, b.g, t), lerpf(a.b, b.b, t) };
}
static inline RGB hexRGB(uint32_t h) {
    return { ((h >> 16) & 0xFF) / 255.0f, ((h >> 8) & 0xFF) / 255.0f, (h & 0xFF) / 255.0f };
}
static inline RGB shadeRGB(RGB base, float luma, float ambient = 0.28f, float boost = 1.22f) {
    float f = ambient + (1.0f - ambient) * (luma * boost);
    if (f > 1.28f) {
        float s = (f - 1.28f) * 0.45f;
        return {
            clampf(base.r + (1.0f - base.r) * s),
            clampf(base.g + (1.0f - base.g) * s),
            clampf(base.b + (1.0f - base.b) * s)
        };
    }
    return { clampf(base.r * f), clampf(base.g * f), clampf(base.b * f) };
}

static const int BAYER4[4][4] = {
    { 0,  8,  2, 10},
    {12,  4, 14,  6},
    { 3, 11,  1,  9},
    {15,  7, 13,  5}
};
static inline float dither(int x, int y, float s = 0.035f) {
    return (BAYER4[y & 3][x & 3] / 15.0f - 0.5f) * s;
}

static inline uint32_t hash2i(int x, int y, uint32_t seed) {
    uint32_t h = (uint32_t)(x * 374761393) ^ (uint32_t)(y * 668265263) ^ (seed * 1274126177u);
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}
static inline float hash2f(int x, int y, uint32_t seed) {
    return (hash2i(x, y, seed) & 0x00FFFFFF) / float(0x01000000);
}
static float vnoise(float x, float y, uint32_t seed) {
    int ix = (int)std::floor(x), iy = (int)std::floor(y);
    float fx = x - ix, fy = y - iy;
    float ux = fx * fx * (3.0f - 2.0f * fx);
    float uy = fy * fy * (3.0f - 2.0f * fy);
    float a = hash2f(ix, iy, seed), b = hash2f(ix + 1, iy, seed);
    float c = hash2f(ix, iy + 1, seed), d = hash2f(ix + 1, iy + 1, seed);
    return lerpf(lerpf(a, b, ux), lerpf(c, d, ux), uy);
}
static float fbm(float x, float y, int oct, uint32_t seed) {
    float v = 0.0f, a = 0.5f, n = 0.0f;
    for (int i = 0; i < oct; i++) {
        v += a * vnoise(x, y, seed + i * 17u);
        n += a;
        x = x * 2.07f + 1.3f;
        y = y * 2.03f - 0.9f;
        a *= 0.5f;
    }
    return v / n;
}

static void buildRamps(uint8_t pal[768], const std::vector<std::tuple<RGB, int, float, float>> &ramps) {
    int idx = 0;
    for (const auto &rm : ramps) {
        RGB base = std::get<0>(rm);
        int cnt = std::get<1>(rm);
        float amb = std::get<2>(rm);
        float bst = std::get<3>(rm);
        for (int i = 0; i < cnt && idx < 256; i++, idx++) {
            RGB c = shadeRGB(base, (cnt > 1) ? i / float(cnt - 1) : 1.0f, amb, bst);
            pal[idx * 3 + 0] = to255(c.r);
            pal[idx * 3 + 1] = to255(c.g);
            pal[idx * 3 + 2] = to255(c.b);
        }
    }
    while (idx < 256) {
        pal[idx * 3 + 0] = pal[(idx - 1) * 3 + 0];
        pal[idx * 3 + 1] = pal[(idx - 1) * 3 + 1];
        pal[idx * 3 + 2] = pal[(idx - 1) * 3 + 2];
        idx++;
    }
}

static void buildEmissiveRamp(uint8_t pal[768], int start, int count, RGB c0, RGB c1) {
    for (int i = 0; i < count; i++) {
        RGB c = lerpRGB(c0, c1, (count > 1) ? i / float(count - 1) : 1.0f);
        pal[(start + i) * 3 + 0] = to255(c.r);
        pal[(start + i) * 3 + 1] = to255(c.g);
        pal[(start + i) * 3 + 2] = to255(c.b);
    }
}

using SkinGenFn = void(*)(int w, int h, const float *lumas, uint8_t *outPix, uint8_t outPal[768]);

// 1. Valorant Prime — Ivory ceramic + royal black + 24K gold trim + hyper-cyan energy core
static void genPrime(int w, int h, const float *lumas, uint8_t *pix, uint8_t pal[768]) {
    buildRamps(pal, {
        { hexRGB(0xF0F2F7), 80, 0.42f, 1.12f }, // 0..79 ivory pearl
        { hexRGB(0x181B24), 64, 0.22f, 1.16f }, // 80..143 royal black
        { hexRGB(0xF0BD38), 64, 0.36f, 1.32f }, // 144..207 brushed 24K gold
        { hexRGB(0x00E8FF), 48, 0.72f, 1.15f }, // 208..255 glowing cyan core
    });
    buildEmissiveRamp(pal, 208, 48, hexRGB(0x00A8D8), hexRGB(0xB8FCFF));
    for (int y = 0; y < h; y++) {
        float v = y / float(std::max(1, h - 1));
        for (int x = 0; x < w; x++) {
            float u = x / float(std::max(1, w - 1));
            int idx = y * w + x;
            float l = clampf(lumas[idx] + dither(x, y, 0.03f));
            float diag = std::fmod(u * 0.85f + v * 0.45f, 1.0f);
            float seam = std::fabs(v - 0.54f);
            if (seam < 0.016f || (diag > 0.44f && diag < 0.462f && v > 0.18f && v < 0.72f))
                pix[idx] = (uint8_t)(208 + std::min(47, (int)(l * 47)));
            else if ((seam >= 0.016f && seam < 0.068f) || (diag > 0.415f && diag < 0.488f) || v < 0.075f)
                pix[idx] = (uint8_t)(144 + std::min(63, (int)(l * 63)));
            else if (v > 0.62f || (u > 0.82f && v > 0.35f))
                pix[idx] = (uint8_t)(80 + std::min(63, (int)(l * 63)));
            else
                pix[idx] = (uint8_t)std::min(79, (int)(l * 79));
        }
    }
}

// 2. Valorant Reaver — Gothic obsidian steel + jagged glowing neon-violet soul veins
static void genReaver(int w, int h, const float *lumas, uint8_t *pix, uint8_t pal[768]) {
    buildRamps(pal, {
        { hexRGB(0x1C1A28), 96, 0.24f, 1.24f }, // 0..95 obsidian steel
        { hexRGB(0x3D3952), 48, 0.34f, 1.24f }, // 96..143 forged gothic silver edge
        { hexRGB(0x7B2BFF), 64, 0.58f, 1.20f }, // 144..207 deep soul violet
        { hexRGB(0xE07CFF), 48, 0.82f, 1.10f }, // 208..255 glowing soul core
    });
    buildEmissiveRamp(pal, 144, 64, hexRGB(0x4E10B8), hexRGB(0xB845FF));
    buildEmissiveRamp(pal, 208, 48, hexRGB(0xC852FF), hexRGB(0xFFE6FF));
    for (int y = 0; y < h; y++) {
        float v = y / float(std::max(1, h - 1));
        for (int x = 0; x < w; x++) {
            float u = x / float(std::max(1, w - 1));
            int idx = y * w + x;
            float l = clampf(lumas[idx] + dither(x, y, 0.03f));
            float n = fbm(u * 7.5f, v * 5.2f, 4, 21);
            float crack = std::fabs(n - 0.50f);
            float spike = std::fabs(std::sin((u * 8.0f + n * 2.4f) * PI) * 0.5f);
            if (crack < 0.018f || (crack < 0.045f && spike < 0.08f))
                pix[idx] = (uint8_t)(208 + std::min(47, (int)(l * 47)));
            else if (crack < 0.068f || (v > 0.44f && v < 0.485f))
                pix[idx] = (uint8_t)(144 + std::min(63, (int)(l * 63)));
            else if (l > 0.72f || v < 0.06f)
                pix[idx] = (uint8_t)(96 + std::min(47, (int)(l * 47)));
            else
                pix[idx] = (uint8_t)std::min(95, (int)(l * 95));
        }
    }
}

// 3. Valorant Oni — Ivory lacquer + crimson + glowing mint-teal spirit wisps + gold trim
static void genOni(int w, int h, const float *lumas, uint8_t *pix, uint8_t pal[768]) {
    buildRamps(pal, {
        { hexRGB(0xEFEAE2), 64, 0.40f, 1.12f }, // 0..63 ivory lacquer
        { hexRGB(0xB81428), 64, 0.30f, 1.24f }, // 64..127 oni crimson
        { hexRGB(0xE8B43C), 48, 0.36f, 1.28f }, // 128..175 ornate gold
        { hexRGB(0x18F0B4), 48, 0.75f, 1.10f }, // 176..223 mint-teal spirit glow
        { hexRGB(0x1C1418), 32, 0.20f, 1.15f }, // 224..255 dark lacquer trim
    });
    buildEmissiveRamp(pal, 176, 48, hexRGB(0x0B9E78), hexRGB(0xA4FFE4));
    for (int y = 0; y < h; y++) {
        float v = y / float(std::max(1, h - 1));
        for (int x = 0; x < w; x++) {
            float u = x / float(std::max(1, w - 1));
            int idx = y * w + x;
            float l = clampf(lumas[idx] + dither(x, y, 0.03f));
            float wisp = std::sin((u * 9.0f + fbm(u * 5.0f, v * 5.0f, 3, 33) * 3.8f) * PI);
            if (std::fabs(wisp) > 0.90f && v > 0.14f && v < 0.78f)
                pix[idx] = (uint8_t)(176 + std::min(47, (int)(l * 47)));
            else if (std::fabs(v - 0.50f) < 0.025f || std::fabs(u - 0.50f) < 0.015f)
                pix[idx] = (uint8_t)(128 + std::min(47, (int)(l * 47)));
            else if (v > 0.78f || (u < 0.10f))
                pix[idx] = (uint8_t)(224 + std::min(31, (int)(l * 31)));
            else if (u * 0.6f + v * 0.5f > 0.58f)
                pix[idx] = (uint8_t)(64 + std::min(63, (int)(l * 63)));
            else
                pix[idx] = (uint8_t)std::min(63, (int)(l * 63));
        }
    }
}

// 4. Valorant Glitchpop — Matte carbon + diagonal electric pink/cyan/yellow/purple glitch blocks
static void genGlitchpop(int w, int h, const float *lumas, uint8_t *pix, uint8_t pal[768]) {
    buildRamps(pal, {
        { hexRGB(0x161822), 64, 0.22f, 1.18f }, // 0..63 dark matte carbon
        { hexRGB(0xFF1F9A), 48, 0.60f, 1.20f }, // 64..111 hot pink
        { hexRGB(0x00F0FF), 48, 0.62f, 1.20f }, // 112..159 acid cyan
        { hexRGB(0xFFE600), 48, 0.64f, 1.18f }, // 160..207 neon yellow
        { hexRGB(0x9A2EFF), 48, 0.58f, 1.20f }, // 208..255 electric purple
    });
    for (int y = 0; y < h; y++) {
        float v = y / float(std::max(1, h - 1));
        for (int x = 0; x < w; x++) {
            float u = x / float(std::max(1, w - 1));
            int idx = y * w + x;
            float l = clampf(lumas[idx] + dither(x, y, 0.03f));
            // Stepped glitch horizontal bands + diagonal cyberpunk stripes
            int gy = y / 10;
            float jx = (hash2f(gy, 7, 44) - 0.5f) * 0.14f;
            float d = std::fmod((u + jx) * 2.2f + v * 0.9f + 2.0f, 1.0f);
            float blk = hash2f((int)(u * 14.0f), (int)(v * 14.0f), 49);
            if (blk > 0.86f) {
                int c = (int)(hash2f((int)(u * 14.0f), (int)(v * 14.0f), 50) * 4.0f) & 3;
                pix[idx] = (uint8_t)(64 + c * 48 + std::min(47, (int)(l * 47)));
            } else if (d > 0.10f && d < 0.22f)
                pix[idx] = (uint8_t)(64 + std::min(47, (int)(l * 47)));
            else if (d > 0.34f && d < 0.45f)
                pix[idx] = (uint8_t)(112 + std::min(47, (int)(l * 47)));
            else if (d > 0.58f && d < 0.65f)
                pix[idx] = (uint8_t)(160 + std::min(47, (int)(l * 47)));
            else if (d > 0.78f && d < 0.87f)
                pix[idx] = (uint8_t)(208 + std::min(47, (int)(l * 47)));
            else
                pix[idx] = (uint8_t)std::min(63, (int)(l * 63));
        }
    }
}

// 5. Valorant RGX 11z Pro — Matte smoky black tech frame + circuit traces + blazing RGB LED strips
static void genRGX(int w, int h, const float *lumas, uint8_t *pix, uint8_t pal[768]) {
    buildRamps(pal, {
        { hexRGB(0x161920), 64, 0.24f, 1.22f }, // 0..63 smoky black chassis
        { hexRGB(0x2E3644), 48, 0.30f, 1.24f }, // 64..111 anodized plate
        { hexRGB(0x52FF1A), 36, 0.80f, 1.10f }, // 112..147 neon lime RGB
        { hexRGB(0x00EEFF), 36, 0.80f, 1.10f }, // 148..183 electric cyan RGB
        { hexRGB(0xFF1EB4), 36, 0.80f, 1.10f }, // 184..219 hot magenta RGB
        { hexRGB(0xFFE11A), 36, 0.80f, 1.10f }, // 220..255 laser yellow RGB
    });
    buildEmissiveRamp(pal, 112, 36, hexRGB(0x18B800), hexRGB(0xB8FF78));
    buildEmissiveRamp(pal, 148, 36, hexRGB(0x009EC4), hexRGB(0x9CFFFF));
    buildEmissiveRamp(pal, 184, 36, hexRGB(0xB8007A), hexRGB(0xFF9EE0));
    buildEmissiveRamp(pal, 220, 36, hexRGB(0xC49E00), hexRGB(0xFFF69E));
    for (int y = 0; y < h; y++) {
        float v = y / float(std::max(1, h - 1));
        for (int x = 0; x < w; x++) {
            float u = x / float(std::max(1, w - 1));
            int idx = y * w + x;
            float l = clampf(lumas[idx] + dither(x, y, 0.03f));
            bool led = (std::fabs(v - 0.18f) < 0.020f) || (std::fabs(v - 0.56f) < 0.018f) || (std::fabs(u - 0.28f) < 0.010f && v < 0.58f);
            bool trace = ((x % 24 == 0) && (y % 48 < 26)) || ((y % 24 == 0) && (x % 48 < 18));
            if (led) {
                int band = ((int)(u * 4.0f)) & 3;
                pix[idx] = (uint8_t)(112 + band * 36 + std::min(35, (int)(l * 35)));
            } else if (trace) {
                pix[idx] = (uint8_t)(112 + std::min(35, (int)(l * 35)));
            } else if ((x + y) % 16 < 8) {
                pix[idx] = (uint8_t)(64 + std::min(47, (int)(l * 47)));
            } else {
                pix[idx] = (uint8_t)std::min(63, (int)(l * 63));
            }
        }
    }
}

// 6. Valorant Elderflame — Charred volcanic dragon scales + glowing molten lava magma cracks
static void genElderflame(int w, int h, const float *lumas, uint8_t *pix, uint8_t pal[768]) {
    buildRamps(pal, {
        { hexRGB(0x211412), 80, 0.22f, 1.24f }, // 0..79 charred obsidian scales
        { hexRGB(0x4E2018), 48, 0.30f, 1.25f }, // 80..127 scorched ember rim
        { hexRGB(0xFF4208), 64, 0.72f, 1.15f }, // 128..191 molten orange lava
        { hexRGB(0xFFE842), 64, 0.85f, 1.10f }, // 192..255 incandescent magma core
    });
    buildEmissiveRamp(pal, 128, 64, hexRGB(0xA81600), hexRGB(0xFF6A14));
    buildEmissiveRamp(pal, 192, 64, hexRGB(0xFF8C14), hexRGB(0xFFF69E));
    for (int y = 0; y < h; y++) {
        float v = y / float(std::max(1, h - 1));
        for (int x = 0; x < w; x++) {
            float u = x / float(std::max(1, w - 1));
            int idx = y * w + x;
            float l = clampf(lumas[idx] + dither(x, y, 0.03f));
            // Overlapping dragon scale cells
            float sy = v * 11.0f;
            int row = (int)std::floor(sy);
            float sx = u * 16.0f + ((row & 1) ? 0.5f : 0.0f);
            float fx = sx - std::floor(sx) - 0.5f;
            float fy = sy - std::floor(sy) - 0.5f;
            float dist = std::sqrt(fx * fx + fy * fy);
            float lavaN = fbm(u * 6.0f, v * 6.0f, 3, 61);
            if (dist > 0.44f && lavaN > 0.38f)
                pix[idx] = (uint8_t)(192 + std::min(63, (int)(l * 63)));
            else if (dist > 0.38f && lavaN > 0.34f)
                pix[idx] = (uint8_t)(128 + std::min(63, (int)(l * 63)));
            else if (dist > 0.34f)
                pix[idx] = (uint8_t)(80 + std::min(47, (int)(l * 47)));
            else
                pix[idx] = (uint8_t)std::min(79, (int)(l * 79));
        }
    }
}

// 7. Valorant Ion — Clean pure sci-fi pearl white + titanium seams + electric blue plasma core
static void genIon(int w, int h, const float *lumas, uint8_t *pix, uint8_t pal[768]) {
    buildRamps(pal, {
        { hexRGB(0xF2F6FC), 96, 0.46f, 1.12f }, // 0..95 pure ceramic white
        { hexRGB(0x8896AB), 64, 0.32f, 1.20f }, // 96..159 matte titanium trim
        { hexRGB(0x18D2FF), 96, 0.78f, 1.15f }, // 160..255 glowing sky-blue plasma
    });
    buildEmissiveRamp(pal, 160, 96, hexRGB(0x0080FF), hexRGB(0xD0F8FF));
    for (int y = 0; y < h; y++) {
        float v = y / float(std::max(1, h - 1));
        for (int x = 0; x < w; x++) {
            float u = x / float(std::max(1, w - 1));
            int idx = y * w + x;
            float l = clampf(lumas[idx] + dither(x, y, 0.025f));
            float coreD = std::sqrt((u - 0.50f) * (u - 0.50f) * 0.55f + (v - 0.34f) * (v - 0.34f) * 2.2f);
            float stripe = std::fabs(v - 0.34f);
            if (coreD < 0.14f || (stripe < 0.022f && u > 0.12f && u < 0.88f))
                pix[idx] = (uint8_t)(160 + std::min(95, (int)((1.0f - coreD * 3.0f) * 95)));
            else if (std::fabs(v - 0.68f) < 0.025f || std::fabs(u - 0.24f) < 0.012f || std::fabs(u - 0.76f) < 0.012f || v > 0.84f)
                pix[idx] = (uint8_t)(96 + std::min(63, (int)(l * 63)));
            else
                pix[idx] = (uint8_t)std::min(95, (int)(l * 95));
        }
    }
}

// 8. Valorant Singularity — Faceted black cosmic shards + blazing violet-magenta black-hole fissures
static void genSingularity(int w, int h, const float *lumas, uint8_t *pix, uint8_t pal[768]) {
    buildRamps(pal, {
        { hexRGB(0x101018), 80, 0.20f, 1.22f }, // 0..79 cosmic void armor
        { hexRGB(0x2F2D45), 48, 0.30f, 1.25f }, // 80..127 beveled shard rim
        { hexRGB(0x8820FF), 64, 0.65f, 1.20f }, // 128..191 violet aura
        { hexRGB(0xFF4CE8), 64, 0.85f, 1.12f }, // 192..255 white-magenta singularity core
    });
    buildEmissiveRamp(pal, 128, 64, hexRGB(0x4A0AA8), hexRGB(0xA83CFF));
    buildEmissiveRamp(pal, 192, 64, hexRGB(0xE038FF), hexRGB(0xFFF0FF));
    for (int y = 0; y < h; y++) {
        float v = y / float(std::max(1, h - 1));
        for (int x = 0; x < w; x++) {
            float u = x / float(std::max(1, w - 1));
            int idx = y * w + x;
            float l = clampf(lumas[idx] + dither(x, y, 0.03f));
            // Voronoi-like angular shard cracks
            float sx = u * 7.0f, sy = v * 5.0f;
            int ix = (int)std::floor(sx), iy = (int)std::floor(sy);
            float d1 = 9.0f, d2 = 9.0f;
            for (int oy = -1; oy <= 1; oy++) {
                for (int ox = -1; ox <= 1; ox++) {
                    float px = ix + ox + 0.15f + 0.7f * hash2f(ix + ox, iy + oy, 81);
                    float py = iy + oy + 0.15f + 0.7f * hash2f(ix + ox, iy + oy, 82);
                    float d = std::hypot(sx - px, sy - py);
                    if (d < d1) { d2 = d1; d1 = d; }
                    else if (d < d2) { d2 = d; }
                }
            }
            float edge = d2 - d1;
            if (edge < 0.048f)
                pix[idx] = (uint8_t)(192 + std::min(63, (int)(l * 63)));
            else if (edge < 0.105f)
                pix[idx] = (uint8_t)(128 + std::min(63, (int)(l * 63)));
            else if (edge < 0.165f)
                pix[idx] = (uint8_t)(80 + std::min(47, (int)(l * 47)));
            else
                pix[idx] = (uint8_t)std::min(79, (int)(l * 79));
        }
    }
}

// 9. Valorant Kuronami — Storm indigo & titanium steel + flowing luminous cyan ninja waves
static void genKuronami(int w, int h, const float *lumas, uint8_t *pix, uint8_t pal[768]) {
    buildRamps(pal, {
        { hexRGB(0x1C2538), 80, 0.28f, 1.24f }, // 0..79 storm indigo
        { hexRGB(0x5A6A82), 64, 0.36f, 1.22f }, // 80..143 brushed steel
        { hexRGB(0x1498C8), 56, 0.55f, 1.22f }, // 144..199 deep wave cyan
        { hexRGB(0x78FFFF), 56, 0.80f, 1.12f }, // 200..255 glowing aqua crest
    });
    buildEmissiveRamp(pal, 200, 56, hexRGB(0x1CE8FF), hexRGB(0xE0FFFF));
    for (int y = 0; y < h; y++) {
        float v = y / float(std::max(1, h - 1));
        for (int x = 0; x < w; x++) {
            float u = x / float(std::max(1, w - 1));
            int idx = y * w + x;
            float l = clampf(lumas[idx] + dither(x, y, 0.03f));
            float wave = std::sin((u * 12.0f + 1.4f * std::sin(v * 7.0f + u * 3.0f) + fbm(u * 4.0f, v * 4.0f, 3, 93) * 2.5f) * PI);
            if (wave > 0.84f)
                pix[idx] = (uint8_t)(200 + std::min(55, (int)(l * 55)));
            else if (wave > 0.52f)
                pix[idx] = (uint8_t)(144 + std::min(55, (int)(l * 55)));
            else if (l > 0.58f)
                pix[idx] = (uint8_t)(80 + std::min(63, (int)(l * 63)));
            else
                pix[idx] = (uint8_t)std::min(79, (int)(l * 79));
        }
    }
}

// 10. Valorant Araxys — Interlocking dark-gold/obsidian alien diamond scales + amber-crimson energy slits
static void genAraxys(int w, int h, const float *lumas, uint8_t *pix, uint8_t pal[768]) {
    buildRamps(pal, {
        { hexRGB(0x1A1816), 80, 0.24f, 1.24f }, // 0..79 alien obsidian
        { hexRGB(0x9E7C38), 64, 0.34f, 1.26f }, // 80..143 antique bronze-gold
        { hexRGB(0xFF6A10), 64, 0.72f, 1.18f }, // 144..207 amber plasma slit
        { hexRGB(0xFFDF5C), 48, 0.84f, 1.10f }, // 208..255 bright alien core
    });
    buildEmissiveRamp(pal, 144, 64, hexRGB(0xC42808), hexRGB(0xFF7E1C));
    buildEmissiveRamp(pal, 208, 48, hexRGB(0xFFA020), hexRGB(0xFFF6A0));
    for (int y = 0; y < h; y++) {
        float v = y / float(std::max(1, h - 1));
        for (int x = 0; x < w; x++) {
            float u = x / float(std::max(1, w - 1));
            int idx = y * w + x;
            float l = clampf(lumas[idx] + dither(x, y, 0.03f));
            float fx = std::fmod(u * 12.0f, 1.0f) - 0.5f;
            float fy = std::fmod(v * 8.0f, 1.0f) - 0.5f;
            float diam = std::fabs(fx) + std::fabs(fy);
            if (diam > 0.44f && diam < 0.50f)
                pix[idx] = (uint8_t)(208 + std::min(47, (int)(l * 47)));
            else if (diam > 0.39f && diam <= 0.44f)
                pix[idx] = (uint8_t)(144 + std::min(63, (int)(l * 63)));
            else if (diam > 0.25f)
                pix[idx] = (uint8_t)(80 + std::min(63, (int)(l * 63)));
            else
                pix[idx] = (uint8_t)std::min(79, (int)(l * 79));
        }
    }
}

// 11. Valorant Prelude Chaos — Forged dark metal plates + intense purple plasma conduits + bronze trim
static void genPreludeChaos(int w, int h, const float *lumas, uint8_t *pix, uint8_t pal[768]) {
    buildRamps(pal, {
        { hexRGB(0x1B191E), 80, 0.24f, 1.24f }, // 0..79 forged iron
        { hexRGB(0x6E5438), 48, 0.32f, 1.25f }, // 80..127 heavy bronze trim
        { hexRGB(0x8E24FF), 64, 0.68f, 1.20f }, // 128..191 chaos violet
        { hexRGB(0xE892FF), 64, 0.84f, 1.12f }, // 192..255 bright plasma
    });
    buildEmissiveRamp(pal, 128, 64, hexRGB(0x520CC4), hexRGB(0xA444FF));
    buildEmissiveRamp(pal, 192, 64, hexRGB(0xD468FF), hexRGB(0xFFF0FF));
    for (int y = 0; y < h; y++) {
        float v = y / float(std::max(1, h - 1));
        for (int x = 0; x < w; x++) {
            float u = x / float(std::max(1, w - 1));
            int idx = y * w + x;
            float l = clampf(lumas[idx] + dither(x, y, 0.03f));
            float conduit = std::fabs(std::sin((u * 5.0f - v * 2.5f) * PI));
            float rib = std::fabs(std::sin(u * 28.0f));
            if ((v > 0.26f && v < 0.44f && conduit < 0.22f) || std::fabs(v - 0.35f) < 0.018f)
                pix[idx] = (uint8_t)(192 + std::min(63, (int)(l * 63)));
            else if (v > 0.22f && v < 0.48f && conduit < 0.40f)
                pix[idx] = (uint8_t)(128 + std::min(63, (int)(l * 63)));
            else if (std::fabs(v - 0.20f) < 0.025f || std::fabs(v - 0.50f) < 0.025f || (rib < 0.08f && v > 0.65f))
                pix[idx] = (uint8_t)(80 + std::min(47, (int)(l * 47)));
            else
                pix[idx] = (uint8_t)std::min(79, (int)(l * 79));
        }
    }
}

// 12. Valorant Champions — Jet-black VCT body + mirror 24K gold shards + blazing crimson aura trim
static void genChampions(int w, int h, const float *lumas, uint8_t *pix, uint8_t pal[768]) {
    buildRamps(pal, {
        { hexRGB(0x14151A), 80, 0.22f, 1.20f }, // 0..79 matte VCT black
        { hexRGB(0xF5BE28), 96, 0.40f, 1.32f }, // 80..175 mirror 24K gold
        { hexRGB(0xFF1F38), 80, 0.72f, 1.18f }, // 176..255 blazing champions crimson
    });
    buildEmissiveRamp(pal, 176, 80, hexRGB(0xB8081C), hexRGB(0xFF7082));
    for (int y = 0; y < h; y++) {
        float v = y / float(std::max(1, h - 1));
        for (int x = 0; x < w; x++) {
            float u = x / float(std::max(1, w - 1));
            int idx = y * w + x;
            float l = clampf(lumas[idx] + dither(x, y, 0.03f));
            // Bold V-shaped geometric championship shards
            float d1 = std::fmod(std::fabs(u - 0.5f) * 2.2f + v * 0.85f, 1.0f);
            if ((d1 > 0.24f && d1 < 0.275f) || (v > 0.04f && v < 0.072f))
                pix[idx] = (uint8_t)(176 + std::min(79, (int)(l * 79)));
            else if ((d1 >= 0.275f && d1 < 0.44f) || (d1 > 0.76f && d1 < 0.90f))
                pix[idx] = (uint8_t)(80 + std::min(95, (int)(l * 95)));
            else
                pix[idx] = (uint8_t)std::min(79, (int)(l * 79));
        }
    }
}

struct SkinDef { const char *name; SkinGenFn fn; };
static const SkinDef kValorantSkins[12] = {
    { "valorant_prime",         genPrime },
    { "valorant_reaver",        genReaver },
    { "valorant_oni",           genOni },
    { "valorant_glitchpop",     genGlitchpop },
    { "valorant_rgx_11z_pro",   genRGX },
    { "valorant_elderflame",    genElderflame },
    { "valorant_ion",           genIon },
    { "valorant_singularity",   genSingularity },
    { "valorant_kuronami",      genKuronami },
    { "valorant_araxys",        genAraxys },
    { "valorant_prelude_chaos", genPreludeChaos },
    { "valorant_champions",     genChampions },
};

static bool shouldSkipTex(const char *name) {
    std::string ln;
    for (const char *p = name; *p; p++) ln.push_back((char)std::tolower((unsigned char)*p));
    if (ln.rfind("view_glove", 0) == 0 || ln.rfind("view_finger", 0) == 0 || ln.rfind("view_skin", 0) == 0)
        return true;
    if (ln == "glove.bmp" || ln == "skin.bmp" || ln == "reticle.bmp")
        return true;
    return false;
}

static std::vector<float> computeNormLuma(const uint8_t *pix, int count, const uint8_t *pal, bool liftKnife) {
    float palL[256];
    for (int i = 0; i < 256; i++)
        palL[i] = (0.299f * pal[i * 3] + 0.587f * pal[i * 3 + 1] + 0.114f * pal[i * 3 + 2]) / 255.0f;
    std::vector<float> raw(count);
    for (int i = 0; i < count; i++) raw[i] = palL[pix[i]];
    std::vector<float> srt = raw;
    std::sort(srt.begin(), srt.end());
    float lo = srt[(size_t)(count * 0.05)];
    float hi = srt[(size_t)(count * 0.96)];
    float span = hi - lo;
    std::vector<float> out(count);
    for (int i = 0; i < count; i++) {
        float v = (span < 0.08f) ? clampf(0.35f + raw[i] * 0.8f) : clampf(0.10f + 0.90f * ((raw[i] - lo) / span));
        if (liftKnife) v = clampf(0.22f + 0.78f * std::pow(v, 0.78f));
        out[i] = v;
    }
    return out;
}

static std::vector<uint8_t> readFile(const std::string &path) {
    FILE *f = std::fopen(path.c_str(), "rb");
    if (!f) return {};
    std::fseek(f, 0, SEEK_END);
    long sz = std::ftell(f);
    std::fseek(f, 0, SEEK_SET);
    std::vector<uint8_t> buf(sz);
    if (sz > 0) std::fread(buf.data(), 1, sz, f);
    std::fclose(f);
    return buf;
}

static void writeFile(const std::string &path, const std::vector<uint8_t> &buf) {
    FILE *f = std::fopen(path.c_str(), "wb");
    if (!f) { std::fprintf(stderr, "Failed to write %s\n", path.c_str()); std::exit(1); }
    std::fwrite(buf.data(), 1, buf.size(), f);
    std::fclose(f);
}

static void validateMDL(const std::vector<uint8_t> &data, size_t expectedSize, const std::string &path) {
    if (data.size() != expectedSize || data.size() < 244 || std::memcmp(data.data(), "IDST", 4) != 0) {
        std::fprintf(stderr, "VALIDATION FAILED (header/size): %s\n", path.c_str());
        std::exit(1);
    }
    int32_t ver = 0, numtex = 0, texidx = 0;
    std::memcpy(&ver, data.data() + 4, 4);
    std::memcpy(&numtex, data.data() + 180, 4);
    std::memcpy(&texidx, data.data() + 184, 4);
    if (ver != 10 || numtex <= 0 || numtex >= 256) {
        std::fprintf(stderr, "VALIDATION FAILED (ver/numtex): %s\n", path.c_str());
        std::exit(1);
    }
    for (int i = 0; i < numtex; i++) {
        int32_t w = 0, h = 0, idx = 0;
        std::memcpy(&w, data.data() + texidx + i * 80 + 68, 4);
        std::memcpy(&h, data.data() + texidx + i * 80 + 72, 4);
        std::memcpy(&idx, data.data() + texidx + i * 80 + 76, 4);
        if (w <= 0 || h <= 0 || (size_t)idx + (size_t)w * h + 768 > data.size()) {
            std::fprintf(stderr, "VALIDATION FAILED (tex bounds): %s\n", path.c_str());
            std::exit(1);
        }
    }
}

static int applyValorantSkinsToMDL(const std::string &srcPath, const std::string &dstDir, bool liftKnife, const char *overrideInternalName) {
    auto donor = readFile(srcPath);
    if (donor.empty()) {
        std::fprintf(stderr, "MISSING DONOR: %s\n", srcPath.c_str());
        std::exit(1);
    }
    _mkdir(dstDir.c_str());

    int32_t numtex = 0, texidx = 0;
    std::memcpy(&numtex, donor.data() + 180, 4);
    std::memcpy(&texidx, donor.data() + 184, 4);

    struct TexInfo { int off, w, h, dataIdx; std::vector<float> lumas; };
    std::vector<TexInfo> textures;
    for (int i = 0; i < numtex; i++) {
        int off = texidx + i * 80;
        char name[65] = {};
        std::memcpy(name, donor.data() + off, 64);
        if (shouldSkipTex(name)) continue;
        int32_t w = 0, h = 0, idx = 0;
        std::memcpy(&w, donor.data() + off + 68, 4);
        std::memcpy(&h, donor.data() + off + 72, 4);
        std::memcpy(&idx, donor.data() + off + 76, 4);
        TexInfo ti;
        ti.off = off; ti.w = w; ti.h = h; ti.dataIdx = idx;
        ti.lumas = computeNormLuma(donor.data() + idx, w * h, donor.data() + idx + w * h, liftKnife);
        textures.push_back(std::move(ti));
    }

    int count = 0;
    for (const auto &sk : kValorantSkins) {
        std::vector<uint8_t> buf = donor;
        if (overrideInternalName) {
            std::memset(buf.data() + 8, 0, 64);
            std::strncpy((char *)buf.data() + 8, overrideInternalName, 63);
        }
        for (const auto &ti : textures) {
            uint8_t pal[768];
            sk.fn(ti.w, ti.h, ti.lumas.data(), buf.data() + ti.dataIdx, pal);
            std::memcpy(buf.data() + ti.dataIdx + ti.w * ti.h, pal, 768);
            int32_t flags = 0;
            std::memcpy(&flags, buf.data() + ti.off + 64, 4);
            flags &= ~0x0002; // clear chrome flag for crisp UV-mapped finishes
            std::memcpy(buf.data() + ti.off + 64, &flags, 4);
        }
        std::string dstPath = dstDir + "\\" + sk.name + ".mdl";
        writeFile(dstPath, buf);
        validateMDL(buf, donor.size(), dstPath);
        count++;
    }
    return count;
}

int main() {
    std::string modelsDir = "c:\\Users\\yufdm\\Desktop\\CS16_Xash\\cstrike\\models";
    std::string skinsDir = modelsDir + "\\skins";
    std::string scratchDir = "C:\\Users\\yufdm\\.gemini\\antigravity\\brain\\f6d477ae-554c-4900-99c0-c92ebea796bf\\scratch";

    const char *weapons[] = {
        "ak47", "m4a1", "awp", "deagle", "usp", "glock18", "knife",
        "famas", "galil", "mp5", "p90", "scout", "aug", "sg552",
        "fiveseven", "elite", "xm1014", "ump45"
    };
    const char *customKnives[] = {
        "karambit", "butterfly", "m9_bayonet", "talon", "skeleton", "stiletto"
    };

    int total = 0;
    for (const char *w : weapons) {
        bool isKnife = (std::strcmp(w, "knife") == 0);
        int n = applyValorantSkinsToMDL(
            modelsDir + "\\v_" + w + ".mdl",
            skinsDir + "\\" + w,
            isKnife,
            isKnife ? "v_knife.mdl" : nullptr
        );
        std::printf("OK weapon %-10s: +%d Valorant skins\n", w, n);
        total += n;
    }
    for (const char *k : customKnives) {
        int n = applyValorantSkinsToMDL(
            skinsDir + "\\knife_" + k + "\\default.mdl",
            skinsDir + "\\knife_" + k,
            false,
            nullptr
        );
        std::printf("OK knife_%-11s: +%d Valorant skins\n", k, n);
        total += n;
    }

    // Export 4x3 visual contact sheet (each swatch 256x192 -> 1024x576)
    const int SW = 256, SH = 192;
    const int CW = SW * 4, CH = SH * 3;
    std::vector<uint8_t> sheet(CW * CH * 3, 0);
    std::vector<float> dummyLuma(SW * SH);
    for (int y = 0; y < SH; y++) {
        float v = y / float(SH - 1);
        for (int x = 0; x < SW; x++) {
            float u = x / float(SW - 1);
            dummyLuma[y * SW + x] = clampf(0.45f + 0.40f * std::sin(u * PI) + 0.15f * std::cos(v * PI * 2.0f));
        }
    }
    std::vector<uint8_t> pix(SW * SH);
    for (int i = 0; i < 12; i++) {
        uint8_t pal[768];
        kValorantSkins[i].fn(SW, SH, dummyLuma.data(), pix.data(), pal);
        int gx = (i % 4) * SW, gy = (i / 4) * SH;
        for (int y = 0; y < SH; y++) {
            for (int x = 0; x < SW; x++) {
                uint8_t p = pix[y * SW + x];
                int dst = ((gy + y) * CW + (gx + x)) * 3;
                sheet[dst + 0] = pal[p * 3 + 2]; // B
                sheet[dst + 1] = pal[p * 3 + 1]; // G
                sheet[dst + 2] = pal[p * 3 + 0]; // R
            }
        }
    }
    FILE *tf = std::fopen((scratchDir + "\\valorant_skins_preview.tga").c_str(), "wb");
    if (tf) {
        uint8_t hdr[18] = {};
        hdr[2] = 2;
        hdr[12] = (uint8_t)(CW & 0xFF); hdr[13] = (uint8_t)((CW >> 8) & 0xFF);
        hdr[14] = (uint8_t)(CH & 0xFF); hdr[15] = (uint8_t)((CH >> 8) & 0xFF);
        hdr[16] = 24; hdr[17] = 0x20;
        std::fwrite(hdr, 1, 18, tf);
        std::fwrite(sheet.data(), 1, sheet.size(), tf);
        std::fclose(tf);
    }

    std::printf("DONE! Generated & validated %d Valorant skin MDLs.\n", total);
    return 0;
}
