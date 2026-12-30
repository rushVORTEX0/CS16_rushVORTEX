// Fast Ray-Traced Seamless 512x512 HD Skybox Generator for Xash3D / CS 1.6 (by rushVORTEX)
// Outputs 10 custom skyboxes (60 uncompressed 24-bit top-left TGA files) to cstrike/gfx/env/rv_*.tga
// Exact GoldSrc/Xash3D cubemap basis verified edge-by-edge against Des*.tga.

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <algorithm>
#include <direct.h>

static constexpr int SZ = 512;
static constexpr float PI = 3.14159265358979323846f;

struct Vec3 {
    float x, y, z;
    Vec3() : x(0), y(0), z(0) {}
    Vec3(float a, float b, float c) : x(a), y(b), z(c) {}
    Vec3 operator+(const Vec3 &o) const { return Vec3(x + o.x, y + o.y, z + o.z); }
    Vec3 operator-(const Vec3 &o) const { return Vec3(x - o.x, y - o.y, z - o.z); }
    Vec3 operator*(float s) const { return Vec3(x * s, y * s, z * s); }
    Vec3 operator*(const Vec3 &o) const { return Vec3(x * o.x, y * o.y, z * o.z); }
};

static inline float dot(const Vec3 &a, const Vec3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline Vec3 cross(const Vec3 &a, const Vec3 &b) {
    return Vec3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}
static inline float len(const Vec3 &a) { return std::sqrt(dot(a, a)); }
static inline Vec3 normalize(const Vec3 &a) {
    float l = len(a);
    return (l > 1e-6f) ? a * (1.0f / l) : Vec3(0, 0, 1);
}
static inline float clampf(float v, float lo = 0.0f, float hi = 1.0f) {
    return v < lo ? lo : (v > hi ? hi : v);
}
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline Vec3 lerp3(const Vec3 &a, const Vec3 &b, float t) {
    return Vec3(lerpf(a.x, b.x, t), lerpf(a.y, b.y, t), lerpf(a.z, b.z, t));
}
static inline float smoothstep(float e0, float e1, float x) {
    float t = clampf((x - e0) / (e1 - e0));
    return t * t * (3.0f - 2.0f * t);
}

// Fast deterministic 3D integer hash -> [0, 1]
static inline uint32_t hash3i(int x, int y, int z, uint32_t seed = 0) {
    uint32_t h = (uint32_t)(x * 374761393) ^ (uint32_t)(y * 668265263) ^ (uint32_t)(z * 2147483647) ^ (seed * 1274126177u);
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}
static inline float hash3f(int x, int y, int z, uint32_t seed = 0) {
    return (hash3i(x, y, z, seed) & 0x00FFFFFF) / float(0x01000000);
}

static float noise3(const Vec3 &p, uint32_t seed = 0) {
    int ix = (int)std::floor(p.x), iy = (int)std::floor(p.y), iz = (int)std::floor(p.z);
    float fx = p.x - ix, fy = p.y - iy, fz = p.z - iz;
    float ux = fx * fx * (3.0f - 2.0f * fx);
    float uy = fy * fy * (3.0f - 2.0f * fy);
    float uz = fz * fz * (3.0f - 2.0f * fz);

    float n000 = hash3f(ix,   iy,   iz,   seed);
    float n100 = hash3f(ix+1, iy,   iz,   seed);
    float n010 = hash3f(ix,   iy+1, iz,   seed);
    float n110 = hash3f(ix+1, iy+1, iz,   seed);
    float n001 = hash3f(ix,   iy,   iz+1, seed);
    float n101 = hash3f(ix+1, iy,   iz+1, seed);
    float n011 = hash3f(ix,   iy+1, iz+1, seed);
    float n111 = hash3f(ix+1, iy+1, iz+1, seed);

    float x00 = lerpf(n000, n100, ux);
    float x10 = lerpf(n010, n110, ux);
    float x01 = lerpf(n001, n101, ux);
    float x11 = lerpf(n011, n111, ux);
    return lerpf(lerpf(x00, x10, uy), lerpf(x01, x11, uy), uz);
}

static float fbm3(Vec3 p, int octaves = 5, uint32_t seed = 0) {
    float val = 0.0f, amp = 0.5f, norm = 0.0f;
    for (int i = 0; i < octaves; i++) {
        val += amp * noise3(p, seed + i * 31u);
        norm += amp;
        p = p * 2.03f + Vec3(1.7f, -2.3f, 0.9f);
        amp *= 0.5f;
    }
    return val / norm;
}

// Multi-layer seamless 3D starfield with crisp tiny stars + hero 4-point sparkle flares!
static Vec3 evalStars(const Vec3 &d, float density, float brightness, uint32_t seed) {
    Vec3 col(0, 0, 0);

    // Layer 1: Dense pinpoint stars
    {
        float scale = 58.0f;
        Vec3 sp = d * scale;
        int ix = (int)std::floor(sp.x), iy = (int)std::floor(sp.y), iz = (int)std::floor(sp.z);
        for (int ox = -1; ox <= 1; ox++) {
            for (int oy = -1; oy <= 1; oy++) {
                for (int oz = -1; oz <= 1; oz++) {
                    int cx = ix + ox, cy = iy + oy, cz = iz + oz;
                    float rnd = hash3f(cx, cy, cz, seed + 1);
                    if (rnd > density) continue;
                    Vec3 starPos(
                        cx + 0.15f + 0.70f * hash3f(cx, cy, cz, seed + 2),
                        cy + 0.15f + 0.70f * hash3f(cx, cy, cz, seed + 3),
                        cz + 0.15f + 0.70f * hash3f(cx, cy, cz, seed + 4)
                    );
                    float dist = len(sp - starPos);
                    if (dist < 0.22f) {
                        float core = std::exp(-dist * dist * 165.0f);
                        float glow = std::exp(-dist * dist * 28.0f) * 0.35f;
                        float mag = 0.35f + 0.65f * hash3f(cx, cy, cz, seed + 5);
                        float tint = hash3f(cx, cy, cz, seed + 6);
                        Vec3 scol = lerp3(Vec3(0.76f, 0.85f, 1.0f), Vec3(1.0f, 0.90f, 0.82f), tint);
                        col = col + scol * ((core + glow) * mag * brightness);
                    }
                }
            }
        }
    }

    // Layer 2: Bright hero stars with delicate 4-point cross flares (matching reference image!)
    {
        float scale = 19.0f;
        Vec3 sp = d * scale;
        int ix = (int)std::floor(sp.x), iy = (int)std::floor(sp.y), iz = (int)std::floor(sp.z);
        Vec3 upRef = (std::fabs(d.z) < 0.9f) ? Vec3(0, 0, 1) : Vec3(1, 0, 0);
        Vec3 right = normalize(cross(d, upRef));
        Vec3 up = normalize(cross(right, d));
        for (int ox = -1; ox <= 1; ox++) {
            for (int oy = -1; oy <= 1; oy++) {
                for (int oz = -1; oz <= 1; oz++) {
                    int cx = ix + ox, cy = iy + oy, cz = iz + oz;
                    float rnd = hash3f(cx, cy, cz, seed + 91);
                    if (rnd > density * 0.42f) continue;
                    Vec3 starPos(
                        cx + 0.2f + 0.6f * hash3f(cx, cy, cz, seed + 92),
                        cy + 0.2f + 0.6f * hash3f(cx, cy, cz, seed + 93),
                        cz + 0.2f + 0.6f * hash3f(cx, cy, cz, seed + 94)
                    );
                    Vec3 diff = sp - starPos;
                    float dist = len(diff);
                    if (dist < 0.48f) {
                        float core = std::exp(-dist * dist * 130.0f);
                        float halo = std::exp(-dist * dist * 18.0f) * 0.55f;
                        float px = std::fabs(dot(diff, right));
                        float py = std::fabs(dot(diff, up));
                        float flare = std::exp(-px * 42.0f - py * 6.5f) * 0.72f
                                    + std::exp(-py * 42.0f - px * 6.5f) * 0.72f;
                        float mag = 0.65f + 0.55f * hash3f(cx, cy, cz, seed + 95);
                        Vec3 scol = lerp3(Vec3(0.84f, 0.90f, 1.0f), Vec3(1.0f, 0.88f, 1.0f), hash3f(cx, cy, cz, seed + 96));
                        col = col + scol * ((core + halo + flare) * mag * brightness);
                    }
                }
            }
        }
    }
    return col;
}

struct RingedPlanet {
    Vec3 dir;         // normalized center direction from viewer
    float dist;       // distance to planet center (e.g. 3.0)
    float radius;     // globe radius
    bool hasRings;
    Vec3 ringNormal;  // normalized ring plane normal
    float rIn, rOut;  // inner & outer ring radii
    Vec3 lightDir;    // normalized direction to sun
    Vec3 colA, colB, colC; // swirling band colors
    Vec3 rimCol;      // atmospheric rim glow color
    Vec3 ringColA, ringColB;
    uint32_t seed;
};

// Analytic ray-sphere + ray-plane ring intersection with Cassini gap & planet shadow!
static bool renderPlanet(const Vec3 &d, const RingedPlanet &p, Vec3 &outCol, float &outAlpha) {
    Vec3 pc = p.dir * p.dist;
    float b = dot(d, pc);
    float disc = b * b - (dot(pc, pc) - p.radius * p.radius);
    float tSphere = -1.0f;
    bool hitSphere = false;
    if (disc >= 0.0f) {
        float t = b - std::sqrt(disc);
        if (t > 0.0f) { tSphere = t; hitSphere = true; }
    }

    // Check ray-plane ring intersection
    float tRing = -1.0f;
    bool hitRing = false;
    float ringR = 0.0f;
    Vec3 ringHit;
    if (p.hasRings) {
        float denom = dot(d, p.ringNormal);
        if (std::fabs(denom) > 1e-4f) {
            float t = dot(pc, p.ringNormal) / denom;
            if (t > 0.0f) {
                Vec3 hp = d * t;
                float r = len(hp - pc);
                if (r >= p.rIn && r <= p.rOut) {
                    tRing = t;
                    ringR = r;
                    ringHit = hp;
                    hitRing = true;
                }
            }
        }
    }

    // Soft atmospheric halo around globe even outside hit
    float angDist = len(d - p.dir * std::max(0.0f, dot(d, p.dir)));
    float haloR = p.radius / p.dist;
    float halo = (dot(d, p.dir) > 0.0f) ? std::exp(-std::pow(std::max(0.0f, angDist - haloR * 0.90f) / (haloR * 0.65f), 2.0f)) * 0.42f : 0.0f;

    outCol = p.rimCol * halo;
    outAlpha = clampf(halo * 0.85f);

    if (!hitSphere && !hitRing)
        return halo > 0.005f;

    Vec3 sphCol(0, 0, 0);
    if (hitSphere) {
        Vec3 hp = d * tSphere;
        Vec3 n = normalize(hp - pc);
        // Gas giant latitude bands along ringNormal axis
        Vec3 ax = p.hasRings ? p.ringNormal : normalize(Vec3(0.2f, 0.3f, 1.0f));
        float lat = dot(n, ax);
        float turb = fbm3(n * 3.4f, 4, p.seed) * 0.38f + fbm3(n * 8.5f + Vec3(0, 0, lat * 4.0f), 3, p.seed + 7) * 0.14f;
        float band = 0.5f + 0.5f * std::sin((lat * 9.5f + turb * 5.2f) * PI * 0.5f);
        float band2 = 0.5f + 0.5f * std::cos((lat * 18.0f - turb * 3.8f) * PI * 0.5f);
        Vec3 albedo = lerp3(p.colA, p.colB, band);
        albedo = lerp3(albedo, p.colC, band2 * 0.55f);

        float ndl = clampf(dot(n, p.lightDir) * 0.72f + 0.34f, 0.12f, 1.0f);
        float fres = std::pow(clampf(1.0f - std::max(0.0f, dot(n, d * -1.0f))), 3.0f);
        sphCol = albedo * (ndl * 1.15f) + p.rimCol * (fres * 0.95f);
    }

    Vec3 rngCol(0, 0, 0);
    float rngAlpha = 0.0f;
    if (hitRing) {
        float rt = (ringR - p.rIn) / (p.rOut - p.rIn);
        // Crisp multi-band rings with authentic Cassini gap!
        float rings = 0.55f + 0.45f * std::sin(rt * 54.0f) * 0.6f + 0.25f * std::cos(rt * 118.0f);
        float cassini = 1.0f - smoothstep(0.56f, 0.59f, rt) * (1.0f - smoothstep(0.66f, 0.69f, rt));
        float gap2 = 1.0f - smoothstep(0.24f, 0.255f, rt) * (1.0f - smoothstep(0.28f, 0.295f, rt)) * 0.7f;
        float edgeFade = smoothstep(0.0f, 0.06f, rt) * (1.0f - smoothstep(0.92f, 1.0f, rt));
        rngAlpha = clampf(edgeFade * cassini * gap2 * (0.48f + 0.42f * rings), 0.0f, 0.92f);

        // Planet shadow cast onto back ring
        float shadow = 1.0f;
        Vec3 toP = pc - ringHit;
        float proj = dot(toP, p.lightDir);
        if (proj > 0.0f) {
            float perp = len(toP - p.lightDir * proj);
            shadow = lerp3(Vec3(0.22f, 0.22f, 0.22f), Vec3(1.0f, 1.0f, 1.0f), smoothstep(p.radius * 0.88f, p.radius * 1.08f, perp)).x;
        }
        rngCol = lerp3(p.ringColA, p.ringColB, clampf(0.5f + 0.5f * std::sin(rt * 22.0f))) * (shadow * 1.12f);
    }

    if (hitSphere && hitRing) {
        if (tRing < tSphere) {
            // Ring in front of planet
            outCol = lerp3(sphCol, rngCol, rngAlpha);
            outAlpha = 1.0f;
        } else {
            // Planet in front of ring
            outCol = sphCol;
            outAlpha = 1.0f;
        }
    } else if (hitSphere) {
        outCol = sphCol;
        outAlpha = 1.0f;
    } else {
        outCol = lerp3(outCol, rngCol, rngAlpha);
        outAlpha = clampf(outAlpha + rngAlpha * (1.0f - outAlpha));
    }
    return true;
}

// Simple atmospheric moon
static bool renderMoon(const Vec3 &d, const Vec3 &mDir, float angRad, const Vec3 &colLo, const Vec3 &colHi, const Vec3 &lightDir, uint32_t seed, Vec3 &outCol, float &outAlpha) {
    float c = dot(d, mDir);
    if (c < 0.5f) return false;
    Vec3 diff = d - mDir * c;
    float dist = len(diff);
    float glow = std::exp(-std::pow(std::max(0.0f, dist - angRad * 0.9f) / (angRad * 0.9f), 2.0f)) * 0.35f;
    if (dist > angRad) {
        outCol = colHi * glow;
        outAlpha = glow;
        return glow > 0.005f;
    }
    float nz = std::sqrt(std::max(0.0f, angRad * angRad - dist * dist));
    Vec3 n = normalize(diff + mDir * nz);
    float craters = fbm3(n * 5.2f, 4, seed);
    float ndl = clampf(dot(n, lightDir) * 0.85f + 0.22f, 0.08f, 1.0f);
    outCol = lerp3(colLo, colHi, craters) * ndl;
    outAlpha = 1.0f;
    return true;
}

// Exact verified GoldSrc/Xash3D cubemap face direction
static Vec3 faceDir(int face, float u, float v) {
    switch (face) {
    case 0: return normalize(Vec3( 1.0f,  u,  v)); // ft
    case 1: return normalize(Vec3(-u,  1.0f,  v)); // lf
    case 2: return normalize(Vec3(-1.0f, -u,  v)); // bk
    case 3: return normalize(Vec3( u, -1.0f,  v)); // rt
    case 4: return normalize(Vec3( u,  v,  1.0f)); // up
    default:return normalize(Vec3( u, -v, -1.0f)); // dn
    }
}

static const char *kFaceSuf[6] = { "ft", "lf", "bk", "rt", "up", "dn" };

static inline uint8_t toByte(float x) {
    float v = clampf(x, 0.0f, 1.0f) * 255.0f + 0.5f;
    return (uint8_t)(v > 255.0f ? 255 : (v < 0.0f ? 0 : v));
}

static void writeTGA24(const std::string &path, int w, int h, const std::vector<uint8_t> &bgr) {
    FILE *f = std::fopen(path.c_str(), "wb");
    if (!f) { std::fprintf(stderr, "Failed to write %s\n", path.c_str()); std::exit(1); }
    uint8_t hdr[18] = {};
    hdr[2] = 2; // uncompressed true-color
    hdr[12] = (uint8_t)(w & 0xFF); hdr[13] = (uint8_t)((w >> 8) & 0xFF);
    hdr[14] = (uint8_t)(h & 0xFF); hdr[15] = (uint8_t)((h >> 8) & 0xFF);
    hdr[16] = 24;
    hdr[17] = 0x20; // top-left origin
    std::fwrite(hdr, 1, 18, f);
    std::fwrite(bgr.data(), 1, bgr.size(), f);
    std::fclose(f);
}

// --- 10 Skybox Shaders ---

static Vec3 shadeSky(int id, const Vec3 &d) {
    float elev = clampf(d.z * 0.5f + 0.5f);
    float up = clampf(d.z, 0.0f, 1.0f);

    switch (id) {
    case 0: { // rv_cosmic_saturn — FAITHFUL TO USER'S REFERENCE SCREENSHOT!
        Vec3 base = lerp3(Vec3(0.06f, 0.05f, 0.22f), Vec3(0.03f, 0.03f, 0.14f), elev);
        // Dramatic purple/magenta volumetric nebulae clouds
        float n1 = fbm3(d * 2.6f + Vec3(0.8f, -0.4f, 0.2f), 5, 11);
        float n2 = fbm3(d * 4.2f + Vec3(-1.3f, 0.9f, 0.5f), 4, 37);
        float neb = smoothstep(0.40f, 0.78f, n1) * (0.45f + 0.55f * n2);
        Vec3 col = base
            + lerp3(Vec3(0.46f, 0.14f, 0.68f), Vec3(0.78f, 0.26f, 0.92f), n2) * (neb * 0.78f)
            + Vec3(0.10f, 0.24f, 0.56f) * (smoothstep(0.42f, 0.85f, fbm3(d * 3.1f + Vec3(2.2f, 1.4f, -0.6f), 4, 73)) * 0.36f);

        col = col + evalStars(d, 0.055f, 0.95f, 100);

        // Secondary small moon upper-left
        Vec3 mCol; float mA;
        if (renderMoon(d, normalize(Vec3(0.86f, -0.30f, 0.42f)), 0.075f, Vec3(0.28f, 0.30f, 0.42f), Vec3(0.78f, 0.82f, 0.96f), normalize(Vec3(0.4f, 0.7f, 0.6f)), 51, mCol, mA))
            col = lerp3(col, mCol, mA);

        // Hero Ringed Lavender-Cyan Saturn Planet in ft right-upper sky!
        RingedPlanet sat;
        sat.dir = normalize(Vec3(0.82f, 0.30f, 0.34f));
        sat.dist = 3.0f;
        sat.radius = 0.62f;
        sat.hasRings = true;
        sat.ringNormal = normalize(Vec3(0.16f, -0.32f, 0.93f));
        sat.rIn = 0.80f;
        sat.rOut = 1.46f;
        sat.lightDir = normalize(Vec3(-0.35f, -0.55f, 0.75f));
        sat.colA = Vec3(0.56f, 0.46f, 0.95f);
        sat.colB = Vec3(0.86f, 0.64f, 0.98f);
        sat.colC = Vec3(0.46f, 0.86f, 1.00f);
        sat.rimCol = Vec3(0.66f, 0.56f, 1.00f);
        sat.ringColA = Vec3(0.72f, 0.76f, 0.98f);
        sat.ringColB = Vec3(0.95f, 0.88f, 1.00f);
        sat.seed = 202;
        Vec3 pCol; float pA;
        if (renderPlanet(d, sat, pCol, pA))
            col = lerp3(col, pCol, pA);
        return col;
    }

    case 1: { // rv_nebula_crimson
        Vec3 col = lerp3(Vec3(0.08f, 0.02f, 0.03f), Vec3(0.03f, 0.01f, 0.04f), elev);
        float n1 = fbm3(d * 2.8f + Vec3(0.4f, 1.1f, -0.3f), 5, 19);
        float n2 = fbm3(d * 5.0f + Vec3(-0.8f, 0.4f, 1.2f), 4, 47);
        float neb = smoothstep(0.36f, 0.78f, n1) * (0.5f + 0.5f * n2);
        col = col + lerp3(Vec3(0.70f, 0.06f, 0.12f), Vec3(1.00f, 0.48f, 0.16f), n2) * (neb * 0.88f);
        col = col + evalStars(d, 0.048f, 0.85f, 200);

        RingedPlanet p;
        p.dir = normalize(Vec3(0.84f, 0.24f, 0.34f));
        p.dist = 3.0f; p.radius = 0.55f; p.hasRings = true;
        p.ringNormal = normalize(Vec3(-0.18f, -0.36f, 0.91f));
        p.rIn = 0.72f; p.rOut = 1.28f;
        p.lightDir = normalize(Vec3(-0.45f, -0.50f, 0.72f));
        p.colA = Vec3(0.55f, 0.08f, 0.12f);
        p.colB = Vec3(0.95f, 0.32f, 0.16f);
        p.colC = Vec3(1.00f, 0.78f, 0.32f);
        p.rimCol = Vec3(1.00f, 0.36f, 0.22f);
        p.ringColA = Vec3(0.85f, 0.35f, 0.26f);
        p.ringColB = Vec3(1.00f, 0.72f, 0.42f);
        p.seed = 309;
        Vec3 pc; float pa;
        if (renderPlanet(d, p, pc, pa)) col = lerp3(col, pc, pa);
        return col;
    }

    case 2: { // rv_emerald_aurora
        Vec3 col = lerp3(Vec3(0.02f, 0.06f, 0.12f), Vec3(0.01f, 0.02f, 0.07f), elev);
        col = col + evalStars(d, 0.045f, 0.78f, 300) * smoothstep(-0.05f, 0.30f, d.z);
        // Sweeping glowing emerald-to-cyan Northern Lights ribbons
        float wave = std::sin(d.y * 4.5f + d.x * 2.5f + fbm3(d * 3.0f, 4, 83) * 4.2f);
        float band1 = std::exp(-std::pow((d.z - 0.32f - 0.14f * wave) / 0.11f, 2.0f));
        float streak = 0.5f + 0.5f * std::sin(d.y * 28.0f + fbm3(d * 6.0f, 3, 97) * 5.0f);
        float aur = band1 * (0.45f + 0.55f * streak) * smoothstep(0.0f, 0.18f, d.z);
        Vec3 aurCol = lerp3(Vec3(0.06f, 0.96f, 0.55f), Vec3(0.14f, 0.75f, 1.00f), clampf((d.z - 0.20f) * 3.0f));
        col = col + aurCol * (aur * 0.92f);
        Vec3 mc; float ma;
        if (renderMoon(d, normalize(Vec3(0.86f, 0.30f, 0.38f)), 0.11f, Vec3(0.50f, 0.68f, 0.72f), Vec3(0.90f, 1.00f, 0.96f), normalize(Vec3(-0.3f, 0.6f, 0.7f)), 67, mc, ma))
            col = lerp3(col, mc, ma);
        return col;
    }

    case 3: { // rv_cyber_synthwave
        Vec3 horizon = Vec3(1.00f, 0.20f, 0.56f);
        Vec3 mid = Vec3(0.32f, 0.08f, 0.44f);
        Vec3 zenith = Vec3(0.05f, 0.03f, 0.18f);
        float h = clampf(d.z, 0.0f, 1.0f);
        Vec3 col = (h < 0.28f) ? lerp3(horizon, mid, h / 0.28f) : lerp3(mid, zenith, (h - 0.28f) / 0.72f);
        if (d.z < 0.0f) col = lerp3(horizon * 0.45f, Vec3(0.06f, 0.02f, 0.12f), clampf(-d.z * 3.0f));
        col = col + evalStars(d, 0.042f, 0.75f, 400) * smoothstep(0.15f, 0.55f, d.z);

        // Giant glowing retro-sliced synthwave sun straight ahead on ft!
        Vec3 sunDir = normalize(Vec3(0.96f, 0.0f, 0.19f));
        float ang = len(d - sunDir * std::max(0.0f, dot(d, sunDir)));
        if (dot(d, sunDir) > 0.0f) {
            float glow = std::exp(-ang * ang * 9.0f) * 0.65f;
            col = col + Vec3(1.0f, 0.35f, 0.55f) * glow;
            if (ang < 0.26f) {
                float sy = clampf((d.z - 0.02f) / 0.38f);
                float slice = (sy < 0.55f) ? std::sin(sy * 52.0f) : 1.0f;
                if (slice > -0.15f) {
                    Vec3 sCol = lerp3(Vec3(1.0f, 0.18f, 0.56f), Vec3(1.0f, 0.92f, 0.24f), sy);
                    col = lerp3(col, sCol * 1.15f, smoothstep(0.26f, 0.24f, ang));
                }
            }
        }
        return col;
    }

    case 4: { // rv_midnight_galaxy
        Vec3 col = lerp3(Vec3(0.02f, 0.04f, 0.11f), Vec3(0.01f, 0.01f, 0.05f), elev);
        // Sweeping Milky Way band diagonally across sky
        float bandDist = std::fabs(dot(d, normalize(Vec3(0.32f, 0.58f, -0.75f))));
        float band = std::exp(-bandDist * bandDist * 14.0f);
        float dust = fbm3(d * 4.5f, 5, 515);
        float core = band * smoothstep(0.25f, 0.85f, dust);
        col = col + lerp3(Vec3(0.18f, 0.34f, 0.72f), Vec3(0.75f, 0.62f, 0.98f), dust) * (core * 0.75f);
        col = col + evalStars(d, 0.062f, 0.92f, 500);
        return col;
    }

    case 5: { // rv_golden_sunset
        Vec3 hor = Vec3(1.00f, 0.56f, 0.22f);
        Vec3 mid = Vec3(0.62f, 0.30f, 0.42f);
        Vec3 top = Vec3(0.16f, 0.24f, 0.46f);
        float h = clampf(d.z, 0.0f, 1.0f);
        Vec3 col = (h < 0.26f) ? lerp3(hor, mid, h / 0.26f) : lerp3(mid, top, (h - 0.26f) / 0.74f);
        if (d.z < 0.0f) col = lerp3(hor * 0.55f, Vec3(0.18f, 0.10f, 0.08f), clampf(-d.z * 3.0f));
        // Soft sunlit clouds
        float cl = smoothstep(0.46f, 0.78f, fbm3(Vec3(d.x, d.y, d.z * 3.2f) * 3.2f, 5, 601)) * smoothstep(-0.02f, 0.18f, d.z);
        col = lerp3(col, lerp3(Vec3(1.0f, 0.82f, 0.54f), Vec3(1.0f, 0.46f, 0.28f), h), cl * 0.62f);
        Vec3 sunDir = normalize(Vec3(0.95f, 0.12f, 0.22f));
        float sd = std::max(0.0f, dot(d, sunDir));
        col = col + Vec3(1.0f, 0.86f, 0.58f) * (std::pow(sd, 12.0f) * 0.55f + std::pow(sd, 220.0f) * 1.4f);
        return col;
    }

    case 6: { // rv_blood_moon
        Vec3 col = lerp3(Vec3(0.07f, 0.02f, 0.03f), Vec3(0.02f, 0.01f, 0.02f), elev);
        float cl = smoothstep(0.44f, 0.82f, fbm3(d * 3.5f, 5, 709));
        col = col + Vec3(0.32f, 0.04f, 0.06f) * (cl * 0.65f);
        col = col + evalStars(d, 0.038f, 0.70f, 700);
        Vec3 mc; float ma;
        if (renderMoon(d, normalize(Vec3(0.88f, 0.14f, 0.36f)), 0.22f, Vec3(0.42f, 0.04f, 0.04f), Vec3(1.00f, 0.24f, 0.16f), normalize(Vec3(0.7f, -0.3f, 0.6f)), 77, mc, ma))
            col = lerp3(col, mc, ma);
        return col;
    }

    case 7: { // rv_blue_hypernova
        Vec3 col = lerp3(Vec3(0.02f, 0.08f, 0.24f), Vec3(0.01f, 0.03f, 0.12f), elev);
        float n1 = fbm3(d * 3.0f, 5, 811);
        float neb = smoothstep(0.38f, 0.78f, n1);
        col = col + lerp3(Vec3(0.04f, 0.42f, 0.96f), Vec3(0.18f, 0.92f, 1.00f), n1) * (neb * 0.78f);
        col = col + evalStars(d, 0.056f, 0.95f, 800);
        RingedPlanet p;
        p.dir = normalize(Vec3(0.82f, -0.26f, 0.36f));
        p.dist = 3.0f; p.radius = 0.56f; p.hasRings = true;
        p.ringNormal = normalize(Vec3(0.20f, 0.35f, 0.91f));
        p.rIn = 0.74f; p.rOut = 1.32f;
        p.lightDir = normalize(Vec3(0.40f, 0.55f, 0.72f));
        p.colA = Vec3(0.06f, 0.34f, 0.85f);
        p.colB = Vec3(0.24f, 0.72f, 1.00f);
        p.colC = Vec3(0.75f, 0.95f, 1.00f);
        p.rimCol = Vec3(0.25f, 0.82f, 1.00f);
        p.ringColA = Vec3(0.38f, 0.78f, 1.00f);
        p.ringColB = Vec3(0.82f, 0.96f, 1.00f);
        p.seed = 808;
        Vec3 pc; float pa;
        if (renderPlanet(d, p, pc, pa)) col = lerp3(col, pc, pa);
        return col;
    }

    case 8: { // rv_pastel_dusk
        Vec3 hor = Vec3(0.95f, 0.68f, 0.78f);
        Vec3 mid = Vec3(0.62f, 0.56f, 0.88f);
        Vec3 top = Vec3(0.26f, 0.42f, 0.78f);
        float h = clampf(d.z, 0.0f, 1.0f);
        Vec3 col = (h < 0.32f) ? lerp3(hor, mid, h / 0.32f) : lerp3(mid, top, (h - 0.32f) / 0.68f);
        if (d.z < 0.0f) col = lerp3(hor * 0.65f, Vec3(0.25f, 0.22f, 0.38f), clampf(-d.z * 3.0f));
        float cl = smoothstep(0.48f, 0.80f, fbm3(Vec3(d.x, d.y, d.z * 2.8f) * 3.0f, 4, 919)) * smoothstep(-0.02f, 0.16f, d.z);
        col = lerp3(col, Vec3(1.0f, 0.90f, 0.94f), cl * 0.52f);
        col = col + evalStars(d, 0.022f, 0.45f, 900) * smoothstep(0.35f, 0.75f, d.z);
        return col;
    }

    default: { // rv_obsidian_void — ultra-clean dark esports sky
        Vec3 col = lerp3(Vec3(0.055f, 0.068f, 0.095f), Vec3(0.025f, 0.032f, 0.052f), up);
        float haze = fbm3(d * 2.5f, 3, 1009);
        col = col + Vec3(0.02f, 0.03f, 0.05f) * haze;
        col = col + evalStars(d, 0.020f, 0.48f, 1000) * smoothstep(0.10f, 0.45f, d.z);
        return col;
    }
    }
}

static const char *kSkyIds[10] = {
    "rv_cosmic_saturn",
    "rv_nebula_crimson",
    "rv_emerald_aurora",
    "rv_cyber_synthwave",
    "rv_midnight_galaxy",
    "rv_golden_sunset",
    "rv_blood_moon",
    "rv_blue_hypernova",
    "rv_pastel_dusk",
    "rv_obsidian_void",
};

int main() {
    std::string outDir = "c:\\Users\\yufdm\\Desktop\\CS16_Xash\\cstrike\\gfx\\env";
    std::string previewDir = "C:\\Users\\yufdm\\.gemini\\antigravity\\brain\\f6d477ae-554c-4900-99c0-c92ebea796bf\\scratch";
    std::vector<uint8_t> bgr(SZ * SZ * 3);

    // Also build a 5x2 contact sheet (each tile 256x256 -> 1280x512)
    const int TW = 256, TH = 256;
    const int CW = TW * 5, CH = TH * 2;
    std::vector<uint8_t> sheet(CW * CH * 3, 0);

    for (int sid = 0; sid < 10; sid++) {
        for (int face = 0; face < 6; face++) {
            for (int y = 0; y < SZ; y++) {
                float v = 1.0f - ((y + 0.5f) / float(SZ)) * 2.0f;
                for (int x = 0; x < SZ; x++) {
                    float u = ((x + 0.5f) / float(SZ)) * 2.0f - 1.0f;
                    Vec3 d = faceDir(face, u, v);
                    Vec3 c = shadeSky(sid, d);
                    int idx = (y * SZ + x) * 3;
                    bgr[idx + 0] = toByte(c.z); // B
                    bgr[idx + 1] = toByte(c.y); // G
                    bgr[idx + 2] = toByte(c.x); // R
                }
            }
            std::string path = outDir + "\\" + kSkyIds[sid] + kFaceSuf[face] + ".tga";
            writeTGA24(path, SZ, SZ, bgr);

            // Capture ft face into contact sheet
            if (face == 0) {
                int gx = (sid % 5) * TW;
                int gy = (sid / 5) * TH;
                for (int ty = 0; ty < TH; ty++) {
                    int sy = ty * 2;
                    for (int tx = 0; tx < TW; tx++) {
                        int sx = tx * 2;
                        int src = (sy * SZ + sx) * 3;
                        int dst = ((gy + ty) * CW + (gx + tx)) * 3;
                        sheet[dst + 0] = bgr[src + 0];
                        sheet[dst + 1] = bgr[src + 1];
                        sheet[dst + 2] = bgr[src + 2];
                    }
                }
            }
        }
        std::printf("OK %s (6x 512x512 TGA)\n", kSkyIds[sid]);
        std::fflush(stdout);
    }

    writeTGA24(previewDir + "\\skyboxes_preview.tga", CW, CH, sheet);
    std::printf("DONE! Generated 60 seamless 512x512 skybox TGAs + preview sheet.\n");
    return 0;
}
