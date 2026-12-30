#!/usr/bin/env python3
"""
Pure-Python StudioMDL v10 (GoldSrc / Xash3D) Weapon Skin Pack Generator.
Modifies only weapon texture pixel indices and 256-color palettes in-place
so bones, animations, muzzleflashes, hitboxes, and file sizes stay identical.
"""

import math
import os
import struct
import sys

ROOT_DIR = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
MODELS_DIR = os.path.join(ROOT_DIR, "cstrike", "models")
OUT_DIR = os.path.join(MODELS_DIR, "skins")

WEAPONS = [
    "ak47", "m4a1", "awp", "deagle", "usp", "glock18", "knife",
    "famas", "galil", "mp5", "p90", "scout", "aug", "sg552",
    "fiveseven", "elite", "xm1014", "ump45",
]

SKIP_PREFIXES = ("view_glove", "view_finger", "view_skin")
SKIP_EXACT = ("glove.bmp", "skin.bmp", "reticle.bmp")

BAYER4 = [
    [0, 8, 2, 10],
    [12, 4, 14, 6],
    [3, 11, 1, 9],
    [15, 7, 13, 5],
]


def clamp(v, lo=0.0, hi=1.0):
    if v < lo:
        return lo
    if v > hi:
        return hi
    return v


def clamp255(v):
    iv = int(round(v))
    if iv < 0:
        return 0
    if iv > 255:
        return 255
    return iv


def lerp(a, b, t):
    return a + (b - a) * t


def lerp_rgb(c0, c1, t):
    t = clamp(t)
    return (
        lerp(c0[0], c1[0], t),
        lerp(c0[1], c1[1], t),
        lerp(c0[2], c1[2], t),
    )


def grad_rgb(stops, t):
    t = clamp(t)
    n = len(stops) - 1
    pos = t * n
    i = int(pos)
    if i >= n:
        return stops[-1]
    return lerp_rgb(stops[i], stops[i + 1], pos - i)


def shade_rgb(rgb, luma, ambient=0.22, boost=1.24):
    # S-curve micro-contrast + crevice AO + crisp metallic specular highlight
    l = clamp(luma)
    # Gentle S-curve so rivets, grooves, and panel lines stay razor-sharp
    s_luma = l * l * (3.0 - 2.0 * l)
    l_shaped = 0.55 * l + 0.45 * s_luma
    # Deep crevices stay dark metallic gunmetal instead of muddy bright paint
    ao = 0.55 + 0.45 * clamp(l / 0.25) if l < 0.25 else 1.0
    f = (ambient + (1.0 - ambient) * (l_shaped * boost)) * ao
    if l > 0.78:
        # Crisp metallic specular glint on bright bevels/edges
        spec = ((l - 0.78) / 0.22) ** 1.6 * 0.42
        return (
            clamp(rgb[0] * min(f, 1.18) + (1.0 - rgb[0]) * spec),
            clamp(rgb[1] * min(f, 1.18) + (1.0 - rgb[1]) * spec),
            clamp(rgb[2] * min(f, 1.18) + (1.0 - rgb[2]) * spec),
        )
    return (clamp(rgb[0] * f), clamp(rgb[1] * f), clamp(rgb[2] * f))


def hex_rgb(h):
    h = h.lstrip("#")
    return (int(h[0:2], 16) / 255.0, int(h[2:4], 16) / 255.0, int(h[4:6], 16) / 255.0)


def build_ramp_palette(ramps):
    """Build exact 256-color palette from [(base_rgb, count, ambient, boost), ...]."""
    pal = []
    for base, count, ambient, boost in ramps:
        for i in range(count):
            t = i / max(1, count - 1)
            rgb = shade_rgb(base, t, ambient=ambient, boost=boost)
            pal.append((clamp255(rgb[0] * 255), clamp255(rgb[1] * 255), clamp255(rgb[2] * 255)))
    while len(pal) < 256:
        pal.append(pal[-1])
    return pal[:256]


def build_gradient_palette(stops, n_t, n_luma, ambient=0.24, boost=1.22):
    """Build n_t * n_luma <= 256 palette directly indexed by (t_idx, l_idx)."""
    pal = []
    for ti in range(n_t):
        t = ti / max(1, n_t - 1)
        base = grad_rgb(stops, t)
        for li in range(n_luma):
            l = li / max(1, n_luma - 1)
            rgb = shade_rgb(base, l, ambient=ambient, boost=boost)
            pal.append((clamp255(rgb[0] * 255), clamp255(rgb[1] * 255), clamp255(rgb[2] * 255)))
    while len(pal) < 256:
        pal.append(pal[-1])
    return pal[:256]


def make_dither(x, y, strength=0.04):
    return ((BAYER4[y & 3][x & 3] / 15.0) - 0.5) * strength


def smooth_noise(u, v, seed=1.0):
    a = math.sin(u * 12.9898 + v * 78.233 + seed) * 43758.5453
    return a - math.floor(a)


# --- Individual Skin Generators ---
# Each returns (pixels_bytes, palette_bytes_768)

def gen_asiimov(w, h, lumas):
    white = hex_rgb("#EEF1F5")
    orange = hex_rgb("#FF6B1A")
    dark = hex_rgb("#181B22")
    # 3 ramps: 80 white, 96 orange, 80 dark = 256
    pal = build_ramp_palette([
        (white, 80, 0.34, 1.15),
        (orange, 96, 0.30, 1.25),
        (dark, 80, 0.18, 1.20),
    ])
    out = bytearray(w * h)
    idx = 0
    for y in range(h):
        v = y / max(1, h - 1)
        for x in range(w):
            u = x / max(1, w - 1)
            d = (u * 0.9 + v * 0.55) % 1.0
            d2 = (u * 0.45 - v * 0.8 + 2.0) % 1.0
            l = clamp(lumas[idx] + make_dither(x, y, 0.03))
            if (0.10 < d < 0.23) or (0.62 < d < 0.70) or (0.86 < d2 < 0.90):
                # Safety orange geometric bands
                out[idx] = 80 + min(95, int(l * 95))
            elif (0.23 <= d < 0.31) or (0.70 <= d < 0.74) or (v > 0.86 and u > 0.35) or (d < 0.05):
                # Crisp dark charcoal trim
                out[idx] = 176 + min(79, int(l * 79))
            else:
                # Matte white body
                out[idx] = min(79, int(l * 79))
            idx += 1
    return bytes(out), pack_palette(pal)


def gen_fade(w, h, lumas):
    stops = [
        hex_rgb("#FFE54C"),  # gold
        hex_rgb("#FF8A2B"),  # amber
        hex_rgb("#FF2B88"),  # hot pink
        hex_rgb("#8B2EFF"),  # violet
        hex_rgb("#1CD8FF"),  # electric cyan
    ]
    n_t, n_l = 32, 8  # 256 exact
    pal = build_gradient_palette(stops, n_t, n_l, ambient=0.30, boost=1.28)
    out = bytearray(w * h)
    idx = 0
    for y in range(h):
        v = y / max(1, h - 1)
        for x in range(w):
            u = x / max(1, w - 1)
            t = clamp(u * 0.78 + v * 0.32 - 0.04 + make_dither(x, y, 0.025))
            l = clamp(lumas[idx] + make_dither(x, y, 0.08))
            ti = min(n_t - 1, int(t * (n_t - 1) + 0.5))
            li = min(n_l - 1, int(l * (n_l - 1) + 0.5))
            out[idx] = ti * n_l + li
            idx += 1
    return bytes(out), pack_palette(pal)


def gen_crimson_web(w, h, lumas):
    crimson_dark = hex_rgb("#7A0614")
    crimson_bright = hex_rgb("#E31E2D")
    web_black = hex_rgb("#120306")
    # 192 crimson gradient (16x12) + 64 web dark shades = 256
    pal = []
    for ti in range(16):
        base = lerp_rgb(crimson_dark, crimson_bright, ti / 15.0)
        for li in range(12):
            rgb = shade_rgb(base, li / 11.0, ambient=0.22, boost=1.30)
            pal.append((clamp255(rgb[0] * 255), clamp255(rgb[1] * 255), clamp255(rgb[2] * 255)))
    for i in range(64):
        rgb = shade_rgb(web_black, i / 63.0, ambient=0.15, boost=1.10)
        pal.append((clamp255(rgb[0] * 255), clamp255(rgb[1] * 255), clamp255(rgb[2] * 255)))

    centers = [(0.28, 0.35), (0.76, 0.62)]
    out = bytearray(w * h)
    idx = 0
    for y in range(h):
        v = y / max(1, h - 1)
        for x in range(w):
            u = x / max(1, w - 1)
            is_web = False
            min_r = 9.0
            for cx, cy in centers:
                dx = u - cx
                dy = (v - cy) * (h / max(1, w))
                r = math.sqrt(dx * dx + dy * dy)
                if r < min_r:
                    min_r = r
                ang = math.atan2(dy, dx)
                spoke = abs(math.sin(ang * 5.0))
                ring = abs(((r * 9.5 + 0.06 * math.cos(ang * 5.0)) % 1.0) - 0.5)
                if r < 0.58 and ((spoke < 0.045 and r > 0.01) or (ring < 0.045)):
                    is_web = True
            l = clamp(lumas[idx] + make_dither(x, y, 0.04))
            if is_web:
                out[idx] = 192 + min(63, int(l * 63))
            else:
                ti = min(15, int(clamp(1.0 - min_r * 1.1 + make_dither(x, y, 0.04)) * 15))
                li = min(11, int(l * 11))
                out[idx] = ti * 12 + li
            idx += 1
    return bytes(out), pack_palette(pal)


def gen_redline(w, h, lumas):
    carbon_a = hex_rgb("#191C22")
    carbon_b = hex_rgb("#2C313B")
    red = hex_rgb("#EC1E26")
    # 80 carbon_a, 80 carbon_b, 96 red = 256
    pal = build_ramp_palette([
        (carbon_a, 80, 0.25, 1.15),
        (carbon_b, 80, 0.28, 1.18),
        (red, 96, 0.36, 1.25),
    ])
    out = bytearray(w * h)
    idx = 0
    for y in range(h):
        v = y / max(1, h - 1)
        for x in range(w):
            u = x / max(1, w - 1)
            l = clamp(lumas[idx] + make_dither(x, y, 0.03))
            # Crisp red racing lines
            diag = abs((v * 1.0 + u * 0.12) - 0.42)
            diag2 = abs((v * 1.0 - u * 0.10) - 0.72)
            if (diag < 0.022) or (0.042 < diag < 0.056) or (diag2 < 0.016):
                out[idx] = 160 + min(95, int(l * 95))
            else:
                # Woven diagonal carbon fiber micro-pattern
                weave = ((x + y) // 2 + ((x - y) // 4)) & 1
                if weave == 0:
                    out[idx] = min(79, int(l * 79))
                else:
                    out[idx] = 80 + min(79, int(l * 79))
            idx += 1
    return bytes(out), pack_palette(pal)


def gen_doppler(w, h, lumas, stops):
    n_t, n_l = 32, 8
    pal = build_gradient_palette(stops, n_t, n_l, ambient=0.22, boost=1.35)
    out = bytearray(w * h)
    idx = 0
    for y in range(h):
        v = y / max(1, h - 1)
        for x in range(w):
            u = x / max(1, w - 1)
            swirl = (
                0.5
                + 0.28 * math.sin((u * 3.8 + v * 2.4) * math.pi + 1.2 * math.sin(v * 5.0))
                + 0.22 * math.cos((u * 2.2 - v * 4.1) * math.pi + 0.9 * math.cos(u * 4.5))
            )
            t = clamp(swirl + make_dither(x, y, 0.035))
            l = clamp(lumas[idx] + make_dither(x, y, 0.08))
            ti = min(n_t - 1, int(t * (n_t - 1) + 0.5))
            li = min(n_l - 1, int(l * (n_l - 1) + 0.5))
            out[idx] = ti * n_l + li
            idx += 1
    return bytes(out), pack_palette(pal)


def gen_emerald_doppler(w, h, lumas):
    return gen_doppler(w, h, lumas, [
        hex_rgb("#032216"),
        hex_rgb("#076841"),
        hex_rgb("#10B973"),
        hex_rgb("#5BFFBD"),
    ])


def gen_sapphire_doppler(w, h, lumas):
    return gen_doppler(w, h, lumas, [
        hex_rgb("#051238"),
        hex_rgb("#0D33A8"),
        hex_rgb("#1D6BFF"),
        hex_rgb("#68CCFF"),
    ])


def gen_gold_arabesque(w, h, lumas):
    gold_deep = hex_rgb("#6B4707")
    gold_mid = hex_rgb("#E0AE2D")
    gold_hi = hex_rgb("#FFF0A0")
    bronze = hex_rgb("#2C1B05")
    # 192 gold gradient (16x12) + 64 etched bronze = 256
    pal = []
    for ti in range(16):
        base = grad_rgb([gold_deep, gold_mid, gold_hi], ti / 15.0)
        for li in range(12):
            rgb = shade_rgb(base, li / 11.0, ambient=0.28, boost=1.30)
            pal.append((clamp255(rgb[0] * 255), clamp255(rgb[1] * 255), clamp255(rgb[2] * 255)))
    for i in range(64):
        rgb = shade_rgb(bronze, i / 63.0, ambient=0.20, boost=1.15)
        pal.append((clamp255(rgb[0] * 255), clamp255(rgb[1] * 255), clamp255(rgb[2] * 255)))

    out = bytearray(w * h)
    idx = 0
    for y in range(h):
        v = y / max(1, h - 1)
        for x in range(w):
            u = x / max(1, w - 1)
            fx = (u * 8.0) % 1.0 - 0.5
            fy = (v * 4.0) % 1.0 - 0.5
            diamond = abs(fx) + abs(fy)
            scroll = abs(math.sin((u * 10.0 + v * 5.0) * math.pi))
            l = clamp(lumas[idx] + make_dither(x, y, 0.04))
            if (0.36 < diamond < 0.43) or (0.14 < diamond < 0.19) or (scroll < 0.055 and 0.25 < v < 0.75):
                out[idx] = 192 + min(63, int(l * 63))
            else:
                sheen = clamp(0.45 + 0.35 * math.sin((u * 2.5 + v * 1.8) * math.pi) + 0.2 * l + make_dither(x, y, 0.05))
                ti = min(15, int(sheen * 15))
                li = min(11, int(l * 11))
                out[idx] = ti * 12 + li
            idx += 1
    return bytes(out), pack_palette(pal)


def gen_printstream(w, h, lumas):
    pearl_white = hex_rgb("#F0F4F9")
    obsidian = hex_rgb("#13161C")
    pearl_cyan = hex_rgb("#9EEFFF")
    pearl_pink = hex_rgb("#FFB0EA")
    # 96 pearl white, 80 obsidian, 40 cyan sheen, 40 pink sheen = 256
    pal = build_ramp_palette([
        (pearl_white, 96, 0.38, 1.12),
        (obsidian, 80, 0.18, 1.15),
        (pearl_cyan, 40, 0.42, 1.20),
        (pearl_pink, 40, 0.42, 1.20),
    ])
    out = bytearray(w * h)
    idx = 0
    for y in range(h):
        v = y / max(1, h - 1)
        for x in range(w):
            u = x / max(1, w - 1)
            l = clamp(lumas[idx] + make_dither(x, y, 0.03))
            d = (u * 0.7 + v * 0.5)
            # Stark black tactical lower/panel blocks
            if (0.52 < d < 0.70) or (v > 0.80) or (u > 0.88):
                out[idx] = 96 + min(79, int(l * 79))
            elif 0.50 < d <= 0.52:
                out[idx] = 176 + min(39, int(l * 39))
            elif 0.70 <= d < 0.72:
                out[idx] = 216 + min(39, int(l * 39))
            elif (0.20 < u < 0.215) and (0.25 < v < 0.75):
                out[idx] = 96 + min(79, int(l * 79))
            else:
                out[idx] = min(95, int(l * 95))
            idx += 1
    return bytes(out), pack_palette(pal)


def gen_hyper_neon(w, h, lumas):
    stops = [
        hex_rgb("#00F0FF"),  # electric cyan
        hex_rgb("#3568FF"),  # neon blue
        hex_rgb("#9B2CFF"),  # vivid violet
        hex_rgb("#FF1F8F"),  # hot magenta
    ]
    n_t, n_l = 28, 8  # 224 gradient + 32 carbon dark = 256
    pal = []
    for ti in range(n_t):
        base = grad_rgb(stops, ti / (n_t - 1))
        for li in range(n_l):
            rgb = shade_rgb(base, li / (n_l - 1), ambient=0.28, boost=1.28)
            pal.append((clamp255(rgb[0] * 255), clamp255(rgb[1] * 255), clamp255(rgb[2] * 255)))
    carbon = hex_rgb("#14151E")
    for i in range(32):
        rgb = shade_rgb(carbon, i / 31.0, ambient=0.20, boost=1.15)
        pal.append((clamp255(rgb[0] * 255), clamp255(rgb[1] * 255), clamp255(rgb[2] * 255)))

    out = bytearray(w * h)
    idx = 0
    for y in range(h):
        v = y / max(1, h - 1)
        for x in range(w):
            u = x / max(1, w - 1)
            l = clamp(lumas[idx] + make_dither(x, y, 0.04))
            stripe = (u * 2.2 + v * 1.4 + 0.14 * math.sin(v * 9.0)) % 1.0
            if 0.80 < stripe < 0.90:
                out[idx] = 224 + min(31, int(l * 31))
            else:
                t = clamp((u * 0.65 + v * 0.5 + 0.15 * math.sin(u * 6.0 - v * 4.0)) % 1.0 + make_dither(x, y, 0.03))
                ti = min(n_t - 1, int(t * (n_t - 1) + 0.5))
                li = min(n_l - 1, int(l * (n_l - 1) + 0.5))
                out[idx] = ti * n_l + li
            idx += 1
    return bytes(out), pack_palette(pal)


def pack_palette(pal):
    buf = bytearray(768)
    for i, (r, g, b) in enumerate(pal[:256]):
        buf[i * 3] = r
        buf[i * 3 + 1] = g
        buf[i * 3 + 2] = b
    return bytes(buf)


def gen_ruby_doppler(w, h, lumas):
    return gen_doppler(w, h, lumas, [
        hex_rgb("#280208"),
        hex_rgb("#9E071B"),
        hex_rgb("#E61938"),
        hex_rgb("#FF6B84"),
    ])


def gen_marble_fade(w, h, lumas):
    stops = [
        hex_rgb("#E61E2A"),
        hex_rgb("#FF8A1F"),
        hex_rgb("#FFD62E"),
        hex_rgb("#1B4DFF"),
        hex_rgb("#0A2599"),
    ]
    n_t, n_l = 32, 8
    pal = build_gradient_palette(stops, n_t, n_l, ambient=0.28, boost=1.30)
    out = bytearray(w * h)
    idx = 0
    for y in range(h):
        v = y / max(1, h - 1)
        for x in range(w):
            u = x / max(1, w - 1)
            t = clamp(u * 0.72 + v * 0.36 + 0.08 * math.sin(u * 5.0) + make_dither(x, y, 0.03))
            l = clamp(lumas[idx] + make_dither(x, y, 0.08))
            ti = min(n_t - 1, int(t * (n_t - 1) + 0.5))
            li = min(n_l - 1, int(l * (n_l - 1) + 0.5))
            out[idx] = ti * n_l + li
            idx += 1
    return bytes(out), pack_palette(pal)


def gen_dragon_lore(w, h, lumas):
    lore_gold = hex_rgb("#D9A436")
    olive = hex_rgb("#5B5226")
    ember = hex_rgb("#FF5414")
    dark = hex_rgb("#1A160B")
    pal = build_ramp_palette([
        (lore_gold, 96, 0.30, 1.25),
        (olive, 64, 0.25, 1.18),
        (ember, 64, 0.34, 1.30),
        (dark, 32, 0.18, 1.12),
    ])
    out = bytearray(w * h)
    idx = 0
    for y in range(h):
        v = y / max(1, h - 1)
        for x in range(w):
            u = x / max(1, w - 1)
            l = clamp(lumas[idx] + make_dither(x, y, 0.03))
            scale = abs(math.sin((u * 12.0 + v * 6.0) * math.pi))
            flame = math.sin((u * 4.5 + v * 2.2) * math.pi)
            if v > 0.78 or (u > 0.85 and v > 0.4):
                out[idx] = 224 + min(31, int(l * 31))
            elif (0.28 < u < 0.72 and 0.22 < v < 0.58 and flame > 0.42):
                out[idx] = 160 + min(63, int(l * 63))
            elif scale < 0.22:
                out[idx] = 96 + min(63, int(l * 63))
            else:
                out[idx] = min(95, int(l * 95))
            idx += 1
    return bytes(out), pack_palette(pal)


def gen_vulcan(w, h, lumas):
    stealth = hex_rgb("#151820")
    white = hex_rgb("#EDF1F7")
    sky = hex_rgb("#1AB2FF")
    pal = build_ramp_palette([
        (stealth, 96, 0.22, 1.16),
        (white, 80, 0.36, 1.15),
        (sky, 80, 0.32, 1.25),
    ])
    out = bytearray(w * h)
    idx = 0
    for y in range(h):
        v = y / max(1, h - 1)
        for x in range(w):
            u = x / max(1, w - 1)
            l = clamp(lumas[idx] + make_dither(x, y, 0.03))
            d = (u * 0.95 - v * 0.55 + 1.0) % 1.0
            if (0.12 < d < 0.22) or (0.58 < d < 0.65):
                out[idx] = 176 + min(79, int(l * 79))
            elif (0.22 <= d < 0.40) or (0.65 <= d < 0.76):
                out[idx] = 96 + min(79, int(l * 79))
            else:
                out[idx] = min(95, int(l * 95))
            idx += 1
    return bytes(out), pack_palette(pal)


def gen_neo_noir(w, h, lumas):
    slate = hex_rgb("#131420")
    silver = hex_rgb("#DCE4F2")
    magenta = hex_rgb("#FF29A8")
    cyan = hex_rgb("#00E5FF")
    pal = build_ramp_palette([
        (slate, 80, 0.20, 1.15),
        (silver, 80, 0.36, 1.16),
        (magenta, 48, 0.36, 1.28),
        (cyan, 48, 0.36, 1.28),
    ])
    out = bytearray(w * h)
    idx = 0
    for y in range(h):
        v = y / max(1, h - 1)
        for x in range(w):
            u = x / max(1, w - 1)
            l = clamp(lumas[idx] + make_dither(x, y, 0.03))
            d = (u * 0.8 + v * 0.6) % 1.0
            if 0.18 < d < 0.25:
                out[idx] = 160 + min(47, int(l * 47))
            elif 0.52 < d < 0.59:
                out[idx] = 208 + min(47, int(l * 47))
            elif (0.25 <= d < 0.45) or (v < 0.22):
                out[idx] = 80 + min(79, int(l * 79))
            else:
                out[idx] = min(79, int(l * 79))
            idx += 1
    return bytes(out), pack_palette(pal)


def gen_tiger_tooth(w, h, lumas):
    gold_lo = hex_rgb("#8C5604")
    gold_mid = hex_rgb("#F5B727")
    gold_hi = hex_rgb("#FFF09C")
    stripe_dark = hex_rgb("#241304")
    pal = []
    for ti in range(16):
        base = grad_rgb([gold_lo, gold_mid, gold_hi], ti / 15.0)
        for li in range(12):
            rgb = shade_rgb(base, li / 11.0, ambient=0.28, boost=1.32)
            pal.append((clamp255(rgb[0] * 255), clamp255(rgb[1] * 255), clamp255(rgb[2] * 255)))
    for i in range(64):
        rgb = shade_rgb(stripe_dark, i / 63.0, ambient=0.18, boost=1.10)
        pal.append((clamp255(rgb[0] * 255), clamp255(rgb[1] * 255), clamp255(rgb[2] * 255)))

    out = bytearray(w * h)
    idx = 0
    for y in range(h):
        v = y / max(1, h - 1)
        for x in range(w):
            u = x / max(1, w - 1)
            l = clamp(lumas[idx] + make_dither(x, y, 0.04))
            wave = math.sin((u * 9.5 + v * 3.0 + 0.42 * math.sin(v * 6.5)) * math.pi)
            if abs(wave) < 0.25:
                out[idx] = 192 + min(63, int(l * 63))
            else:
                ti = min(15, int(clamp(0.35 + 0.65 * l + make_dither(x, y, 0.04)) * 15))
                li = min(11, int(l * 11))
                out[idx] = ti * 12 + li
            idx += 1
    return bytes(out), pack_palette(pal)


def gen_blaze(w, h, lumas):
    black = hex_rgb("#141519")
    flame_stops = [
        hex_rgb("#8C0D05"),
        hex_rgb("#E0320E"),
        hex_rgb("#FF7A00"),
        hex_rgb("#FFE840"),
    ]
    pal = []
    # 64 jet black + 192 flame (24x8)
    for i in range(64):
        rgb = shade_rgb(black, i / 63.0, ambient=0.20, boost=1.15)
        pal.append((clamp255(rgb[0] * 255), clamp255(rgb[1] * 255), clamp255(rgb[2] * 255)))
    for ti in range(24):
        base = grad_rgb(flame_stops, ti / 23.0)
        for li in range(8):
            rgb = shade_rgb(base, li / 7.0, ambient=0.34, boost=1.30)
            pal.append((clamp255(rgb[0] * 255), clamp255(rgb[1] * 255), clamp255(rgb[2] * 255)))

    out = bytearray(w * h)
    idx = 0
    for y in range(h):
        v = y / max(1, h - 1)
        for x in range(w):
            u = x / max(1, w - 1)
            l = clamp(lumas[idx] + make_dither(x, y, 0.04))
            lick = 0.35 + 0.22 * math.sin(v * 14.0 + u * 4.0) + 0.14 * math.cos(v * 23.0 - u * 6.0)
            if u < lick:
                out[idx] = min(63, int(l * 63))
            else:
                t = clamp((u - lick) / max(0.05, 1.0 - lick) + make_dither(x, y, 0.03))
                ti = min(23, int(t * 23))
                li = min(7, int(l * 7))
                out[idx] = 64 + ti * 8 + li
            idx += 1
    return bytes(out), pack_palette(pal)


SKINS = [
    ("asiimov", gen_asiimov),
    ("fade", gen_fade),
    ("crimson_web", gen_crimson_web),
    ("redline", gen_redline),
    ("emerald_doppler", gen_emerald_doppler),
    ("sapphire_doppler", gen_sapphire_doppler),
    ("ruby_doppler", gen_ruby_doppler),
    ("marble_fade", gen_marble_fade),
    ("dragon_lore", gen_dragon_lore),
    ("vulcan", gen_vulcan),
    ("neo_noir", gen_neo_noir),
    ("tiger_tooth", gen_tiger_tooth),
    ("blaze", gen_blaze),
    ("gold_arabesque", gen_gold_arabesque),
    ("printstream", gen_printstream),
    ("hyper_neon", gen_hyper_neon),
]


# --- Dedicated Vivid Knife-Specific Finishes (24 CS2-style finishes) ---

def gen_doppler_black_pearl(w, h, lumas):
    return gen_doppler(w, h, lumas, [
        hex_rgb("#0A0614"),
        hex_rgb("#260C44"),
        hex_rgb("#681C7A"),
        hex_rgb("#C942B8"),
        hex_rgb("#351D5E"),
    ])


def gen_gamma_doppler(w, h, lumas):
    return gen_doppler(w, h, lumas, [
        hex_rgb("#041F22"),
        hex_rgb("#086B63"),
        hex_rgb("#16C98F"),
        hex_rgb("#7DFFE0"),
    ])


def gen_knife_lore(w, h, lumas):
    gold_deep = hex_rgb("#7B5308")
    gold_mid = hex_rgb("#E8B630")
    gold_hi = hex_rgb("#FFF3A6")
    celtic_dark = hex_rgb("#2A1D06")
    pal = []
    for ti in range(16):
        base = grad_rgb([gold_deep, gold_mid, gold_hi], ti / 15.0)
        for li in range(12):
            rgb = shade_rgb(base, li / 11.0, ambient=0.30, boost=1.30)
            pal.append((clamp255(rgb[0] * 255), clamp255(rgb[1] * 255), clamp255(rgb[2] * 255)))
    for i in range(64):
        rgb = shade_rgb(celtic_dark, i / 63.0, ambient=0.20, boost=1.12)
        pal.append((clamp255(rgb[0] * 255), clamp255(rgb[1] * 255), clamp255(rgb[2] * 255)))

    out = bytearray(w * h)
    idx = 0
    for y in range(h):
        v = y / max(1, h - 1)
        for x in range(w):
            u = x / max(1, w - 1)
            l = clamp(lumas[idx] + make_dither(x, y, 0.04))
            # Celtic knot border accents along blade spine and edge band
            band = abs(math.sin((u * 16.0) * math.pi))
            knot = abs(math.sin((u * 20.0 + v * 12.0) * math.pi)) * abs(math.cos((u * 20.0 - v * 12.0) * math.pi))
            in_border = (0.17 < v < 0.24) or (0.62 < v < 0.72)
            if in_border and (band < 0.28 or knot < 0.14):
                out[idx] = 192 + min(63, int(l * 63))
            else:
                sheen = clamp(0.45 + 0.35 * math.sin((u * 3.0 + v * 1.4) * math.pi) + 0.20 * l)
                ti = min(15, int(sheen * 15))
                li = min(11, int(l * 11))
                out[idx] = ti * 12 + li
            idx += 1
    return bytes(out), pack_palette(pal)


def gen_slaughter(w, h, lumas):
    return gen_doppler(w, h, lumas, [
        hex_rgb("#5A050F"),
        hex_rgb("#B81224"),
        hex_rgb("#F0283E"),
        hex_rgb("#FF7A88"),
        hex_rgb("#8A0B1B"),
    ])


def gen_case_hardened(w, h, lumas):
    stops = [
        hex_rgb("#0A58FF"),  # blue gem
        hex_rgb("#35A8FF"),  # sky blue
        hex_rgb("#8A4DFF"),  # heat-treated violet
        hex_rgb("#D99B29"),  # amber gold
        hex_rgb("#E8D38A"),  # pale brass
    ]
    n_t, n_l = 32, 8
    pal = build_gradient_palette(stops, n_t, n_l, ambient=0.28, boost=1.32)
    out = bytearray(w * h)
    idx = 0
    for y in range(h):
        v = y / max(1, h - 1)
        for x in range(w):
            u = x / max(1, w - 1)
            pat = (
                0.42
                + 0.28 * math.sin((u * 2.6 + v * 1.9) * math.pi + 1.4 * math.cos(u * 4.2 - v * 3.1))
                + 0.20 * math.cos((u * 5.0 - v * 3.6) * math.pi + 0.8 * math.sin(v * 6.0))
            )
            t = clamp(pat + make_dither(x, y, 0.03))
            l = clamp(lumas[idx] + make_dither(x, y, 0.07))
            ti = min(n_t - 1, int(t * (n_t - 1) + 0.5))
            li = min(n_l - 1, int(l * (n_l - 1) + 0.5))
            out[idx] = ti * n_l + li
            idx += 1
    return bytes(out), pack_palette(pal)


def gen_autotronic(w, h, lumas):
    steel_lo = hex_rgb("#7A8494")
    steel_hi = hex_rgb("#E2E8F2")
    crimson_lo = hex_rgb("#8A0816")
    crimson_hi = hex_rgb("#F52236")
    dark = hex_rgb("#1B1E26")
    pal = []
    for i in range(96):
        rgb = shade_rgb(lerp_rgb(steel_lo, steel_hi, i / 95.0), i / 95.0, ambient=0.36, boost=1.22)
        pal.append((clamp255(rgb[0] * 255), clamp255(rgb[1] * 255), clamp255(rgb[2] * 255)))
    for i in range(96):
        rgb = shade_rgb(lerp_rgb(crimson_lo, crimson_hi, i / 95.0), i / 95.0, ambient=0.32, boost=1.28)
        pal.append((clamp255(rgb[0] * 255), clamp255(rgb[1] * 255), clamp255(rgb[2] * 255)))
    for i in range(64):
        rgb = shade_rgb(dark, i / 63.0, ambient=0.22, boost=1.15)
        pal.append((clamp255(rgb[0] * 255), clamp255(rgb[1] * 255), clamp255(rgb[2] * 255)))

    out = bytearray(w * h)
    idx = 0
    for y in range(h):
        v = y / max(1, h - 1)
        for x in range(w):
            u = x / max(1, w - 1)
            l = clamp(lumas[idx] + make_dither(x, y, 0.03))
            mesh = ((x + y) % 8 < 2) and ((x - y) % 8 < 2)
            # Anodized red inner core across blade body & handle panel
            if (0.10 < v < 0.21 and 0.14 < u < 0.78) or (0.56 < v < 0.80 and 0.28 < u < 0.82):
                out[idx] = 192 + min(63, int(l * 63)) if mesh else 96 + min(95, int(l * 95))
            elif (0.21 <= v < 0.24 and 0.10 < u < 0.82) or (v > 0.88):
                out[idx] = 192 + min(63, int(l * 63))
            else:
                # Brushed titanium sheen
                brush = clamp(l + 0.06 * math.sin(y * 1.4))
                out[idx] = min(95, int(brush * 95))
            idx += 1
    return bytes(out), pack_palette(pal)


def gen_ultraviolet(w, h, lumas):
    charcoal = hex_rgb("#1E2028")
    violet = hex_rgb("#7A1BFF")
    neon_vio = hex_rgb("#C470FF")
    pal = build_ramp_palette([
        (charcoal, 128, 0.26, 1.22),
        (violet, 80, 0.36, 1.28),
        (neon_vio, 48, 0.42, 1.25),
    ])
    out = bytearray(w * h)
    idx = 0
    for y in range(h):
        v = y / max(1, h - 1)
        for x in range(w):
            u = x / max(1, w - 1)
            l = clamp(lumas[idx] + make_dither(x, y, 0.03))
            if (0.20 < v < 0.245) or (0.50 < v < 0.56 and u > 0.24) or (0.86 < v < 0.91):
                out[idx] = 208 + min(47, int(l * 47))
            elif (0.04 < v < 0.095) or (0.56 <= v < 0.86 and 0.26 < u < 0.78):
                out[idx] = 128 + min(79, int(l * 79))
            else:
                out[idx] = min(127, int(l * 127))
            idx += 1
    return bytes(out), pack_palette(pal)


def gen_damascus_steel(w, h, lumas):
    steel_lo = hex_rgb("#68707D")
    steel_mid = hex_rgb("#B8C2D1")
    steel_hi = hex_rgb("#F2F6FC")
    pal = []
    for i in range(256):
        t = i / 255.0
        rgb = grad_rgb([steel_lo, steel_mid, steel_hi], t)
        pal.append((clamp255(rgb[0] * 255), clamp255(rgb[1] * 255), clamp255(rgb[2] * 255)))
    out = bytearray(w * h)
    idx = 0
    for y in range(h):
        v = y / max(1, h - 1)
        for x in range(w):
            u = x / max(1, w - 1)
            l = lumas[idx]
            ripple = math.sin((u * 18.0 + v * 9.0 + 1.8 * math.sin(v * 14.0 + u * 6.0)) * math.pi)
            fold = 0.5 + 0.5 * ripple
            val = clamp(0.18 + 0.48 * fold + 0.44 * l + make_dither(x, y, 0.03))
            out[idx] = min(255, int(val * 255))
            idx += 1
    return bytes(out), pack_palette(pal)


def gen_blue_steel(w, h, lumas):
    stops = [
        hex_rgb("#1A2638"),
        hex_rgb("#355278"),
        hex_rgb("#5A82B2"),
        hex_rgb("#9EC2E8"),
    ]
    n_t, n_l = 16, 16
    pal = build_gradient_palette(stops, n_t, n_l, ambient=0.28, boost=1.28)
    out = bytearray(w * h)
    idx = 0
    for y in range(h):
        v = y / max(1, h - 1)
        for x in range(w):
            u = x / max(1, w - 1)
            patina = 0.5 + 0.28 * math.sin(u * 9.0 + v * 5.0) + 0.22 * math.cos(u * 14.0 - v * 11.0)
            t = clamp(patina + make_dither(x, y, 0.04))
            l = clamp(lumas[idx] + make_dither(x, y, 0.05))
            ti = min(n_t - 1, int(t * (n_t - 1) + 0.5))
            li = min(n_l - 1, int(l * (n_l - 1) + 0.5))
            out[idx] = ti * n_l + li
            idx += 1
    return bytes(out), pack_palette(pal)


def gen_hyper_beast(w, h, lumas):
    stops = [
        hex_rgb("#00F5FF"),  # electric cyan
        hex_rgb("#30E860"),  # neon lime
        hex_rgb("#FFE600"),  # acid yellow
        hex_rgb("#FF1F8F"),  # hot magenta
        hex_rgb("#7A2EFF"),  # vivid violet
    ]
    n_t, n_l = 32, 8
    pal = build_gradient_palette(stops, n_t, n_l, ambient=0.30, boost=1.30)
    out = bytearray(w * h)
    idx = 0
    for y in range(h):
        v = y / max(1, h - 1)
        for x in range(w):
            u = x / max(1, w - 1)
            wave = (u * 1.1 + v * 0.75 + 0.20 * math.sin(u * 11.0 + v * 7.0) + 0.12 * math.cos(v * 15.0)) % 1.0
            l = clamp(lumas[idx] + make_dither(x, y, 0.06))
            ti = min(n_t - 1, int(clamp(wave + make_dither(x, y, 0.03)) * (n_t - 1) + 0.5))
            li = min(n_l - 1, int(l * (n_l - 1) + 0.5))
            out[idx] = ti * n_l + li
            idx += 1
    return bytes(out), pack_palette(pal)


def gen_carbon_stealth(w, h, lumas):
    carbon_a = hex_rgb("#181B22")
    carbon_b = hex_rgb("#2F3542")
    gold = hex_rgb("#F5B82E")
    pal = build_ramp_palette([
        (carbon_a, 96, 0.26, 1.18),
        (carbon_b, 96, 0.30, 1.22),
        (gold, 64, 0.38, 1.28),
    ])
    out = bytearray(w * h)
    idx = 0
    for y in range(h):
        v = y / max(1, h - 1)
        for x in range(w):
            u = x / max(1, w - 1)
            l = clamp(lumas[idx] + make_dither(x, y, 0.03))
            if (0.195 < v < 0.22) or (0.50 < v < 0.52 and 0.24 < u < 0.85):
                out[idx] = 192 + min(63, int(l * 63))
            else:
                weave = ((x + y) // 2 + ((x - y) // 4)) & 1
                out[idx] = (min(95, int(l * 95))) if weave == 0 else (96 + min(95, int(l * 95)))
            idx += 1
    return bytes(out), pack_palette(pal)


def gen_whiteout(w, h, lumas):
    white = hex_rgb("#F4F7FB")
    ice = hex_rgb("#C9D6E8")
    pal = build_ramp_palette([
        (ice, 96, 0.42, 1.12),
        (white, 160, 0.48, 1.10),
    ])
    out = bytearray(w * h)
    idx = 0
    for y in range(h):
        v = y / max(1, h - 1)
        for x in range(w):
            u = x / max(1, w - 1)
            l = clamp(lumas[idx] + make_dither(x, y, 0.03))
            if l < 0.45 or (0.20 < v < 0.22):
                out[idx] = min(95, int(l * 95))
            else:
                out[idx] = 96 + min(159, int(l * 159))
            idx += 1
    return bytes(out), pack_palette(pal)


KNIFE_SKINS = [
    ("fade", gen_fade),
    ("marble_fade", gen_marble_fade),
    ("doppler_ruby", gen_ruby_doppler),
    ("doppler_sapphire", gen_sapphire_doppler),
    ("doppler_emerald", gen_emerald_doppler),
    ("doppler_black_pearl", gen_doppler_black_pearl),
    ("gamma_doppler", gen_gamma_doppler),
    ("tiger_tooth", gen_tiger_tooth),
    ("lore", gen_knife_lore),
    ("slaughter", gen_slaughter),
    ("crimson_web", gen_crimson_web),
    ("case_hardened", gen_case_hardened),
    ("autotronic", gen_autotronic),
    ("ultraviolet", gen_ultraviolet),
    ("damascus_steel", gen_damascus_steel),
    ("blue_steel", gen_blue_steel),
    ("gold_arabesque", gen_gold_arabesque),
    ("printstream", gen_printstream),
    ("asiimov", gen_asiimov),
    ("hyper_beast", gen_hyper_beast),
    ("neo_noir", gen_neo_noir),
    ("blaze", gen_blaze),
    ("carbon_stealth", gen_carbon_stealth),
    ("whiteout", gen_whiteout),
]


def compute_knife_luma(pixels, palette_bytes):
    """Brighter midtone curve tuned for v_knife.mdl's dark original knifeskin.bmp."""
    raw_norm = compute_normalized_luma(pixels, palette_bytes)
    return [clamp(0.22 + 0.78 * (v ** 0.78)) for v in raw_norm]


def should_skip_texture(name):
    ln = name.lower()
    if any(ln.startswith(p) for p in SKIP_PREFIXES):
        return True
    if ln in SKIP_EXACT:
        return True
    return False


def compute_normalized_luma(pixels, palette_bytes):
    # Compute luminance for each palette entry once
    pal_luma = [0.0] * 256
    for i in range(256):
        r = palette_bytes[i * 3] / 255.0
        g = palette_bytes[i * 3 + 1] / 255.0
        b = palette_bytes[i * 3 + 2] / 255.0
        pal_luma[i] = 0.299 * r + 0.587 * g + 0.114 * b

    raw = [pal_luma[p] for p in pixels]
    # Percentile stretch so dark gun textures still show vibrant skins while keeping shading
    srt = sorted(raw)
    n = len(srt)
    lo = srt[int(n * 0.05)]
    hi = srt[int(n * 0.96)]
    span = hi - lo
    if span < 0.08:
        # Nearly flat texture: gentle boost around midtone
        return [clamp(0.35 + v * 0.8) for v in raw]
    return [clamp(0.10 + 0.90 * ((v - lo) / span)) for v in raw]


def validate_mdl(path, expected_size):
    data = open(path, "rb").read()
    assert len(data) == expected_size, f"Size mismatch in {path}: {len(data)} != {expected_size}"
    magic, version = struct.unpack_from("<4si", data, 0)
    assert magic == b"IDST" and version == 10, f"Invalid header in {path}: {magic} v{version}"
    numtex, texidx = struct.unpack_from("<2i", data, 180)
    assert 0 < numtex < 256, f"Bad numtextures {numtex} in {path}"
    for i in range(numtex):
        off = texidx + i * 80
        flags, w, h, idx = struct.unpack_from("<4i", data, off + 64)
        assert w > 0 and h > 0, f"Bad dims {w}x{h} in {path}"
        end = idx + w * h + 768
        assert end <= len(data), f"Texture out of bounds in {path}"


def generate_weapon_skins(weapon):
    src_path = os.path.join(MODELS_DIR, f"v_{weapon}.mdl")
    if not os.path.exists(src_path):
        print(f"SKIP missing: {src_path}")
        return 0

    base_data = open(src_path, "rb").read()
    magic, version = struct.unpack_from("<4si", base_data, 0)
    if magic != b"IDST" or version != 10:
        print(f"SKIP non-IDSTv10: {src_path}")
        return 0

    numtex, texidx = struct.unpack_from("<2i", base_data, 180)
    # Pre-decode weapon textures once
    is_knife = (weapon == "knife")
    textures = []
    for i in range(numtex):
        off = texidx + i * 80
        name = base_data[off:off + 64].split(b"\x00")[0].decode("latin1", "ignore")
        flags, w, h, data_idx = struct.unpack_from("<4i", base_data, off + 64)
        if should_skip_texture(name):
            continue
        pix_size = w * h
        pixels = base_data[data_idx:data_idx + pix_size]
        pal_bytes = base_data[data_idx + pix_size:data_idx + pix_size + 768]
        lumas = compute_knife_luma(pixels, pal_bytes) if is_knife else compute_normalized_luma(pixels, pal_bytes)
        textures.append((off, name, w, h, data_idx, pix_size, lumas))

    weapon_out_dir = os.path.join(OUT_DIR, weapon)
    os.makedirs(weapon_out_dir, exist_ok=True)

    skin_list = KNIFE_SKINS if is_knife else SKINS
    if is_knife:
        # Remove any stale knife skin MDLs not in the 24-finish pack
        valid_names = {f"{sn}.mdl" for sn, _ in skin_list}
        for fn in os.listdir(weapon_out_dir):
            if fn.endswith(".mdl") and fn not in valid_names:
                os.remove(os.path.join(weapon_out_dir, fn))

    count = 0
    for skin_name, gen_fn in skin_list:
        buf = bytearray(base_data)
        if is_knife:
            # Normalize long compile path in studiohdr->name to clean "v_knife.mdl"
            clean_name = b"v_knife.mdl"
            buf[8:72] = clean_name + b"\x00" * (64 - len(clean_name))
        for off, name, w, h, data_idx, pix_size, lumas in textures:
            new_pixels, new_pal = gen_fn(w, h, lumas)
            assert len(new_pixels) == pix_size
            assert len(new_pal) == 768
            buf[data_idx:data_idx + pix_size] = new_pixels
            buf[data_idx + pix_size:data_idx + pix_size + 768] = new_pal
            # Keep UV-mapped flags crisp (clear chrome flag if any)
            flags = struct.unpack_from("<i", buf, off + 64)[0]
            flags &= ~0x0002
            struct.pack_into("<i", buf, off + 64, flags)

        dst_path = os.path.join(weapon_out_dir, f"{skin_name}.mdl")
        with open(dst_path, "wb") as f:
            f.write(buf)
        validate_mdl(dst_path, len(base_data))
        count += 1

    print(f"OK {weapon:8s}: {count} skins ({len(textures)} textures reskinned)")
    return count


def main():
    total = 0
    for w in WEAPONS:
        total += generate_weapon_skins(w)
    print(f"DONE! Generated & validated {total} skin MDL files in {OUT_DIR}")


if __name__ == "__main__":
    main()
